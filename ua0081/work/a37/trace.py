"""Read-only fingerprint of the proposed input path. No firmware patch."""
from pathlib import Path
from hashlib import sha256
b=(Path(__file__).resolve().parents[1]/'probe/base.bin').read_bytes()
assert sha256(b).hexdigest()=='b897e0f01c403974eafae32074876234f2da7ef834796a485993acf01423f8da'
def match(pc,hexwords):
    expected=bytes.fromhex(hexwords)
    offset=0x1f6+pc*3
    assert b[offset:offset+len(expected)]==expected,hex(pc)
# Initialization of two cursors. The proposed interpretation is DSP Y memory.
match(0x2658,'44f400 001000 4c7000 000ffd 4c7000 000ffe')
# Two Y stores interleaved with two X loads and cursor increments.
match(0x1c1,'05f420 0003ff 68f000 000ffe 4eaa00 4fa900 4e6000 46d800 4f6000 47d800 4e2200 4f2100 687000 000ffe')
match(0x1df,'5ef000 000ffe 4cf000 000ffd 200044 0140c6 0003ff')
match(0x23c,'6df000 000ffd 64f400 000800 063a00 00024e')
for pc in (0xccf,0xd06,0x263,0x279):
    match(pc,'6ff000 000ffd')
match(0x274,'61f400 002e10 0bf080 0021c4')
match(0x27b,'4e7000 000ffd')
print('4486 cursor and mixer signatures matched. Channel order and source still unconfirmed.')
