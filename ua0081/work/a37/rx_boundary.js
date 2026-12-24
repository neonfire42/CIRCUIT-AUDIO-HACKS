function decodeRxPrefix(reply){
 const header=[240,125,67,66,91,1];
 if(reply.length!==23||reply[22]!==247||!header.every((value,i)=>reply[i]===value))return;
 if(!reply[6])return 'Capture DMA word probe: no completed reply sampled';
 const bytes=Array.from({length:6},(_,i)=>reply[7+2*i]+128*reply[8+2*i]);
 const hex=values=>values.map(value=>value.toString(16).padStart(2,'0')).join(' ');
 return 'Capture DMA word probe: polled '+hex(bytes.slice(0,3))+
        ', raw DMA '+hex(bytes.slice(3))+
        ', matches by DMA offset 0–2 (out of 3 minus offset): '+Array.from(reply.slice(19,22)).join('/');
}
