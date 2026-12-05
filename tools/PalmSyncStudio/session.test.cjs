'use strict';
const test=require('node:test');
const assert=require('node:assert/strict');
const makePalmSession=require('./session.js');
function check(x,msg){if(!x)throw Error(msg);}
function fixture({stall=false,closeFail=false,transferFail=false,commandStall=false,swallow=false}={}){
 const calls=[],timers=new Map();let serial=0,resolveHandshake,resolveCommand;
 const clock={set(fn,ms){const key=++serial;timers.set(key,{fn,ms});return key;},clear(k){timers.delete(k);}};
 const device={opened:false,configuration:{interfaces:[{interfaceNumber:0,alternate:{endpoints:[]}}]},async open(){this.opened=true;calls.push('open');},async claimInterface(){calls.push('claim');},async close(){calls.push('close');if(closeFail)throw Error('close failed');this.opened=false;}};
 class Stream{on(){}destroy(){calls.push('destroy');}}
 class Conn{constructor(){this.dlpConnection={execute:async()=>{calls.push('command');if(commandStall)return new Promise(r=>resolveCommand=r);}};this.recorder={dataEvents:[]};}doHandshake(){calls.push('handshake');return stall?new Promise(r=>resolveHandshake=r):Promise.resolve();}async start(){calls.push('start');}async end(){calls.push('end');}}
 const api={toUsbId:()=> '054c:0169',USB_DEVICE_CONFIGS_BY_ID:{'054c:0169':{label:'Sony TJ',initType:'generic',protocolStackType:'netSync'}},UsbConnectionStream:Stream,UsbSyncServer:class{constructor(){this.USB_INIT_FNS={generic:async()=>({inEndpoint:2,outEndpoint:1})};this.USB_PROTOCOL_STACKS={netSync:Conn};}}};
 const runner=makePalmSession(api,()=>{},clock);
 const promise=runner.run(device,async conn=>{calls.push('transfer');if(transferFail)throw Error('write failed');if(commandStall){try{await conn.execute({});}catch(e){if(!swallow)throw e;}if(swallow)try{await conn.execute({});}catch{} }return 'Installed';},fakeSignal,()=>{});
 return {calls,device,promise,timers,resolve:()=>resolveHandshake?.(),resolveCommand:()=>resolveCommand?.()};
}
const fakeSignal={aborted:false,addEventListener(){},removeEventListener(){}};
test('successful install and close',async()=>{const f=fixture();const r=await f.promise;assert.equal(r.result,'Installed');assert.ok(r.acknowledged&&r.cleanupOK);assert.deepEqual(f.calls,['open','claim','handshake','start','transfer','end','destroy','close']);});
test('handshake timeout closes; late handshake cannot write',async()=>{const f=fixture({stall:true});for(let i=0;i<60&&!f.calls.includes('handshake');i++)await Promise.resolve();const timer=[...f.timers.values()].find(t=>t.ms===25000);assert.ok(timer);timer.fn();const r=await f.promise;assert.equal(r.started,false);assert.ok(r.cleanupOK);f.resolve();await Promise.resolve();assert.ok(!f.calls.includes('transfer'));});
test('close failure blocks reuse',async()=>{const r=await fixture({closeFail:true}).promise;assert.equal(r.cleanupOK,false);});
test('post-write failure is not a handshake failure',async()=>{const r=await fixture({transferFail:true}).promise;assert.ok(r.started&&r.error&&r.cleanupOK);});

test('unanswered DLP command times out after 15 seconds and closes',async()=>{
  const f=fixture({commandStall:true});
  for(let i=0;i<100&&!f.calls.includes('command');i++)await Promise.resolve();
  const timer=[...f.timers.values()].find(t=>t.ms===15000);
  assert.ok(timer);timer.fn();
  const r=await f.promise;
  assert.ok(r.started&&r.error&&r.cleanupOK);
  assert.match(r.error.message,/timed out/);
  assert.ok(!r.acknowledged&&!f.calls.includes('end'));
  assert.ok(!f.device.opened);f.resolveCommand();
});
test('a caught command timeout cannot permit another DLP command or report success',async()=>{
  const f=fixture({commandStall:true,swallow:true});
  for(let i=0;i<100&&!f.calls.includes('command');i++)await Promise.resolve();
  const timer=[...f.timers.values()].find(t=>t.ms===15000);
  assert.ok(timer);timer.fn();
  const r=await f.promise;
  assert.ok(r.error&&r.cleanupOK);
  assert.equal(f.calls.filter(x=>x==='command').length,1);
  assert.ok(!r.acknowledged&&!f.calls.includes('end'));
  f.resolveCommand();
});

// Node's native timers accept arbitrary receivers, unlike browser timers.
// Simulate a brand-checked browser timer in a separate global context.
test('default timer clock preserves browser Window receiver',async()=>{
  const vm=require('node:vm');
  const fs=require('node:fs');
  const source=fs.readFileSync(require.resolve('./session.js'),'utf8');
  const context=vm.createContext({module:{exports:{}},setTimeoutHost:setTimeout,clearTimeoutHost:clearTimeout});
  vm.runInContext(`
    globalThis.setTimeout=function(fn,ms){
      'use strict';
      if(this!==globalThis)throw new TypeError('Illegal invocation');
      return setTimeoutHost(fn,ms);
    };
    globalThis.clearTimeout=function(id){
      'use strict';
      if(this!==globalThis)throw new TypeError('Illegal invocation');
      return clearTimeoutHost(id);
    };
  `,context);
  vm.runInContext(source,context);
  const session=context.module.exports({},()=>{});
  assert.equal(await session.bounded(Promise.resolve('ok'),100,'test'),'ok');
  await assert.rejects(session.bounded(new Promise(()=>{}),1,'test'),/test timed out/);
});

const repair=makePalmSession.createInitialFrameRepair;
const wakeup=Buffer.from([0x90,1,0,0,0,0,0,0,0,0x20,0,0,0,8,1,0,0,0,0,0,0,0]);
test('headerless Sony initial wakeup gains a valid NetSync frame',()=>{
  const logs=[];const fix=repair(true,m=>logs.push(m));
  const framed=fix(wakeup);
  assert.equal(framed.length,28);assert.deepEqual([...framed.slice(0,6)],[1,1,0,0,0,22]);
  assert.deepEqual([...framed.slice(6)],[...wakeup]);assert.equal(logs.length,1);
  assert.equal(fix(wakeup),wakeup);
});
test('normal and fragmented NetSync frames are passed through unchanged',()=>{
  const header=Buffer.from([1,1,0,0,0,22]);
  const fix=repair(true,()=>{});
  assert.equal(fix(header),header);assert.equal(fix(wakeup),wakeup);
  const framed=Buffer.concat([header,wakeup]);assert.equal(repair(true,()=>{})(framed),framed);
});
test('unknown payloads, non-Sony devices and empty input are not changed',()=>{
  const other=Buffer.from(wakeup);other[0]=0x91;
  assert.equal(repair(true,()=>{})(other),other);
  assert.equal(repair(false,()=>{})(wakeup),wakeup);
  const fix=repair(true,()=>{});assert.equal(fix(null),null);
  assert.equal(fix(Buffer.alloc(0)).length,0);assert.equal(fix(wakeup).length,28);
});

test('Sony wakeup with variable fields is preserved and framed',()=>{
  const actual=Buffer.from(wakeup);
  actual[9]=0x21;actual[20]=0x7f;
  const result=repair(true,()=>{})(actual);
  assert.deepEqual([...result.slice(0,6)],[1,1,0,0,0,22]);
  assert.deepEqual([...result.slice(6)],[...actual]);
});
test('incorrect length or second opcode is not repaired',()=>{
  const wrong=Buffer.from(wakeup);wrong[1]=2;
  assert.equal(repair(true,()=>{})(wrong),wrong);
  const short=wakeup.slice(0,21);
  assert.equal(repair(true,()=>{})(short),short);
});

const writeFrame=makePalmSession.writeUsbFrame;
function usbFrame(size){
 const frame=Buffer.alloc(size+6);frame[0]=1;frame[1]=1;
 frame[2]=(size>>>24)&255;frame[3]=(size>>>16)&255;frame[4]=(size>>>8)&255;frame[5]=size&255;
 for(let i=6;i<frame.length;i++)frame[i]=i&255;
 return frame;
}
test('large Sony NetSync frame splits header and body without changing bytes',async()=>{
 const raw=usbFrame(10000);const writes=[];
 const device={async transferOut(endpoint,data){assert.equal(endpoint,1);writes.push(new Uint8Array(data));return {status:'ok',bytesWritten:data.byteLength};}};
 await writeFrame(device,1,raw,true,()=>{},()=>{});
 assert.deepEqual(writes.map(x=>x.length),[6,4096,4096,1808]);
 assert.deepEqual(writes.flatMap(x=>[...x]),[...raw]);
});
test('small or non-Sony frame keeps the working single-write path',async()=>{
 for(const [raw,split] of [[usbFrame(50),true],[usbFrame(10000),false]]){
  const lengths=[];const device={async transferOut(_,data){lengths.push(data.byteLength);return {status:'ok',bytesWritten:data.byteLength};}};
  await writeFrame(device,1,raw,split,()=>{},()=>{});
  assert.deepEqual(lengths,[raw.length]);
 }
});
test('short USB write rejects without sending the remaining resource',async()=>{
 const writes=[];const device={async transferOut(_,data){writes.push(data.byteLength);return {status:'ok',bytesWritten:data.byteLength-1};}};
 let error;try{await writeFrame(device,1,usbFrame(10000),true,()=>{},()=>{});}catch(e){error=e;}
 assert.match(error.message,/Short USB write/);assert.deepEqual(writes,[6]);
});
test('cancelled split write stops before sending another chunk',async()=>{
 const writes=[];let cancelled=false;
 const device={async transferOut(_,data){writes.push(data.byteLength);cancelled=true;return {status:'ok',bytesWritten:data.byteLength};}};
 let error;try{await writeFrame(device,1,usbFrame(10000),true,()=>{if(cancelled)throw Error('cancelled');},()=>{});}catch(e){error=e;}
 assert.match(error.message,/cancelled/);assert.deepEqual(writes,[6]);
});
