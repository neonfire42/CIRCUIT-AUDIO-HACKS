const fs=require('node:fs'), assert=require('node:assert/strict');
const page=fs.readFileSync('github-v1/Circuit-Tracks-USB-Audio.html','utf8');
const script=[...page.matchAll(/<script[^>]*>([\s\S]*?)<\/script>/g)].map(m=>m[1]).join('\n');
const stock=fs.readFileSync('work/probe/Tracks4486-Stock.syx');
const expected=fs.readFileSync('outputs/Tracks4486-RenameFix/Tracks4486-Audio-A36-EXPERIMENTAL.syx');
async function check(code,valid){
 const run=new Function('document','window',code+';return {ui,get:()=>messages}');
 const {ui,get}=run({getElementById:()=>({})},{addEventListener(){}});
 ui.image.files=[];
 await ui.image.onchange();
 assert.equal(get(),null);assert(ui.flash.disabled);
 ui.image.files=[new File([stock.subarray(1)],'short.syx')];
 await ui.image.onchange();assert.equal(get(),null);assert(ui.flash.disabled);
 ui.image.files=[new File([stock],'original.syx')];
 await ui.image.onchange();
 assert(ui.flash.disabled);
 if(valid){
  assert.equal(get()?.length,11787,ui.file.textContent);
  assert.deepEqual(Buffer.concat(get()),expected);
  const bad=Buffer.from(stock);bad[500]^=1;
  ui.image.files=[new File([bad],'modified.syx')];await ui.image.onchange();
  assert.match(ui.file.textContent,/Wrong firmware/);
 }
 assert.equal(get(),null);assert(ui.flash.disabled);
}
(async()=>{await check(script,true);await check(script.replace('6fd4b321','00000000'),false);console.log('Exact image, input rejection, output rejection and flash lock passed')})()
