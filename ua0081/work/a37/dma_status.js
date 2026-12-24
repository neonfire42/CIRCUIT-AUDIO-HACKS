function decodeDma(d){
 if(d.length!==62||![240,125,67,66,87,3].every((x,i)=>d[i]===x)||d[61]!==247)return;
 const [matched,used,fallback,reason,attempts,last,max,skipped,period,first,count]=Array.from({length:11},(_,i)=>{
   let v=0;for(let k=4;k>=0;k--)v=v*128+d[6+5*i+k];return v;
 });
 const state=reason?['','comparison mismatch','invalid padding','late or incomplete transfer','bus retirement failure','unexpected hardware configuration'][reason]:matched>=16?'qualified':'qualifying';
 const us=t=>period?(1000*t/period).toFixed(1):'?';
 return 'DMA '+state+' | attempts '+attempts+', matches '+matched+', accepted '+used+', fallback events '+fallback+', skipped '+skipped+', last/peak '+us(last)+'/'+us(max)+' us'+(count?', first differing byte '+first+', differences '+count+'/129':'');
}
