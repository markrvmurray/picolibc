#!/usr/bin/env bash
# Compile real POSIX adapters against native stubs that never write errno.
set -eu
os_calls=${1:?usage: run-errno-bindings.sh /path/to/nitros9-c-libs}
here=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
mkdir -p "$work/include"
cp "$os_calls/include/os9raw.h" "$work/include/"
"${HOST_CC:-cc}" -std=c99 -Wall -Wextra -Werror \
    -Dread=test_read -Dwrite=test_write -Dclose=test_close \
    -I"$os_calls/os9/include" -I"$work/include" -I"$here" \
    "$here/read.c" "$here/write.c" "$here/close.c" "$here/errno.c" \
    "$here/tests/errno-bindings.c" -o "$work/test"
"$work/test"
echo 'OS-9 POSIX errno conversion: PASS (six success/failure cases)'
