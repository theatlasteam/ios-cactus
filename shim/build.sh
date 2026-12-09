#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"

NDK_BIN=/mnt/Files/Android/sdk/ndk/27.1.12297006/toolchains/llvm/prebuilt/linux-x86_64/bin
CC="$NDK_BIN/aarch64-linux-android31-clang"
LD="$NDK_BIN/ld.lld"
OBJCOPY="$NDK_BIN/llvm-objcopy"
NM="$NDK_BIN/llvm-nm"
READELF="$NDK_BIN/llvm-readelf"

CFLAGS="-O2 -ffreestanding -nostdlib -fno-pic -fno-pie -mgeneral-regs-only -mstrict-align -fno-stack-protector -Wall -Wextra"

mkdir -p out
for f in start.S shim.c console.c fdt.c; do
  "$CC" $CFLAGS -c "$f" -o "out/${f%.*}.o"
done

# Ensure zero absolute relocations in C objects so shim is position-independent
abs=$("$READELF" -r out/shim.o out/console.o out/fdt.o | grep -c ABS64 || true)
[ "$abs" = 0 ] || { echo "error: $abs ABS64 relocations in C objects" >&2; exit 1; }

"$LD" -T shim.ld --build-id=none -N \
  out/start.o out/shim.o out/console.o out/fdt.o -o out/shim.elf

"$OBJCOPY" -O binary out/shim.elf out/Image
size=$("$NM" out/shim.elf | awk '$3=="_end"{print strtonum("0x"$1)}')
truncate -s "$size" out/Image

# MediaTek LK fdt_op.c computes: offset = page_sz + kernel_sz - DTB_MAX_SIZE (512 KiB).
# If kernel_sz < DTB_MAX_SIZE, unsigned offset underflows and partition_read() fails!
# Append 1.1 MiB of incompressible random bytes to Image so Image.gz > 1 MiB.
dd if=/dev/urandom bs=1024 count=1152 >> out/Image 2>/dev/null

gzip -9 -c out/Image > out/Image.gz
cat out/Image.gz ../../dtb/recovery.dtb > out/Image.gz-dtb

# Empty newc cpio ramdisk (or payload if $1 given)
if [ -n "${1:-}" ]; then
  cp "$1" out/ramdisk.bin
else
  (cd out && rm -rf rd && mkdir rd && cd rd && find . | cpio -o -H newc --quiet | gzip -9 > ../ramdisk.bin)
fi

# Pack as boot.img v1 matching OrangeFox recovery.img exact format & addresses
mkbootimg \
  --header_version 1 \
  --kernel out/Image.gz-dtb \
  --ramdisk out/ramdisk.bin \
  --base 0x40000000 \
  --kernel_offset 0x00080000 \
  --ramdisk_offset 0x11b00000 \
  --second_offset 0x00f00000 \
  --tags_offset 0x07880000 \
  --pagesize 2048 \
  --os_version 9.0.0 \
  --os_patch_level 2019-08 \
  --cmdline "bootopt=64S3,32N2,64N2 androidboot.selinux=permissive buildvariant=eng" \
  -o out/shim-boot.img

ls -lh out/Image out/Image.gz-dtb out/shim-boot.img
