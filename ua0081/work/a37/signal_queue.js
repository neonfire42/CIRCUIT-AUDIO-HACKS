const runPhaseButton=get('runPhase');
let measuringPhase=false;
const phaseModes={
  capture:{label:'Recording only',capture:true,playback:false},
  playback:{label:'Playback only',capture:false,playback:true},
  duplex:{label:'Simultaneous playback and recording',capture:true,playback:true}
};

async function phaseSnapshot(){
  const capture=await readDiagnostic(83,data=>decodeAudioStatus(data)&&{
    open:!!(data[6]&16),
    blocks:data.slice(8,13).reduce((n,b,i)=>n+b*128**i,0),
    silence:data.slice(39,44).reduce((n,b,i)=>n+b*128**i,0)
  },'baseline capture');
  const playback=await readDiagnostic(87,data=>{
    const summary=decodePlayback(data);
    if(!summary)return;
    const value=i=>data.slice(6+5*i,11+5*i).reduce((n,b,j)=>n+b*128**j,0);
    return {open:!!(value(0)&1),blocks:value(4),gaps:value(3)};
  },'baseline playback');
  const lifecycle=await readDiagnostic(97,data=>data.length===72&&data[4]===97&&data[5]===1?Array.from({length:13},(_,i)=>data.slice(6+5*i,11+5*i).reduce((n,b,j)=>n+b*128**j,0)):null,'USB lifecycle');
  log('USB lifecycle [done,bytes,suppressed,queued,rejected,arm,armFail,stale,opens,closes,generation,pending,fill]: '+JSON.stringify(lifecycle));
  const queue=await readDiagnostic(98,data=>data.length===72&&data[4]===98&&data[5]===1?Array.from({length:13},(_,i)=>data.slice(6+5*i,11+5*i).reduce((n,b,j)=>n+b*128**j,0)):null,'queue profiler');
  log('Queue profiler [overflow,invalid,flushFrames,flushGap,flushUnder,high,readyBusy,pulls,readyReads,deferred,head,tail,generation]: '+JSON.stringify(queue));
  const signal=await readDiagnostic(99,data=>data.length===37&&data[4]===99&&data[5]===1?Array.from({length:6},(_,i)=>data.slice(6+5*i,11+5*i).reduce((n,b,j)=>n+b*128**j,0)):null,'signal audit');
  log('Signal audit [sampled,nonzero,peak,lastWord,disagree,bytes]: '+JSON.stringify(signal));
  return {capture,playback,lifecycle,queue,signal};
}

runPhaseButton.onclick=async()=>{
  if(transfer||reconnecting||measuringPhase)return;
  measuringPhase=true;
  runPhaseButton.disabled=true;
  const mode=phaseModes[get('phaseMode').value];
  try {
    const identity=await identify(true);
    if(!identity.marker||identity.bootloader)throw Error('Run this test on Workload Baseline in normal mode.');
    const requested=mode.capture?(mode.playback?0:1):2;
    const decodeWorkload=data=>data.length===12&&data[4]===95&&data[5]===1&&data[11]===247
      ? {mode:data[6],capturePhase:data[7],playbackRunning:!!data[8],playbackOpen:!!data[9],captureOpen:!!data[10]}:null;
    const selected=await readDiagnostic([94,92,93][requested],decodeWorkload,'workload selection');
    if(selected.mode!==requested)throw Error('The firmware did not select the requested workload.');
    await new Promise(resolve=>setTimeout(resolve,2000));
    const applied=await readDiagnostic(95,decodeWorkload,'workload state');
    const matches=state=>state.mode===requested&&
      (mode.capture?state.capturePhase===3&&state.captureOpen:state.capturePhase===2)&&
      state.playbackRunning===mode.playback&&(!mode.playback||state.playbackOpen);
    if(!matches(applied))throw Error('The requested DSP paths did not settle. Keep both streams active and retry.');
    const before=await phaseSnapshot();
    log('Baseline start '+mode.label+'; capture blocks '+before.capture.blocks+
        ', playback blocks '+before.playback.blocks+', packet gaps '+before.playback.gaps);
    const timeStart=performance.now();
    const stamps=[];
    const port=input;
    const listen=event=>{
      if(event.data.length===1&&event.data[0]===248&&event.timeStamp>=timeStart)stamps.push(event.timeStamp);
    };
    ui.device.textContent='Measuring '+mode.label+' for 30 seconds.';
    port.addEventListener('midimessage',listen);
    try{await new Promise(resolve=>setTimeout(resolve,30000));}
    finally{port.removeEventListener('midimessage',listen);}
    const after=await phaseSnapshot();
    const captured=after.capture.blocks-before.capture.blocks;
    const silence=after.capture.silence-before.capture.silence;
    const played=after.playback.blocks-before.playback.blocks;
    const gaps=after.playback.gaps-before.playback.gaps;
    const finished=await readDiagnostic(95,decodeWorkload,'workload state');
    if(!matches(finished)||captured<0||played<0||gaps<0||silence<0||
       (mode.capture?captured===0:captured!==0)||(mode.playback?played===0:played!==0))
      throw Error('The streams changed or an expected stream did not carry audio during the test.');
    const windows=[];
    let longest=0;
    for(let i=1;i<stamps.length;i++){
      const gap=stamps[i]-stamps[i-1];
longest=Math.max(longest,gap);
      if(i%48===0&&stamps[i]>stamps[i-48])
        windows.push(120000/(stamps[i]-stamps[i-48]));
    }
    if(windows.length<10||stamps.at(-1)-stamps[0]<25000)
      throw Error('Too little MIDI clock data. Run the pattern throughout the test.');
    windows.sort((a,b)=>a-b);
    const elapsed=(stamps.at(-1)-stamps[0])/1000;
    const median=(windows[Math.floor((windows.length-1)/2)]+windows[Math.floor(windows.length/2)])/2;
    log('Baseline result '+mode.label+'; clock seconds '+elapsed.toFixed(2)+
        ', BPM minimum/median/maximum '+[windows[0],median,windows.at(-1)].map(x=>x.toFixed(2)).join('/')+
        ', longest MIDI clock gap '+longest.toFixed(2)+' ms, capture blocks '+captured+
        ', playback blocks '+played+', playback packet gaps '+gaps+
        ', inserted capture silence frames '+silence);
    ui.device.textContent='Saved '+mode.label+' results in the transfer log.';
  }catch(error){
    ui.device.textContent=error.message;
    log('Baseline incomplete '+mode.label+'; '+error.message);
  }finally{
    measuringPhase=false;
    runPhaseButton.disabled=false;
    controls();
  }
};
