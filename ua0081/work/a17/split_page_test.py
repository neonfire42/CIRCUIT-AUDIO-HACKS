import build,subprocess
p=build.transfer_page('f'*64,1,2,27,True)
s=p[p.index('let clockPort;'):p.index('async function closePorts')]
s+=p[p.index('function decodeHealth'):p.index('function readDiagnostic')]
s+="""
const assert=require('assert'),lines=[],log=t=>lines.push(t);
let receive, listeners=0;
const port={addEventListener:(type,cb)=>{listeners++;receive=cb}};
watchClock(port);
for(let i=0;i<=96;i++){
 if(i===24)watchClock(port);
 receive({data:[248],timeStamp:i*1000/48});
}
assert.equal(listeners,1);
assert.equal(lines.filter(x=>x.includes('120.00 BPM')).length,2);
const msg=new Uint8Array(39);msg.set([240,125,67,66,86,1,19,108]);msg[33]=10;msg[38]=247;
assert(decodeHealth(msg).includes('Split blocks completed: 10'));
console.log('Clock and health decoder passed');
"""
subprocess.run(['node','-e',s],check=True)
