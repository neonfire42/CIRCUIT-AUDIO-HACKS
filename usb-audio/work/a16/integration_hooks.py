"""Verified stock USB, DSP and startup redirects for Circuit Tracks."""
import hashlib
import struct
from arm_layout import require,word
from dsp_link import link_capture
from startup import unpack
from placement import refs

def branch(off,dest,call,app=0x08010000):
    delta=(dest&~1)-(app+off+4)
    require(-0x400000<=delta<0x400000 and not delta%2)
    # Short-range subset of Thumb-2 B.W / BL with J1 and J2 both set.
    return struct.pack('<HH',0xf000|((delta>>12)&2047),
                       (0xf800 if call else 0xb800)|((delta>>1)&2047))

def apply_hooks(stock,combined,slot,arm,code,symbols,dsp_base,dsp,checkpoints=()):
    app=0x08010000
    size,dest=struct.unpack_from('<II',stock,0x4b7b8)
    startup_data=unpack(stock)
    heap=word(startup_data,0x2b40)
    require(dest+size==0x20006a54 and heap==dest+size+4)
    for buf in (stock,startup_data):
        require(not refs(buf,dest+size,heap))
    image=bytearray(combined)
    changes=[]
    def edit(off,old,new,name):
        require(len(old)==len(new)==4 and off>=0 and off+4<=len(stock))
        require(stock[off:off+4]==old and image[off:off+4]==old)
        require(all(abs(off-item['offset'])>=4 for item in changes))
        image[off:off+4]=new
        changes.append(dict(offset=off,symbol=name,target=hex(symbols[name])))
    def target(name):
        v=symbols[name]
        require(v&1 and arm<=v<arm+len(code))
        return v
    def u32(n):return struct.pack('<I',n)
    for index,orig,name in [
     (0,0x080228a9,'class_init4486'),(2,0x080228c1,'class_setup4486'),
     (5,0x080228d7,'class_in4486'),(7,0x080228ef,'class_frame4486'),
     (11,0x080228f9,'full_speed_get')]:
        edit(0x4a4bc+4*index,u32(orig),u32(target(name)),name)
    for off,orig,call,name in [
     (0x26476,0x08037f26,False,"usb_start4486"),
     (0x14530,0x08037f54,False,'setup_dispatch4486'),
     (0x1457e,0x080380f8,False,'bus_reset4486'),
     (0x1458a,0x0803814a,True,'suspend4486'),
     (0x145a2,0x0803815a,False,'resume4486'),
     (0x145c2,0x0803818a,False,'session_end4486')]:
        edit(off,branch(off,orig,call),branch(off,target(name),call),name)
    require(image[0x14628:0x1462c]==stock[0x14628:0x1462c])
    require(stock[0x2646c:0x26476]==bytes.fromhex('fff7a6ff6068bde81040'))
    require(word(stock,0x28ca8)==0x200000cc)
    usb_changes=list(changes)
    for off,orig,name in [(0x19294,0x08029200,'transfer4486'),(0xd5d8,0x08021392,'worker4486'),
                          (0xf544,0x08029260,'loader4486'),
                          (0xf568,0x08029260,'loader4486')]:
        edit(off,branch(off,orig,True),branch(off,target(name),True),name)
    for site,orig,name in checkpoints:
        off=site-app
        edit(off,branch(off,orig,True),branch(off,target(name),True),name)
    worker_changes=changes[len(usb_changes):]
    # The startup record immediately following initialized-data expansion calls
    # the constructor wrapper. Delay no constructor and leave main untouched.
    require((word(stock,0x4b7d4)+0x4b7d4)==0x4b959)
    require(stock[0x4b958:0x4b968]==bytes.fromhex('10b50446044979440e31044878440c30'))
    first=0x4b974+struct.unpack_from('<i',stock,0x4b974)[0]
    last=0x4b970+struct.unpack_from('<i',stock,0x4b970)[0]
    require(first==0x4b5b8 and last==0x4b5e0)
    edit(0x4b968,branch(0x4b968,0x0805b978,True),branch(0x4b968,target('boot4486'),True),'boot4486')
    constructor_hook=changes[-1]
    # Both entries preserve the original vector table and lower only the app MSP.
    require(stock[:8]==bytes.fromhex('000005200dc00508'))
    require(stock[0x4c00c:0x4c01c]==bytes.fromhex('014880470148004779bc01089dc10508'))
    require(stock[0xd9cc:0xd9ec]==bytes.fromhex('0c480068006880f308884ff0000080f3148862b661b6bff34f8fbff36f8f00df'))
    require(word(stock,0xda00)==word(stock,0xbd34)==0xe000ed08)
    require(word(stock,0xbd30)==0x08010000)
    stack_hooks=[]
    for off,name in [(0x4c00c,'reset_msp4486'),(0xd9d2,'scheduler_msp4486')]:
        edit(off,stock[off:off+4],branch(off,target(name),False),name)
        stack_hooks.append(changes[-1])
    require(image[first:last]==stock[first:last])
    require(image[0xd3ca:0xd3ce]==stock[0xd3ca:0xd3ce])
    require(word(image,symbols['state_binding']-app)==0)
    require(image[arm-app:]==code)
    dsp_info=link_capture(image,stock,app,slot,arm,dsp_base,dsp)
    report=dict(dsp=dsp_info,usb_hooks=usb_changes,worker_hooks=worker_changes,startup_hook=constructor_hook,msp_hooks=stack_hooks,preserved_constructors=(last-first)//4,staged_bytes=len(image),
        staged_sha256=hashlib.sha256(image).hexdigest(),state_bound=False,
        boot_latch_candidate=hex(dest+size),boot_latch_verified=False,stock_program_table_preserved=True,dsp_selection="conditional",capture_enabled=False,installable=False)
    return image,changes,report
