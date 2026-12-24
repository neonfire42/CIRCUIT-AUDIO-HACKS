#!/bin/sh
set -eu
cd "$(dirname "$0")"
stock=${1:?decoded application path required}
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
python3 -B verify_map.py "$stock"
python3 -B layout.py "$stock"
python3 -B vectors.py "$dir/dsp"
for t in usb_retire dsp_address audit_ram probe tone status boot combined getter feed service reconnect; do
 clang -O1 -Wall -Wextra -Werror -fsanitize=address,undefined "${t}_test.c" -o "$dir/$t"
 "$dir/$t" "$stock" < "$dir/dsp"
done
python3 -B ram_test.py
python3 -B placement_test.py "$stock"
python3 -B placement.py "$stock" > placement.json
cat placement.json
python3 -B ram_check.py "$stock"
