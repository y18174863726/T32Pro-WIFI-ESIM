TNPU Driver Guide (T32Pro)

1. Build
   - Build with the workspace kernel tree:
     `make KDIR=../../linux`
   - Build with another target kernel tree:
     `make KDIR=/path/to/linux`
   - `KDIR` and the cross compiler must match the target board. The output module is
     `tnpu.ko` in this directory.

2. Load and unload
   - Load with the default 580 MHz TNPU rate. The driver automatically selects a
     supported parent clock near 1000 MHz:
     `insmod tnpu.ko`
   - Select a parent clock and TNPU rate explicitly:
     `insmod tnpu.ko parent_clk_name=sclka tnpu_clk_rate=580000000`
   - Request a 16 MiB memory pool at load time:
     `insmod tnpu.ko cma_pool_size=0x1000000`
   - Close all applications using TNPU before unloading:
     `rmmod tnpu`

3. Driver parameters
   - `parent_clk_name`: `sclka`, `vpll`, or `mpll`. If omitted, the driver selects a
     supported parent near 1000 MHz and not above 1088 MHz.
   - `tnpu_clk_rate`: requested TNPU clock in Hz; default is 580 MHz. The actual v0
     rate is reported in `dmesg` after loading.
   - `cma_pool_size`: requested pool size in bytes. Use a page-aligned value.
   - A valid boot argument uses the form `nmem=<size>@<base>`, for example
     `nmem=16M@40000000`. NMEM has priority over CMA and RMEM.
   - NMEM size and base must be page aligned, the address range must not wrap, and
     the base must be below `0x80000000`. Invalid or incomplete NMEM is reported and
     ignored, after which the driver tries the normal CMA/RMEM path.
   - Without valid NMEM, the driver uses CMA when available. It exposes an RMEM quota
     only when `CONFIG_USED_EXT_MEM` is enabled or the kernel has no CMA support.
     A CMA allocation failure does not switch an otherwise CMA-enabled build to RMEM.

4. Runtime pool management
   - Show current allocations and loaded shared libraries:
     `echo "show" > /dev/ingenic-npu`
   - Create a pool from CMA:
     `echo "alloc 0x1000000" > /dev/ingenic-npu`
     The size must be page aligned. If a pool already exists, the command succeeds
     without creating another pool. Creation fails with `-EBUSY` while BOs or shared
     libraries are active.
   - Release the current pool:
     `echo "free" > /dev/ingenic-npu`
     This command forcefully removes the pool even when BOs or shared libraries still
     refer to it. The driver prints the owners and keeps their handles releasable, but
     those objects must not be accessed after the pool is removed.
   - Build a pool from a fixed physical base address:
     `echo "pool_paddr 0x40000000" > /dev/ingenic-npu`
     The size comes from the current external-memory quota. Use only a page-aligned,
     reserved physical range below `0x80000000`; an incorrect range can corrupt system
     memory. If the external quota is zero, no pool is created. Do not create or remove
     a pool while an application is using TNPU memory.

5. Common checks
   - Check the running kernel release:
     `uname -r`
   - Check the module build release:
     `modinfo tnpu.ko | grep vermagic`
   - The two releases must match. If loading still fails, inspect the latest messages:
     `dmesg | tail -n 100`
   - Check the module and device node after loading:
     `lsmod | grep tnpu`
     `ls -l /dev/ingenic-npu`
   - For allocation failures, run `echo "show" > /dev/ingenic-npu` and check the
     configured CMA, NMEM, or external-memory size before retrying.

6. Debug switches
   The driver headers in this directory have the following roles:
   - `tnpu_drv.h`: driver version, internal interfaces, common log macros, and build-time
     diagnostic switches.
   - `tnpu_ioctl.h`: ioctl commands and data structures shared with user space. Keep it
     compatible with the runtime headers.
   - `tnpu_register.h`: T32Pro register addresses, shared task layout, and hardware status
     values. It is hardware-specific.
   - `tnpu_boot_code.h`: generated firmware image loaded by the driver. Do not edit it by hand.

   All four headers are present and used by the current driver. Diagnostic switches are
   commented out in `tnpu_drv.h` by default. Uncomment only the required `#define`, rebuild
   `tnpu.ko`, replace the module on the board, and reload it.
   - `CONFIG_TNPU_DEV_DEBUG`: device probe/remove, process open/close, and clock transitions.
   - `CONFIG_TNPU_MEM_DEBUG`: CMA/BO allocation and release, plus NMEM/RMEM selection.
   - `CONFIG_TNPU_CORE_DEBUG`: library linking, queue dispatch/removal, wait state, and IRQ
     completion. This includes hot paths and can noticeably change submit latency.
   - `CONFIG_TNPU_SCHEDUL_DEBUG`: retained in the header but not used by current source code;
     enabling it produces no output.
   - `CONFIG_TNPU_PERF_FILE "/data/tnpu_perf.bin"`: enables binary performance recording.
     Replace the path with a writable target path, rebuild the module, and reload it. The
     driver records jobs that have received a task ID: submit entry/return timer values,
     TGID/TID, job `ctl`, a chain marker, and v0/v1 PC, device, start/end timer values. Each
     chain subtask is recorded separately and marked as `chain`; no chain sequence number is
     stored. Records are copied to a `TNPU_MAX_TASK`-entry in-memory ring and written by one
     workqueue.
     Completion state is internal; the decoder does not print it.
     A full perf ring drops only the perf record; it never delays or fails a TNPU job.
     File order is the asynchronous drain order; use `job_id` and timer values for analysis.
     Convert the file on the host with:
     `python3 perf_tools/tnpu_perf_dump.py /data/tnpu_perf.bin`
     The text output starts with the driver version, selected parent clock, parent frequency,
     effective TNPU frequency. Each job is shown with four spaces;
     each used v0/v1 task is shown below it with eight spaces and its PC, device, start, end,
     duration values, and the job `ctl` value. Add `--csv` for table processing. This
     unreleased format is intentionally parsed as one fixed version. Do not enable perf
     for normal production workloads: timer reads, locking, memory use, and file I/O still add
     measurement overhead.
   - `CONFIG_USED_EXT_MEM` is a memory-selection option, not a debug switch. When no valid
     NMEM is present, it bypasses the CMA pool request and exposes `cma_pool_size` as the
     external-memory quota.

   Normal `INFO` and `ERROR` messages remain enabled for load failures, invalid parameters,
   pool conflicts, hardware faults, and resource failures. A successful task completion is
   silent unless `CONFIG_TNPU_CORE_DEBUG` is enabled. Pool and shared-library conflict logs
   include the owning PID, handle or library name, size, and address where available.
   Shared-library failures may use one line for the cause and one for the corrective action;
   keep both lines when collecting logs.

   Capture logs with `dmesg -w`. Enable one switch at a time and disable all diagnostic
   switches for performance measurements. With debug and perf switches disabled, their code
   is compiled out; normal INFO/ERROR checks remain available.

7. PM suspend/resume notes
   - Stop submitting new work and wait for active jobs before system suspend.
   - Suspend is rejected while TNPU jobs are pending; check `dmesg` for queue counters.
   - Resume reinitializes TNPU hardware. Applications should treat a resume error as a
     device failure and reopen or restart their TNPU workflow.

8. Process cleanup
   - Release BOs and shared libraries, then close the device when an application exits.
   - Closing the last descriptor for a process cancels its queued work and releases its
     driver-owned resources. Do not continue using mappings or handles after close.
   - Before module unload or pool removal, stop all TNPU applications and verify the
     allocation list is empty with `echo "show" > /dev/ingenic-npu`.
