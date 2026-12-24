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
python3 capture.py "$dir/capture.lst"
clang -O2 -Wall -Wextra -Werror -DREADER_TEST reader.c -o "$dir/reader"
"$dir/reader"
clang --target=arm-none-eabi -mcpu=cortex-m7 -mthumb -Os -ffreestanding -c reader.c -o "$dir/reader.o"
python3 -B vectors.py "$dir/frames"
clang -O2 -Wall -Wextra -Werror -DPACK_TEST packed_reader.c -o "$dir/packed"
"$dir/packed" < "$dir/frames"
clang --target=arm-none-eabi -mcpu=cortex-m7 -mthumb -Os -ffreestanding -c packed_reader.c -o "$dir/packed.o"
