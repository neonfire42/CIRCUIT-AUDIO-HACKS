#!/bin/sh
set -eu
cd "$(dirname "$0")"
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
for n in 2 8; do
 for flag in CHECK TEST; do
 clang -Wall -Wextra -Werror -O2 -DCAP=$n -D$flag tracks_usb.c -o "$dir/test"
 "$dir/test"
 done
 clang --target=arm-none-eabi -mcpu=cortex-m7 -mthumb -Os -ffreestanding -DCAP=$n -c tracks_usb.c -o "$dir/audio.o"
done
clang -O2 -Wall -Wextra -Werror -DBRIDGE_TEST bridge.c -o "$dir/bridge"
"$dir/bridge"
clang --target=arm-none-eabi -mcpu=cortex-m7 -mthumb -Os -ffreestanding -c bridge.c -o "$dir/bridge.o"
