# Repository Guidelines

## Project Structure & Module Organization

This repository is a Linux 5.10 kernel source tree. Core subsystems live in
`kernel/`, `mm/`, `fs/`, `net/`, `block/`, `ipc/`, and `io_uring/`; hardware
support is under `drivers/`, with architecture code under `arch/` (including
`arch/riscv/`). Shared and userspace-facing headers are in `include/`.
Device trees and board configurations are kept in `arch/*/boot/dts/` and
`arch/*/configs/`. `Documentation/` contains process guidance;
`tools/`, `tools/testing/selftests/`, `tools/testing/kunit/`, and `samples/`
contain utilities and tests. Each subsystem's `Kconfig`
and `Makefile` control its build.

## Build, Test, and Development Commands

- `make O=out ARCH=<arch> <board>_defconfig` creates an out-of-tree build
  configuration; use `ARCH=riscv` and the defconfig when targeting
  RISC-V hardware.
- `make O=out ARCH=<arch> CROSS_COMPILE=<prefix> -j$(nproc)` builds the kernel
  and modules. Omit cross-build variables for native builds.
- `make O=out menuconfig` edits the configuration; `make O=out dtbs` builds
  device trees, and `make O=out htmldocs` checks documentation changes.
- Run `make O=out C=1` for sparse checks, `make O=out checkstack` for stack
  usage, and `scripts/checkpatch.pl --strict --patch <change.patch>` before
  submitting a patch.
- Run `./tools/testing/kunit/kunit.py run --jobs=$(nproc)` for KUnit. After a
  test kernel is booted, use `make O=out kselftest` or
  `make -C tools/testing/selftests TARGETS=<name> run_tests` for kselftest.

## Coding Style & Naming Conventions

Follow `Documentation/process/coding-style.rst`: use tabs (8-column stops) for
indentation, prefer 80-column lines, and avoid trailing whitespace. Use
lowercase `snake_case` for C symbols, uppercase for macros and `CONFIG_` names,
and preserve existing subsystem naming. New source files should carry an SPDX
license identifier. `.clang-format` is a review aid; do not reformat unrelated
code.

## Testing Guidelines

No fixed coverage threshold exists. Add KUnit tests beside the
subsystem code or kselftests under `tools/testing/selftests/<area>/`, and wire
new files through the `Kconfig`/`Makefile`. Name KUnit files
`*_test.c`; keep selftest names and `Makefile` targets aligned. For changes
affecting configuration, build `=y`, `=m`, and `=n` variants plus
`allnoconfig` or `allmodconfig`, and record the architecture, toolchain, and
runtime results.

## Commit & Pull Request Guidelines

Keep each patch to one logical change. Use an imperative subject and a body
wrapped at roughly 75 columns that explains the problem, impact, and solution.
Include `Signed-off-by:` and relevant `Fixes:`, `Reported-by:`, `Tested-by:`,
`Reviewed-by:`, or `Link:` tags. Use `scripts/get_maintainer.pl` to identify
maintainers and lists. A pull request or patch series should state affected
configs, test commands/results, and any user-visible or ABI impact; do not
include generated build output.

## Security & Configuration

Keep credentials and device-specific secrets out of the tree. Report suspected
vulnerabilities according to `Documentation/admin-guide/security-bugs.rst`.
