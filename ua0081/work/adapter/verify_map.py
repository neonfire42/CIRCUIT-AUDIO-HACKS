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
