#!/usr/bin/env python3
"""Convert a T32Pro TNPU perf binary file to readable text or CSV."""

import argparse
import csv
import struct
import sys

MAGIC = 0x55504E54
# Keep this format fixed until release.
BASE_HEADER_SIZE = 3 * 4
HEADER_SIZE = 12 * 4
RECORD_WORDS = 23
FORMAT_VERSION = 3
CHAIN_FLAG = 1


def u64(low, high):
    return (high << 32) | low


def read_records(path):
    # Validate the fixed header first.
    with open(path, "rb") as stream:
        prefix = stream.read(BASE_HEADER_SIZE)
        if len(prefix) != BASE_HEADER_SIZE:
            raise ValueError("file is smaller than the perf header")
        magic, version, header_size = struct.unpack("<3I", prefix)
        if magic != MAGIC:
            raise ValueError("not a T32Pro TNPU perf file")
        if version != FORMAT_VERSION:
            raise ValueError("unsupported perf file version: %d" % version)
        expected_header_size = HEADER_SIZE
        if header_size != expected_header_size:
            raise ValueError("unsupported perf header size: %d" % header_size)
        header = prefix + stream.read(header_size - len(prefix))
        if len(header) != header_size:
            raise ValueError("file is smaller than the perf header")

        (_, _, _, record_size, _ring_size, driver, _timer, parent_rate,
         _config_rate, actual_rate, parent_name_bytes) = \
            struct.unpack("<10I8s", header)
        parent_name = parent_name_bytes.split(b"\0", 1)[0].decode(
            "ascii", "replace") or "unknown"

        if record_size != RECORD_WORDS * 4:
            raise ValueError("unsupported perf file format")

        # Records are fixed-size unsigned-int arrays.
        records = []
        while True:
            data = stream.read(record_size)
            if not data:
                break
            if len(data) != record_size:
                raise ValueError("truncated perf record")
            records.append(struct.unpack("<%dI" % RECORD_WORDS, data))
    return {
        "version": version,
        "driver": driver,
        "parent_name": parent_name,
        "parent_rate": parent_rate,
        "actual_rate": actual_rate,
    }, records


def row(words):
    # Share decoding between text and CSV.
    state = words[10]
    return {
        "job_id": u64(words[4], words[5]),
        "tgid": words[6],
        "tid": words[7],
        "nice": words[9],
        "ctl": "0x%08x" % words[8],
        "chain": "yes" if state & CHAIN_FLAG else "no",
        "submit_start": u64(words[0], words[1]),
        "submit_end": u64(words[2], words[3]),
        "submit_cycles": u64(words[2], words[3]) - u64(words[0], words[1]),
        "core0_pc": words[11],
        "core0_device": words[12],
        "core0_start": u64(words[13], words[14]),
        "core0_end": u64(words[15], words[16]),
        "core0_cycles": u64(words[15], words[16]) - u64(words[13], words[14]),
        "core1_pc": words[17],
        "core1_device": words[18],
        "core1_start": u64(words[19], words[20]),
        "core1_end": u64(words[21], words[22]),
        "core1_cycles": u64(words[21], words[22]) - u64(words[19], words[20]),
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", help="perf binary file")
    parser.add_argument("--csv", action="store_true", help="write CSV")
    args = parser.parse_args()

    try:
        header, records = read_records(args.input)
    except (OSError, ValueError) as error:
        print("tnpu_perf_dump: %s" % error, file=sys.stderr)
        return 1

    rows = [row(record) for record in records]
    if args.csv:
        writer = csv.DictWriter(sys.stdout, fieldnames=list(rows[0]) if rows else [])
        if rows:
            writer.writeheader()
            writer.writerows(rows)
        return 0

    # Show clocks needed for timer conversion.
    def rate_text(rate):
        return "unknown" if rate is None else "%d MHz" % (rate // 1000000)

    print("TNPU driver_version=0x%06x parent_clock=%s(%s) "
          "tnpu_clock=%s records=%d" %
          (header["driver"], header["parent_name"],
           rate_text(header["parent_rate"]),
           rate_text(header["actual_rate"]), len(rows)))
    for number, item in enumerate(rows):
        if number:
            print()
        print("    job_id=%d tgid=%d tid=%d nice=%d chain=%s "
              "ctl=%s start=%d end=%d duration=%d" %
              (item["job_id"], item["tgid"], item["tid"], item["nice"],
               item["chain"], item["ctl"], item["submit_start"],
               item["submit_end"],
               item["submit_cycles"]))
        for core in (0, 1):
            prefix = "core%d" % core
            pc = item[prefix + "_pc"]
            if not pc:
                continue
            print("        v%d pc=0x%x device=0x%x start=%d "
                  "end=%d duration=%d" %
                  (core, pc, item[prefix + "_device"],
                   item[prefix + "_start"], item[prefix + "_end"],
                   item[prefix + "_cycles"]))
    return 0


if __name__ == "__main__":
    sys.exit(main())
