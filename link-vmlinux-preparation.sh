#!/bin/bash
# Patched for GCC builds: original script created an "ld" symlink next to the
# clang binary for lld compatibility. We build with GCC (TARGET_KERNEL_CLANG_COMPILE
# is false), so this is unnecessary — and the original version crashed with an
# empty $HOSTCC, producing a bogus "/ld" path at the filesystem root.
#
# Created by Deokgyu Yang <secugyu@gmail.com>; patched 2026-10-21.

# Only act if HOSTCC actually points at a clang binary.
case "${HOSTCC}" in
    */clang)
        CLANG_BIN="${HOSTCC%/clang}"
        if [ -d "${CLANG_BIN}" ] && [ ! -f "${CLANG_BIN}/ld" ] && [ -f "${CLANG_BIN}/lld" ]; then
            ln -s "${CLANG_BIN}/lld" "${CLANG_BIN}/ld"
        fi
        ;;
    *)
        # Not a clang build — nothing to prepare.
        exit 0
        ;;
esac
