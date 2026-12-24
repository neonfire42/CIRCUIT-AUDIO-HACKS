"""Compare A22 and A24 queue output on identical producer/USB schedules."""
import subprocess,tempfile
from pathlib import Path
src=r"""
#define AUDIO_QUEUE_FRAMES 1152
#define AUDIO_PRIME_FRAMES 1088
#define AUDIO_LOW_WATERMARK 1056
#define AUDIO_HIGH_WATERMARK 1120
#include <tracks_duplex.c>
#include <assert.h>
#include <stdio.h>
int main(void){
 Audio a={0};unsigned seed=1;
 int16_t pcm[64];uint8_t pkt[196];
 for(unsigned i=0;i<60000;i++){
   seed=1664525u*seed+1013904223u;
   unsigned count= i%1000<500 ? 1+(seed>>30) : (seed>>31);
   while(count--){
     for(unsigned j=0;j<64;j++)pcm[j]=(int16_t)(seed+j*31337u);
     int success=a.ic<=N-32;
     assert(capture(&a,pcm)==success);
   }
   unsigned n=transmit(&a,pkt,sizeof pkt);
   assert(n>=188&&n<=196&&queue_ok(&a));
   fwrite(&n,sizeof n,1,stdout);fwrite(pkt,1,n,stdout);
 }
 a.stamp^=1;
 assert(!transmit(&a,pkt,sizeof pkt)&&a.fault);
}
"""
with tempfile.TemporaryDirectory() as d:
    outputs=[]
    for flags in ([],['-DAUDIO_LEAN']):
        exe=d+'/queue'
        subprocess.run(['clang','-I',str(Path(__file__).resolve().parents[1]/'a16'),'-O2','-fsanitize=undefined','-fno-sanitize-recover=all',*flags,'-x','c','-','-o',exe],input=src.encode(),check=True)
        outputs.append(subprocess.check_output([exe]))
    assert outputs[0]==outputs[1]
    print('60,000 USB packets byte-identical including wrap, underflow and full queues')
