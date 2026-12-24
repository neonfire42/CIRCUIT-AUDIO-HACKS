function decodeRxPrefix(reply){
 const header=[240,125,67,66,91,1];
 if(reply.length!==38||reply[37]!==247||!header.every((value,i)=>reply[i]===value))return;
 if(!reply[6])return 'Capture DMA two-word probe: no completed reply sampled';
 const bytes=Array.from({length:12},(_,i)=>reply[7+2*i]+128*reply[8+2*i]);
 const hex=values=>values.map(value=>value.toString(16).padStart(2,'0')).join(' ');
 return 'Capture DMA two-word probe: polled '+hex(bytes.slice(0,6))+
        ', raw DMA '+hex(bytes.slice(6))+
        ', matches by DMA offset 0–5 (out of 6 minus offset): '+Array.from(reply.slice(31,37)).join('/');
}
