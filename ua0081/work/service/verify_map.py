"""Read only. Requires decoded 4486 application image, excluding bootloader."""
import hashlib,sys,struct,pathlib
b=pathlib.Path(sys.argv[1]).read_bytes()
if hashlib.sha256(b).hexdigest()!='b897e0f01c403974eafae32074876234f2da7ef834796a485993acf01423f8da':
    sys.exit("Unrecognized application. Refusing this mapping.")
def check(value):
    if not value:raise ValueError('Unexpected call site or register mapping')
for site,dest in [(0x24608,0x38b42),(0x24612,0x38b04),(0x2461e,0x38b04),
 (0x24628,0x38b04),(0x24678,0x388da),(0x246ae,0x3893e),(0x246ca,0x38ad8),
 (0x2475a,0x389c6),(0x24776,0x38984),(0x47ca8,0x24668),(0x47d04,0x246a8)]:
    a,c=struct.unpack_from('<HH',b,site-0x10000)
    check(a&0xf800==0xf000 and c&0xd000==0xd000)
    s=(a>>10)&1
    d=(s<<24)|((1^s^((c>>13)&1))<<23)|((1^s^((c>>11)&1))<<22)|((a&1023)<<12)|((c&2047)<<1)
    check(site+4+d-(s<<25)==dest)
check(struct.unpack_from('<I',b,0x147f0)[0]==0x40040000)
check(struct.unpack_from('<I',b,0x147fc)[0]==0x20004d44)
print('4486 hash, controller, peripheral handle and eleven call sites verified')
check(struct.unpack_from('<I',b,372)[0]==0x080574d1)
check(struct.unpack_from('<I',b,0x475e0)[0]==0x20004d44)
for site,dest,link in [(0x1d5d4,0x21064,1),(0x1d5d8,0x21392,1),(0x213aa,0x28382,0),(0x37f9e,0x3aa80,1),(0x3aabe,0x3b7d4,1),(0x3b7e2,0x24754,1),(0x3aac8,0x246e0,1),(0x3aad0,0x246e0,1),(0x3897e,0x485b4,1),(0x38af8,0x484dc,1),(0x38afe,0x484fa,1),(0x574d2,0x382ea,0),(0x3835e,0x24534,1),(0x38392,0x24528,1),
 (0x38448,0x24528,1),(0x38494,0x24534,1),(0x385bc,0x24548,1),(0x38794,0x24562,1),
 (0x38822,0x2455a,1),(0x24530,0x37f54,0),(0x24544,0x37fc0,0),(0x24556,0x3803c,0),
 (0x2455e,0x38166,0),(0x2457e,0x380f8,0),(0x24790,0x389b4,0)]:
 a,c=struct.unpack_from('<HH',b,site-0x10000)
 check(a&0xf800==0xf000 and c&0xd000==(0xd000 if link else 0x9000))
 s=(a>>10)&1
 d=(s<<24)|((1^s^(c>>13&1))<<23)|((1^s^(c>>11&1))<<22)|((a&1023)<<12)|((c&2047)<<1)
 check(site+4+d-(s<<25)==dest)
print('OTG vector, peripheral handle and 25 additional USB and service branches verified')

check(struct.unpack_from("<II",b,0x38b28)==(0xec337800,0xeff37800))

check(struct.unpack_from("<I",b,0xd744)[0]==0x2000030c)
