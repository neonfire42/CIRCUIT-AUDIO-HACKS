function decodeTxTiming(reply){
 const header=[240,125,67,66,88,1];
 if(reply.length!==62||reply[61]!==247||!header.every((value,i)=>reply[i]===value))return;
 const values=Array.from({length:11},(_,i)=>{
    let value=0;
    for(let j=4;j>=0;j--)value=value*128+reply[6+i*5+j];
    return value;
 });
 const [count,skipped,period,...phases]=values;
 if(!count||!period)return 'Playback DMA timing: no completed samples; discarded '+skipped;
 const labels=['address and launch','prepare next block','wait and deselect'];
 return 'Playback DMA timing: '+count+' samples, '+skipped+' discarded. '+labels.map((name,i)=>{
    const mean=(16000*phases[2*i]/(period*count)).toFixed(1);
    const peak=(1000*phases[2*i+1]/period).toFixed(1);
    return name+' '+mean+' / '+peak+' µs mean / peak';
 }).join('; ')+'; READY reads '+phases[6]+', deferred '+phases[7];
}
