#!/usr/bin/env bash
set -euo pipefail

PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="$PROJECT_ROOT/build"

mkdir -p "$BUILD_DIR"

echo "[1/4] Compiling kernel module (haotian_disp_oc.ko)..."
clang -target aarch64-linux-gnu -march=armv8-a -mgeneral-regs-only -O2 \
    -fno-builtin -fno-stack-protector -fno-pic -fno-pie \
    -mcmodel=large -ffreestanding -nostdlib -Wall -Wextra \
    -c "$PROJECT_ROOT/kernel/haotian_disp_oc.c" \
    -o "$BUILD_DIR/haotian_disp_oc_c.o"

clang -target aarch64-linux-gnu -march=armv8-a \
    -c "$PROJECT_ROOT/kernel/haotian_disp_oc_meta.S" \
    -o "$BUILD_DIR/haotian_disp_oc_meta.o"

ld.lld -r "$BUILD_DIR/haotian_disp_oc_c.o" "$BUILD_DIR/haotian_disp_oc_meta.o" \
    -o "$BUILD_DIR/haotian_disp_oc.ko"

echo "[2/4] Compiling per-tier LTPO daemon (haotian_ltpo_tierd)..."
clang -O2 -march=armv8-a -Wall -Wextra \
    "$PROJECT_ROOT/daemon/haotian_ltpo_tierd.c" \
    -o "$BUILD_DIR/haotian_ltpo_tierd"

echo "[3/4] Compiling multi-kernel ABI auto-patcher (haotian_ko_patcher)..."
clang -O2 -march=armv8-a -Wall -Wextra \
    "$PROJECT_ROOT/tools/haotian_ko_patcher.c" \
    -o "$BUILD_DIR/haotian_ko_patcher"

echo "[4/4] Packaging KernelSU module zip (v1.0)..."
python3 "$PROJECT_ROOT/tools/build_ksu_module.py"
