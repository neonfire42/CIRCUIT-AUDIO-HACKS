// After a complete, acknowledged transfer only. Never retry a write.
let reconnecting=false;
async function finish32(reason,count){
 clearTimeout(timeout);
 transfer=null;
 ui.device.textContent=reason;
 log(reason);
 reconnecting=reason.startsWith('Device reported success.') &&
   reason.endsWith('Sent '+count+' of '+count+' messages.');
 controls();
 try {
   await closePorts();
   if(!reconnecting)return;
   ui.device.textContent='Transfer complete. Waiting for A33 to reboot.';
   for(let attempt=0;attempt<30;attempt++){
     await new Promise(resolve=>setTimeout(resolve,1000));
     if(![...midi.inputs.values()].some(p=>p.state==='connected'&&/circuit (tracks|trk 33)\b/i.test(p.name)))continue;
     try {
       const identity=await identify();
       if(identity.marker&&!identity.bootloader){
         watchClock(input);
         ui.device.textContent='A33 verified. Clock monitoring active.';
         log(ui.device.textContent);
         return;
       }
       await closePorts();
       if(!identity.bootloader)break;
     }catch(error){
       log(error.message);
       await closePorts();
     }
   }
   ui.device.textContent='Transfer complete. A33 unverified. Click Identify Circuit Tracks after reboot.';
   log(ui.device.textContent);
 }finally{reconnecting=false;controls();}
}
