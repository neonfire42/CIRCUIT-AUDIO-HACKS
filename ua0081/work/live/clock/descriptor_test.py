"""Offline only. Test a replacement configuration getter, never write it to firmware."""
from build import P,unpack,sha,struct,check
import tempfile,subprocess
stock=unpack(P('Tracks4486-Stock.syx').read_bytes())
check(sha(stock)=='b897e0f01c403974eafae32074876234f2da7ef834796a485993acf01423f8da')
def u32(n):return struct.unpack_from('<I',stock,n-0x8010000)[0]
assert u32(0x805a46c)==u32(0x805a470)==0x805b57b
assert stock[0x4b57a:0x4b582].hex()=='5e21018002487047'
assert u32(0x805b588)==0x8059a90
cfg=stock[0x49a90:0x49a90+94]
with tempfile.TemporaryDirectory() as root:
 d=P(root)
 (d/'check.c').write_text('''#include "tracks_usb.c"
#include <stdio.h>
#include <assert.h>
int main(void){
 uint8_t d[300]={'''+','.join(map(str,cfg))+'''};
 Ports p; unsigned n=extend_config(d,94,sizeof d,&p);
 assert(n==276 && (d[2]+256*d[3])==276 && d[4]==5);
 assert(p.in==130&&p.out==2&&p.fb==131);
 return fwrite(d,1,n,stdout)==n?0:1;
}''')
 for c in [2,8]:
  subprocess.run(['clang','-I.',f'-DCAP={c}',str(d/'check.c'),'-o',str(d/'check')],check=True)
  data=subprocess.check_output([str(d/'check')])
  assert data[5:94]==cfg[5:]
  i=0;eps={}
  while i<len(data):
   n=data[i];assert 2<=n<=len(data)-i
   if data[i+1]==5:eps[data[i+2]]=int.from_bytes(data[i+4:i+6],'little')
   i+=n
  assert eps=={1:64,129:64,130:c*98,2:196,131:3}
  print(c,'capture channels:',len(data),'configuration bytes, endpoint sizes',eps)
 # Use MOVW so 276 is never truncated to an 8-bit immediate.
 (d/'get.s').write_text('.syntax unified\n.thumb\n.cpu cortex-m7\n.text\n.thumb_func\nget:\n movw r1,#276\n strh r1,[r0]\n adr r0,config\n bx lr\n.balign 4\nconfig:\n.space 276\n')
 subprocess.run(['clang','-target','arm-none-eabi','-c',str(d/'get.s'),'-o',str(d/'get.o')],check=True)
 print('16-bit length getter assembled in isolation')
