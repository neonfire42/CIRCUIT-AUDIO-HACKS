#!/bin/sh
set -eu
cd "$(dirname "$0")"
stock="${1:?Provide the absolute path to a decoded stock 4486 application}"
python3 verify_map.py "$stock"
python3 -B layout.py "$stock"
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
clang -Wall -Wextra -Werror -O1 -fsanitize=address,undefined combined_test.c -o "$dir/composite"
"$dir/composite" "$stock"
sh check.sh "$stock"
