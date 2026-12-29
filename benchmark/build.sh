#!/bin/sh
set -eu
version=$(dkp-pacman -Q citro2d | cut -d' ' -f2)
case "$version" in
  1.6.0-*) abi=10600;;
  1.7.0-*) abi=10700;;
  *) echo "Unsupported Citro2D $version"; exit 1;;
esac
mkdir -p build
for kib in 32 128 256 sweep; do
case "$kib" in
  sweep) flag=-DBENCH_SWEEP; suffix=compare;;
  *) flag=-DFONTCACHE_IO_SIZE=$((kib*1024)); suffix=${kib}k;;
esac
"$DEVKITARM/bin/arm-none-eabi-gcc" -O2 -Wall -Wextra -std=gnu11 -D__3DS__ -DARM11 \
  -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft -mfpu=vfp \
  -Iinclude -I"$DEVKITPRO/libctru/include" -L"$DEVKITPRO/libctru/lib" \
  -specs=3dsx.specs -DFONTCACHE_C2D_ABI=$abi "$flag" -include benchmark/root.h \
  -Wl,--wrap=malloc source/*.c adapters/citro2d/fontcache_c2d.c benchmark/main.c \
  -lcitro2d -lcitro3d -lctru -lm -o build/bench.elf
"$DEVKITPRO/tools/bin/3dsxtool" build/bench.elf "build/3DFC-bench-1.1.0-${suffix}.3dsx"
done
