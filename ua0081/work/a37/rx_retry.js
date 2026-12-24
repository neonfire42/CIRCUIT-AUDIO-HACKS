function decodeRxGuard(reply){
 const header=[240,125,67,66,90,2];
 if(reply.length!==62||reply[61]!==247||!header.every((value,i)=>reply[i]===value))return;
 const [checks,slot,reference,readyBefore,firstBefore,firstAfter,readyAfter,outcome,retries,lastInvalid,lastRetry]=Array.from({length:11},(_,i)=>{
    let value=0;
    for(let j=4;j>=0;j--)value=value*128+reply[6+5*i+j];
    return value;
 });
 if(!checks)return 'Capture slot check: no samples';
 const formatWord=value=>value===0xffffffff?'unread':'0x'+value.toString(16).padStart(6,'0');
 const flag=value=>value===0xffffffff?'unread':String(value);
 const status=['stable','pre-transfer check failed','post-transfer ready check failed',
               'addressed first word changed','reference burst disagreed with addressed first word',
               'DMA did not complete normally','ready recovered on a fresh read'][outcome];
 return 'Capture slot check: '+checks+' checks, slot '+slot+', '+status+
        ', ready before/after '+flag(readyBefore)+'/'+flag(readyAfter)+
        ', first word reference/before/after '+[reference,firstBefore,firstAfter].map(formatWord).join('/')+
        (retries?', ready retries '+retries+', last original/retry '+flag(lastInvalid)+'/'+flag(lastRetry):'');
}
