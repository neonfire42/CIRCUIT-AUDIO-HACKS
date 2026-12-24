const fs=require('fs'),assert=require('assert/strict');
const dir='outputs/Tracks4486-Named/';
const code=[...fs.readFileSync(dir+'Circuit-Tracks-USB-Audio-Offline.html','utf8').matchAll(/<script[^>]*>([\s\S]*?)<\/script>/g)].map(m=>m[1]).join('\n');
async function test(src,valid){
 let checks=0;
 const state=new Function('document','window','confirm',src+';identify=async()=>{checks++;return {bootloader:false}};let checks=0;return {ui,startup,get:()=>messages,count:()=>checks}')({getElementById:()=>({})},{addEventListener(){}},()=>true);
 await state.startup;
 assert.equal(state.ui.flash.disabled,!valid);
 if(valid)assert.deepEqual(Buffer.concat(state.get()),fs.readFileSync(dir+'Tracks4486-Audio-A36-EXPERIMENTAL.syx'));
 await state.ui.flash.onclick();
 assert.equal(state.count(),valid?1:0);
 if(valid)assert.match(state.ui.device.textContent,/did not identify/);
}
(async()=>{await test(code,true);await test(code.replace('59bcde83','00000000'),false);console.log('Offline startup, exact payload, corrupt digest lock and normal mode refusal passed')})()
