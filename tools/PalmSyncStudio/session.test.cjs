'use strict';
const test=require('node:test');
const assert=require('node:assert/strict');
const makePalmSession=require('./session.js');
function check(x,msg){if(!x)throw Error(msg);}
function fixture({stall=false,closeFail=false,transferFail=false}={}){
 const calls=[],timers=new Map();let serial=0,resolveHandshake;
 const clock={set(fn,ms){const key=++serial;timers.set(key,{fn,ms});return key;},clear(k){timers.delete(k);}};
 const device={opened:false,configuration:{interfaces:[{interfaceNumber:0,alternate:{endpoints:[]}}]},async open(){this.opened=true;calls.push('open');},async claimInterface(){calls.push('claim');},async close(){calls.push('close');if(closeFail)throw Error('close failed');this.opened=false;}};
 class Stream{on(){}destroy(){calls.push('destroy');}}
 class Conn{constructor(){this.dlpConnection={execute:async()=>{}};this.recorder={dataEvents:[]};}doHandshake(){calls.push('handshake');return stall?new Promise(r=>resolveHandshake=r):Promise.resolve();}async start(){calls.push('start');}async end(){calls.push('end');}}
 const api={toUsbId:()=> '054c:0169',USB_DEVICE_CONFIGS_BY_ID:{'054c:0169':{label:'Sony TJ',initType:'generic',protocolStackType:'netSync'}},UsbConnectionStream:Stream,UsbSyncServer:class{constructor(){this.USB_INIT_FNS={generic:async()=>({inEndpoint:2,outEndpoint:1})};this.USB_PROTOCOL_STACKS={netSync:Conn};}}};
 const runner=makePalmSession(api,()=>{},clock);
 const promise=runner.run(device,async()=>{calls.push('transfer');if(transferFail)throw Error('write failed');return 'Installed';},fakeSignal,()=>{});
 return {calls,device,promise,timers,resolve:()=>resolveHandshake?.()};
}
const fakeSignal={aborted:false,addEventListener(){},removeEventListener(){}};
test('successful install and close',async()=>{const f=fixture();const r=await f.promise;assert.equal(r.result,'Installed');assert.ok(r.acknowledged&&r.cleanupOK);assert.deepEqual(f.calls,['open','claim','handshake','start','transfer','end','destroy','close']);});
test('handshake timeout closes; late handshake cannot write',async()=>{const f=fixture({stall:true});for(let i=0;i<60&&!f.calls.includes('handshake');i++)await Promise.resolve();const timer=[...f.timers.values()].find(t=>t.ms===25000);assert.ok(timer);timer.fn();const r=await f.promise;assert.equal(r.started,false);assert.ok(r.cleanupOK);f.resolve();await Promise.resolve();assert.ok(!f.calls.includes('transfer'));});
test('close failure blocks reuse',async()=>{const r=await fixture({closeFail:true}).promise;assert.equal(r.cleanupOK,false);});
test('post-write failure is not a handshake failure',async()=>{const r=await fixture({transferFail:true}).promise;assert.ok(r.started&&r.error&&r.cleanupOK);});
