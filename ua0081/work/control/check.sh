#!/bin/sh
set -eu
cd "$(dirname "$0")"
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
for n in 2 8; do
 clang -std=c11 -O2 -Wall -Wextra -Werror -DCAP=$n control_test.c -o "$dir/t"
 "$dir/t"
 clang -target arm-none-eabi -mcpu=cortex-m7 -mthumb -ffreestanding -Os -DCAP=$n -c stream_control.c -o "$dir/c$n.o"
done
