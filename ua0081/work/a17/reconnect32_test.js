const assert=require('node:assert/strict');
let timeout, transfer, input, monitors=0, requests=0, marker=true;
const ui={device:{}},midi={inputs:new Map()};
function controls(){}
function log(){}
function setTimeout(fn){fn();}
async function closePorts(){input=null;}
async function identify(){requests++;input={};return {marker,bootloader:false};}
function watchClock(port){assert(port);monitors++;}
const finish=eval(require('fs').readFileSync(__dirname+(process.argv[2]==='33'?'/reconnect33.js':'/reconnect32.js'),'utf8')+'\nfinish32');
(async()=>{
 const ok='Device reported success. Waiting for automatic A32 verification. Sent 10 of 10 messages.';
 await finish(ok,10);assert.equal(requests,0);
 midi.inputs.set(0,{name:process.argv[2]==='33'?'Circuit Tracks MIDI':'Circuit Trk 32 MIDI',state:'connected'});
 await finish(ok,11);await finish('Failed. Sent 10 of 10 messages.',10);assert.equal(requests,0);
 marker=false;await finish(ok,10);assert.equal(monitors,0);
 marker=true;await finish(ok,10);assert.equal(monitors,1);assert.equal(requests,2);
 if(process.argv[2]==='33'){
   midi.inputs.get(0).name='Circuit Trk 33 MIDI';
   await finish(ok,10);assert.equal(monitors,2);
 }
 console.log('Reboot timeout, incomplete, failure, wrong marker and successful reconnect passed');
})();
