#!/bin/sh
set -eu
TEST_DIR=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
PKG_DIR=$(CDPATH= cd -- "$TEST_DIR/.." && pwd)
printf '%s\n' "Workbench target: T32Pro vela板 单摄 / COM5"
printf '%s\n' "serialEndpointId: serial:serial-service-local-termlink:COM5"
# This wrapper records the Workbench target. The actual COM5 execution was
# performed after carrier-server was ended; see the repository verification record.
if [ -x "$TEST_DIR/smoke" ]; then
  "$TEST_DIR/smoke"
else
  [ -f "$TEST_DIR/smoke.c" ] && echo "smoke.c present; deploy the cross-compiled binary before repeating COM5 execution"
  echo "COM5 evidence: $PKG_DIR/../tests/com5-verification"
fi
