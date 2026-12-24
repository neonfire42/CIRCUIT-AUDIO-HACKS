// Replay Web MIDI messages in memory. No actual device access.
const fs=require('fs'),assert=require('assert'),vm=require('vm');
const html=fs.readFileSync('Capture.html','utf8');
const panel={},input={name:'Circuit Tracks',state:'connected',open(){},close(){}};
let counter=true;
const replies=JSON.parse(require('child_process').execFileSync('python3',['replay.py'],{encoding:'utf8'}));
const output={...input,send(q){
 assert(q.length===96&&q[95]===247&&q[0]===240&&q[1]===125&&q[2]===67&&q[3]===65);
 const p=replies[counter?1:0][q[4]];
 input.onmidimessage({data:Uint8Array.from(p)})
}};
const context={document:{getElementById:()=>panel},navigator:{requestMIDIAccess:async()=>({inputs:[input],outputs:[output]})},setTimeout,clearTimeout};
vm.runInNewContext(html.split('<script>')[1].split('</script>')[0],context);
(async()=>{
 for(counter of [true,false]){
 const b=new DataView(context.wav(await context.read()));
 for(let i=0;i<1024;i++)assert.strictEqual(b.getUint16(44+2*i,true),i*317&65535);
 assert(panel.textContent.includes(counter?'79200, 79200':'unavailable'));
 }
 console.log('Web MIDI replay, counter fallback and stereo WAV passed')
})().catch(e=>{console.error(e);process.exitCode=1})
