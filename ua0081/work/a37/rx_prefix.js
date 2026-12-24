function decodeRxPrefix(reply){
 const header=[240,125,67,66,91,1];
 if(reply.length!==66||reply[65]!==247||!header.every((value,i)=>reply[i]===value))return;
 if(!reply[6])return 'Capture DMA prefix: no divergent completed DMA reply sampled';
 const bytes=Array.from({length:24},(_,i)=>reply[7+2*i]+128*reply[8+2*i]);
 const hex=values=>values.map(value=>value.toString(16).padStart(2,'0')).join(' ');
 return 'Capture DMA prefix: polled '+hex(bytes.slice(0,12))+
        ', raw DMA '+hex(bytes.slice(12))+
        ', matches by DMA offset 0–9 (of 117): '+Array.from(reply.slice(55,65)).join('/');
}
