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

# Distinct class table slots share one stock implementation. Check both
# dispatch branches and the caller's writes to the descriptor type field.
check(struct.unpack_from('<II',b,0x12910)==(0x0805a4bc,0x20006a14))
check(struct.unpack_from('<4I',b,0x4a4bc+40)==(0x080228f9,)*4)
for off,raw in [(0x128f8,'01460648006813f066be'),
                (0x265ce,'828b0a8080697047'),
                (0x2a8c8,'207c04f51d7189690028684602d1896a884701e0c96a884702224270'),
                (0x2a816,'136b984707214170'),(0x2a830,'536b9847')]:
 check(b[off:off+len(raw)//2]==bytes.fromhex(raw))
print('Stock descriptor dispatch, writable type field and four getter slots verified')

# Hardware speed bits, driver mapping, reset callback, and class dispatch.
for off,raw in [(0x38514,'00f50060806810f0060005d0022818bf062801d10320704700207047'),
                (0x28772,'38680ff0cefe00280ebff8600321f960'),
                (0x28792,'3846ebf7e5fe'),
                (0x14562,'10b504460121e06800b90021d4f800040174')]:
 check(b[off:off+len(raw)//2]==bytes.fromhex(raw))
print('Speed register decoding and reset callback verified')
check(struct.unpack_from('<I',b,0x4a4bc+8)[0]==0x80228c1)
check(struct.unpack_from('<I',b,0x4a4bc+20)[0]==0x80228d7)
check(b[0x280e2:0x280f2]==bytes.fromhex('506930b12b7a032b03d1526920469047'))
check(b[0x2aaac:0x2aac2]==bytes.fromhex('936898470146e888002808bf00290bd1204600f089fe'))
print('Class setup status and IN completion dispatch verified')

# Scheduler timer, SysTick vector, increment routine and tick getter.
check(struct.unpack_from('<I',b,60)[0]==0x805998d)
for off,raw in [(0x4998c,'80b500f013f8'),(0x499b8,'0248416802788a184260704718080020'),
                (0xbd90,'01484068704700bf18080020'),
                (0xd2c8,'70b4084800210160074b81601c68074e0721a4fb06656d0a6d1e4560016070bc704700bf10e000e070350020986e1283')]:
 check(b[off:off+len(raw)//2]==bytes.fromhex(raw))
check((120000000*struct.unpack_from('<I',b,0xd2f4)[0])>>41==120000)
print('SysTick reload calculation, increment and tick getter verified')

# SOF enable flag at PCD+28, copied into the controller init argument.
check(struct.unpack_from('<I',b,0x4a4bc+28)[0]==0x80228ef)
for off,raw in [(0x145e4,'0121a2610122206020462361e161'),
 (0x28240,'83b0211d68463422e2f7f4fb0ebc206810f07bf8'),
 (0x3834a,'0eb42de9f04f0346'),(0x384b6,'0f9818b1996941f008019961'),
 (0x28816,'386810f0cef8000707d53846ebf79afe3868416901f008014161'),
 (0x28166,'80b500f51d710a78032a03d18969c96901b18847002002bd'),
 (0x14528,'00f57171d0f8000413f010bd')]:
 check(b[off:off+len(raw)//2]==bytes.fromhex(raw))
print('SOF initialization, IRQ dispatch, class slot and outer SETUP verified')
check(b[0x2814a:0x28166]==bytes.fromhex('00f51d7004220178027041700020704700f51d704178017000207047'))
check(b[0x1458a:0x1458e]==bytes.fromhex('13f0defd'))
check(b[0x145a2:0x145a6]==bytes.fromhex('13f0dabd'))
print('Stock suspend and resume state transitions verified')
for off,raw in [(0x1457e,'13f0bbbd'),(0x145be,'d0f8000413f0e2bd'),
                (0x28134,'506a156128b1126a616820465368c9b29847002032bd'),
                (0x2818a,'012180f8741200207047')]:
 check(b[off:off+len(raw)//2]==bytes.fromhex(raw))
print('Reset conditional class cleanup and session end state verified')
check(struct.unpack_from('<I',b,0x4a4bc)[0]==0x080228a9)
check(b[0x27f30:0x27f46]==bytes.fromhex('10b5d0f88c2202241ab11268904700b90024204610bd'))
print('Stock class initialization slot verified')

# Stock DSP write consults this halfword and advances it after the write.
check(struct.unpack_from('<I',b,0x19674)[0]==0x20003d00)
check(b[0x192fc:0x1930e]==bytes.fromhex('dff874733988164604468e421cbf3146fff7'))
check(b[0x19338:0x19342]==bytes.fromhex('2046fff751ff761c3e80'))
check(b[0x19344:0x19362]==bytes.fromhex('38b504460d4612f045fb2046fff71eff2046fff72fffeab2290a8020d0e0'))
check(b[0x19504:0x19526]==bytes.fromhex('12f0cdfa00220021402012f0c8fa054612f060fa2046fff756fe2046fff73ffe2846'))
print("DSP cached write address and uncached read sequence verified")
