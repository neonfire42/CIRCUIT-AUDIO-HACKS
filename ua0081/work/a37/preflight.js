function decodeDma(d){
 if(d.length!==67||![240,125,67,66,87,1].every((x,i)=>d[i]===x)||d[66]!==247)return;
 const labels=['AHB1','APB1','CCR','RX CR','RX remaining','RX peripheral','TX CR','TX remaining','TX peripheral','SPI CR1','SPI CR2','Interface flags'];
 return labels.map((label,i)=>{
   let v=0;
   for(let k=4;k>=0;k--)v=v*128+d[6+5*i+k];
   return label+' 0x'+v.toString(16);
 }).join('\n');
}
