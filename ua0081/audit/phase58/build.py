import sys, tempfile, shutil, os, subprocess
from pathlib import Path
from boot_patch import apply
root=Path(sys.argv[1]).resolve(); here=root/'work/a37';sys.path.insert(0,str(here))
with tempfile.TemporaryDirectory() as tmp:
 w=Path(tmp)/'work'
 for folder in ('observe','live/clock','probe'):
  shutil.copytree(here.parent/folder,w/folder,ignore=shutil.ignore_patterns('__pycache__'))
 for name in ('duplex','burst','tx','tx_timing','tx_poll','tx_commit','workload','lifecycle','queue','recovery','signal'):
  __import__(name+'_patch').apply(w)
 apply(w)
 # Integrate the offline DSP preview, retaining disabled runtime execution.
 preview=Path(__file__).parent.parent/'phase30/UNSAFE-startup-preview.u24be'
 shutil.copy(preview,w/'a17/duplex-preview.bin')
 from probe import change
 v=w/'a17/verify_target.py'
 change(v,'dsp+=[0]*(pbbase-BASE-len(dsp))+emit()', "dsp+=[0]*(pbbase-BASE-len(dsp))+emit()\n    preview=Path(__file__).with_name('duplex-preview.bin').read_bytes()\n    assert len(preview)%3==0\n    prefix=bytes(3*(BASE-0x2a5e))\n    assert preview[3*0x2a5e:3*BASE]==prefix\n    ext=[int.from_bytes(preview[i:i+3],'big') for i in range(3*BASE,len(preview),3)]\n    assert ext[:len(dsp)]==dsp\n    dsp=ext")
 link=w/'a16/dsp_link.py'
 change(link,'check(words[pbbase-base:]==emit())','check(words[pbbase-base:pbbase-base+len(emit())]==emit())')
 change(link,'    # Stock transfer loop', "    for addr,signature,target in [(0x44,'0bf080000156',0x34d7),(0x10f,'0bf0800025db',0x38e5)]:\n        off=new+6+3*addr\n        check(image[off:off+6]==bytes.fromhex(signature))\n        image[off:off+6]=be24(0x0bf080)+be24(target)\n    from pathlib import Path\n    preview=Path(__file__).resolve().parent.parent/'a17/duplex-preview.bin'\n    check(image[new+6:new+size]==preview.read_bytes())\n    # Stock transfer loop")
 p=w/'a16/arm_layout.py';p.write_text(p.read_text().replace("require(names[i] in ('.text','.rodata') and s[1]==1)","require(s[1]==1 and (names[i] in ('.text','.rodata') or (names[i]=='.rodata.str4.4' and s[2]==0x32 and s[8]==4 and s[9]==4 and s[5]%4==0)))"))
 dx=w/'dx';dx.mkdir()
 src=Path(__file__).parent
 for name in ('permanent.h','control.h','dma_binding.h','paired_dma.h','duplex_transaction.h'):
  shutil.copy(src/'transport'/name,dx/name)
 # Reuse the existing SPI types already included by service.c.
 p=dx/'control.h';p.write_text(p.read_text().replace('#include "dsp_spi_mmio.h"','').replace('#include "dsp_wire_read.h"',''))
 shutil.copy(src/'worker_bind.h',w/'a16/worker_bind.h')
 for name in ('scheduler.h','playback_reserve.h'):
  shutil.copy(src/name,w/'a16'/name)
 from probe import change
 change(w/'a16/worker_route.h','int route_worker(', '#include "worker_bind.h"\nint route_worker(')
 change(w/'a16/worker_route.h',' pb_worker(s);',' dx_worker_prepare(s);\n int combined=dx_worker_combined(s);\n if(combined<0)return -1;\n if(combined>0)return 1;\n if(!dx_defer_playback(s))pb_worker(s);')
 change(w/'a16/worker_route.h',' stock();',' if(dx_poisoned(s))return -1;\n stock();')
 change(w/'a16/worker_route.h',' route_load(bound_state(),selector,',' if(dx_poisoned(bound_state()))return;\n route_load(bound_state(),selector,')
 change(w/'a16/worker_route.h',' uintptr_t chosen=select_program',' if(dx_poisoned(s))return;\n uintptr_t chosen=select_program')
 change(w/'a17/target.c',' State *s=bound_state();',' State *s=bound_state();\n if(dx_poisoned(s))return;')
 from probe import change
 import workload_patch,lifecycle_patch,queue_patch,signal_patch
 change(w/'a17/verify_target.py','extra_commands=(86,)','extra_commands=(86,87,88,92,93,94,95,97,98,99)')
 change(w/'a16/runtime.c','unsigned status4486(uint8_t *p,unsigned command){',(here/'tx_status.h').read_text()+workload_patch.STATUS+lifecycle_patch.STATUS+queue_patch.STATUS+signal_patch.STATUS+'\nunsigned status4486(uint8_t *p,unsigned command){\n if(command==99)return signal_status(p);\n if(command==98)return queue_status(p);\n if(command==97)return lifecycle_status(p);\n if(command>=92&&command<=95){State *s=bound_state();return s?workload_status(s,p,command):0;}\n if(command==88)return tx_timing_status(p);\n if(command==87)return pb_snapshot(p);')
 # Guard the shared DMA entry, replaying its exact first two instructions.
 stock=(w/'probe/base.bin').read_bytes()
 signature=stock[0xc072:0xc076].hex()
 assert signature=='70b40068',signature
 hooks=w/'a16/integration_hooks.py'
 change(hooks,'    worker_changes=changes[len(usb_changes):]', "    edit(0xc072,bytes.fromhex('70b40068'),branch(0xc072,target('dx_guard_dma'),False),'dx_guard_dma')\n    edit(0x27960,bytes.fromhex('f0b40024'),branch(0x27960,target('dx_guard_spi'),False),'dx_guard_spi')\n    edit(0x27858,bytes.fromhex('38b50446'),branch(0x27858,target('dx_guard_init'),False),'dx_guard_init')\n    edit(0x279a0,bytes.fromhex('00680068'),branch(0x279a0,target('dx_guard_config'),False),'dx_guard_config')\n    edit(0x279b0,bytes.fromhex('30b40268'),branch(0x279b0,target('dx_guard_control'),False),'dx_guard_control')\n    worker_changes=changes[len(usb_changes):]")
 v=w/'a17/verify_target.py'
 text=v.read_text();import re
 text,n=re.subn(r'assert len\(changes\)==(\d+)',lambda m:'assert len(changes)=='+str(int(m[1])+5),text);assert n==1
 text=re.sub(r'Verified all (\d+) stock redirects',lambda m:'Verified all '+str(int(m[1])+5)+' stock redirects',text)
 text=text.replace("        marker=f'UA{revision:04d}'.encode('ascii')", "        revision=80\n        marker=f'UA{revision:04d}'.encode('ascii')")
 text=text.replace("image[0xee2f]=0x40+int(str(revision),16)","image[0xee2f]=0x37")
 v.write_text(text)
 shutil.copy(w/'a16/boot_region.h',Path(__file__).parent/'boot_region.h')
 env=dict(os.environ,PYTHONPATH=str(w/'a37'))
 subprocess.run([sys.executable,'-B','-c','from verify_target import assemble_verified; packet,image,_=assemble_verified(direct36=True,priority33=True,yield32=True,paced=True,guarded=True,short_reply=True,yielding=True,lean=True,stream_burst=True,burst_probe=True,progress_timeout=True); from pathlib import Path; Path("/tmp/ua80-candidate.bin").write_bytes(image); Path("/tmp/ua80-candidate.syx").write_bytes(packet)'],cwd=w/'a17',env=env,check=True)
