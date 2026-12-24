function decodeDma(d){
 if(d.length!==72||![240,125,67,66,87,4].every((x,i)=>d[i]===x)||d[71]!==247)return;
 const [matched,used,fallback,reason,attempts,last,max,skipped,period,first,count,detail,shifts]=Array.from({length:13},(_,i)=>{
   let v=0;for(let k=4;k>=0;k--)v=v*128+d[6+5*i+k];return v;
 });
 const state=reason?['','comparison mismatch','invalid padding','late or incomplete transfer','bus retirement failure','unexpected hardware configuration'][reason]:matched>=16?'qualified':'qualifying';
 const us=t=>period?(1000*t/period).toFixed(1):'?';
 const comparison=count
   ?', first differing byte '+first+' (polled '+((detail>>>8)&255)+', DMA '+(detail&255)+
    '), differences '+count+'/129, padding polled '+((detail>>>16)&255)+' DMA '+(detail>>>24)+
    ', shifted matches at -1/+1/-3/+3 bytes '+[0,8,16,24].map(n=>(shifts>>>n)&255).join('/')+' of 122'
   :reason===2?', DMA padding '+(detail>>>24):'';
 return 'DMA '+state+' | attempts '+attempts+', matches '+matched+', accepted '+used+', fallback events '+fallback+', skipped '+skipped+', last/peak '+us(last)+'/'+us(max)+' us'+comparison;
}
