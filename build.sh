#!/usr/bin/env bash
set -euo pipefail

PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="$PROJECT_ROOT/build"

mkdir -p "$BUILD_DIR"

echo "[1/4] Compiling per-tier LTPO & touch daemon (haotian_ltpo_tierd)..."
clang -O2 -march=armv8-a -Wall -Wextra \
    "$PROJECT_ROOT/daemon/haotian_ltpo_tierd.c" \
    -o "$BUILD_DIR/haotian_ltpo_tierd"

echo "[2/4] Compiling multi-kernel ABI auto-patcher (haotian_ko_patcher)..."
clang -O2 -march=armv8-a -Wall -Wextra \
    "$PROJECT_ROOT/tools/haotian_ko_patcher.c" \
    -o "$BUILD_DIR/haotian_ko_patcher"

echo "[3/4] Compiling kernel module (haotian_disp_oc.ko)..."
clang -target aarch64-linux-gnu -march=armv8-a \
    -c "$PROJECT_ROOT/kernel/haotian_disp_oc_meta.S" \
    -o "$BUILD_DIR/haotian_disp_oc_meta.o"

clang -target aarch64-linux-gnu -march=armv8-a -mgeneral-regs-only -O2 \
    -fno-builtin -fno-stack-protector -fno-pic -fno-pie \
    -mcmodel=large -ffreestanding -nostdlib -Wall -Wextra \
    -c "$PROJECT_ROOT/kernel/haotian_disp_oc.c" \
    -o "$BUILD_DIR/haotian_disp_oc_c.o"

ld.lld -r "$BUILD_DIR/haotian_disp_oc_c.o" "$BUILD_DIR/haotian_disp_oc_meta.o" \
    -o "$BUILD_DIR/haotian_disp_oc.ko"

# Verify zero FP/SIMD/NEON instructions in kernel object
SIMD_CNT="$(llvm-objdump -d "$BUILD_DIR/haotian_disp_oc.ko" | grep -cE '\b(fmov|fadd|fsub|fmul|fdiv|scvtf|ucvtf|fcvtz|ldr\s+[qdsv]|str\s+[qdsv]|stp\s+[qdsv]|ldp\s+[qdsv]|movi|dup|fcvt)\b' || true)"
if [ "${SIMD_CNT:-0}" -ne 0 ]; then
    echo "ERROR: FP/NEON instructions detected in haotian_disp_oc.ko: count=${SIMD_CNT}" >&2
    exit 1
fi
echo "      FP_NEON_CLEAN=OK (SIMD_COUNT=0)"

echo "[4/4] Packaging KernelSU module zip (v1.2)..."
python3 "$PROJECT_ROOT/tools/build_ksu_module.py"

rm -rf "$BUILD_DIR"
echo "Done."
