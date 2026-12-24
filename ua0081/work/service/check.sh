#!/bin/sh
set -eu
cd "$(dirname "$0")"
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
for n in 2 8; do
 clang -std=c11 -O2 -Wall -Wextra -Werror -DCAP=$n control_test.c -o "$dir/t"
 "$dir/t"
 clang -target arm-none-eabi -mcpu=cortex-m7 -mthumb -ffreestanding -Os -DCAP=$n -c stream_control.c -o "$dir/c$n.o"
 clang -fsanitize=address,undefined -O1 -Wall -Wextra -Werror -DCAP=$n board_test.c -o "$dir/b"
 "$dir/b"
 clang -target arm-none-eabi -mcpu=cortex-m7 -mthumb -ffreestanding -Os -DTARGET_4486 -DCAP=$n -c board.c -o "$dir/board$n.o"
 clang -fsanitize=address,undefined -O1 -Wall -Wextra -Werror -DCAP=$n irq_test.c -o "$dir/irq"
 "$dir/irq"
 clang -target arm-none-eabi -mcpu=cortex-m7 -mthumb -ffreestanding -Os -DTARGET_4486 -DCAP=$n -c irq.c -o "$dir/irq$n.o"
 clang -fsanitize=address,undefined -O1 -Wall -Wextra -Werror -DCAP=$n drain_test.c -o "$dir/drain"
 "$dir/drain"
 clang -target arm-none-eabi -mcpu=cortex-m7 -mthumb -ffreestanding -Os -DTARGET_4486 -DCAP=$n -c drain.c -o "$dir/drain$n.o"
 clang -fsanitize=address,undefined -O1 -Wall -Wextra -Werror -DCAP=$n ep0_test.c -o "$dir/ep0"
 "$dir/ep0" "$@"
 clang -target arm-none-eabi -mcpu=cortex-m7 -mthumb -ffreestanding -Os -DTARGET_4486 -DCAP=$n -c ep0.c -o "$dir/ep0$n.o"
 clang -fsanitize=address,undefined -O1 -Wall -Wextra -Werror -DCAP=$n cancel_test.c -o "$dir/cancel"
 "$dir/cancel"
 clang -target arm-none-eabi -mcpu=cortex-m7 -mthumb -ffreestanding -Os -DTARGET_4486 -DCAP=$n -c cancel.c -o "$dir/cancel$n.o"
done
python3 -B vectors.py "$dir/dsp"
clang -Wall -Wextra -Werror -O1 -fsanitize=address,undefined feed_test.c -o "$dir/feed"
"$dir/feed" < "$dir/dsp"
clang -target arm-none-eabi -mcpu=cortex-m7 -mthumb -ffreestanding -Os -DTARGET_4486 -c feed.c -o "$dir/feed.o"
python3 timing.py
clang -Wall -Wextra -Werror -O1 -fsanitize=address,undefined service_test.c -o "$dir/service"
"$dir/service" < "$dir/dsp"
clang -target arm-none-eabi -mcpu=cortex-m7 -mthumb -ffreestanding -Os -DTARGET_4486 -c service.c -o "$dir/service.o"
