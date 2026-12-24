#!/bin/sh
set -eu
cd "$(dirname "$0")"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cp *.py *.js *.html *.s *.c Tracks4486-Probe.syx Tracks4486-Stock.syx SHA256SUMS.txt "$tmp/"
cd "$tmp"
shasum -a 256 -c SHA256SUMS.txt
clang -target arm-none-eabi -c handler.s -o handler.o
python3 test.py
python3 thumb_test.py
node check_host.js
node integration.js
python3 descriptor_test.py
python3 build.py Tracks4486-Stock.syx
shasum -a 256 -c SHA256SUMS.txt
