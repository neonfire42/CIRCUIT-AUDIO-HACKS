function decodePlayback(d){
 if(d.length!==62||![240,125,67,66,87,5].every((x,i)=>d[i]===x)||d[61]!==247)return;
 const v=Array.from({length:11},(_,i)=>{let n=0;for(let j=4;j>=0;j--)n=n*128+d[6+i*5+j];return n;});
 const mode=['pending','verified','fallback'][v[10]>>>30];v[10]&=0x3fffffff;
 return 'Write burst '+mode+' | Playback active, received frames, consumed frames, packet gaps, blocks sent, mixer enabled, USB fault, DSP fault, preflight, pending endpoints, silent packets skipped: '+v.join(', ');
}
