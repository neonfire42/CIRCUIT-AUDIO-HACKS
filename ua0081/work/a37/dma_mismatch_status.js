function decodeDma(d){
 if(d.length!==72||![240,125,67,66,87,5].every((x,i)=>d[i]===x)||d[71]!==247)return;
 const [matched,used,fallback,reason,attempts,last,max,skipped,period,count,...mismatches]=Array.from({length:13},(_,i)=>{
   let v=0;for(let k=4;k>=0;k--)v=v*128+d[6+5*i+k];return v;
 });
 const state=reason?['','comparison mismatch','invalid padding','late or incomplete transfer','bus retirement failure','unexpected hardware configuration'][reason]:matched>=16?'qualified':'qualifying';
 const us=t=>period?(1000*t/period).toFixed(1):'?';
 const comparison=count?', differences '+count+'/129, '+mismatches.slice(0,Math.min(count,3)).map(value=>
    'byte '+(value&255)+' (polled '+((value>>>8)&255)+', DMA '+((value>>>16)&255)+')'
 ).join(', '):'';
 return 'DMA '+state+' | attempts '+attempts+', matches '+matched+', accepted '+used+', fallback events '+fallback+', skipped '+skipped+', last/peak '+us(last)+'/'+us(max)+' us'+comparison;
}
