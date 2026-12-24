// Passive clock monitor. Preserve the first timestamp across adjoining windows.
function watchClock(port) {
  let first, previous, gaps=[];
  log('Listening for MIDI clock. Comparing arrivals with a 120 BPM reference.');
  port.addEventListener('midimessage', event=>{
    if (event.data.length!==1) return;
    const cmd=event.data[0];
    if (cmd===250 || cmd===251 || cmd===252) {
      log('Transport '+({250:'start',251:'continue',252:'stop'})[cmd]);
      first=undefined;gaps=[];return;
    }
    if (cmd!==248) return;
    const now=event.timeStamp;
    if (first===undefined || now-previous>500 || now<previous) {
      if(first!==undefined)log('Clock discontinuity '+(now-previous).toFixed(2)+' ms');
      first=previous=now;gaps=[];return;
    }
    gaps.push(now-previous);previous=now;
    if (gaps.length===192) {
      const sorted=gaps.slice().sort((a,b)=>a-b);
      const near=ms=>gaps.filter(t=>Math.abs(t-ms)<3).length;
      if(now>first)log('Clock '+(480000/(now-first)).toFixed(2)+' BPM. Tick ms p10/median/p90/max '+
        [19,96,172,191].map(i=>sorted[i].toFixed(2)).join('/')+
        '. Near 20.83/41.67 ms '+near(500/24)+'/'+near(1000/24)+
        '. Intervals in 0.1 ms '+gaps.map(t=>Math.round(t*10)).join(','));
      first=now;gaps=[];
    }
  },{signal:clockAbort.signal});
}
let clockAbort=new AbortController();
