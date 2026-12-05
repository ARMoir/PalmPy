'use strict';
// One-shot browser USB lifecycle. Protocol and database I/O remain upstream palm-sync.
// Upstream NetSyncConnection expects a six-byte frame header before this
// exact 22-byte wakeup request. Some Sony TJ USB sessions appear to lose
// the header. Recover only an exact match at the beginning of a session.
// Reference: palm-sync src/protocols/sync-connections.ts,
// NET_SYNC_HANDSHAKE_REQUEST_1 and net-sync-protocol.ts.
function createInitialFrameRepair(enabled,log){
  const wakeup=[0x90,0x01,0,0,0,0,0,0,0,0x20,0,0,0,0x08,0x01,0,0,0,0,0,0,0];
  let first=true;
  return chunk=>{
    if(!enabled||!first||!chunk||!chunk.length)return chunk;
    first=false;
    if(chunk.length===wakeup.length&&wakeup.every((byte,i)=>chunk[i]===byte)){
      // Preserve the upstream Buffer type, including browserified Buffer.
      const frame=chunk.constructor.from([1,1,0,0,0,wakeup.length,...wakeup]);
      log('Recovered missing six-byte NetSync header on exact initial wakeup request.');
      return frame;
    }
    const prefix=Array.from(chunk.slice(0,6),byte=>byte.toString(16).padStart(2,'0')).join(' ');
    log('Initial USB input: '+chunk.length+' bytes; first bytes: '+prefix);
    return chunk;
  };
}
// Browser timer methods require their native Window receiver. Do not store
// unbound setTimeout/clearTimeout methods on the injectable clock object.
function makePalmSession(api,log,clock={
  set:(fn,ms)=>globalThis.setTimeout(fn,ms),
  clear:id=>globalThis.clearTimeout(id)
}) {
  function bounded(p,ms,label,signal) {
    return new Promise((resolve,reject)=>{
      let finished=false,timer;
      const finish=(fn,value)=>{if(finished)return;finished=true;clock.clear(timer);signal?.removeEventListener('abort',abort);fn(value);};
      const abort=()=>finish(reject,new Error('Connection cancelled'));
      timer=clock.set(()=>finish(reject,new Error(label+' timed out')),ms);
      Promise.resolve(p).then(v=>finish(resolve,v),e=>finish(reject,e));
      if(signal?.aborted)abort();else signal?.addEventListener('abort',abort,{once:true});
    });
  }
  const abortCheck=signal=>{if(signal.aborted)throw Error('Connection cancelled');};
  const describe=e=>e?.message||String(e);
  async function run(device,operation,signal,onStage) {
    let stream=null,connection=null,setup=null,setupDone=true,phase='opening',started=false,result=null,error=null,cleanupOK=true,acknowledged=false,closing=false,requestsAllowed=false,transportFault=null;
    const stage=(name,detail)=>{phase=name;onStage(name,detail);log(detail);};
    const initialize=async(fn,label)=>{
      abortCheck(signal);setupDone=false;
      setup=Promise.resolve().then(()=>{abortCheck(signal);return fn();}).finally(()=>{setupDone=true;});
      return bounded(setup,12000,label,signal);
    };
    const id=api.toUsbId(device),cfg=api.USB_DEVICE_CONFIGS_BY_ID[id];
    try {
      if(!cfg)throw Error('Unsupported Palm USB device '+id);
      stage('opening',`Found device ${id} - ${cfg.label}`);
      await initialize(()=>device.open(),'USB open');
      if(!device.configuration) {
        const value=device.configurations?.[0]?.configurationValue;
        if(value==null)throw Error('No USB configuration available');
        await initialize(()=>device.selectConfiguration(value),'USB configuration');
      }
      const iface=device.configuration?.interfaces?.[0];
      if(!iface)throw Error('No USB interface available');
      await initialize(()=>device.claimInterface(iface.interfaceNumber),'USB interface claim');
      log(`Claimed interface ${iface.interfaceNumber}`);
      stage('initializing','Reading Palm USB endpoint configuration');
      // These tables are public members of the upstream server; do not start its polling loop.
      const helper=new api.UsbSyncServer(async()=>{});
      let endpoints=await initialize(()=>helper.USB_INIT_FNS[cfg.initType](device),'USB endpoint discovery');
      if(!endpoints){
        const ep=iface.alternate.endpoints.filter(e=>e.type==='bulk'&&e.packetSize===64);
        const input=ep.find(e=>e.direction==='in'),output=ep.find(e=>e.direction==='out');
        if(!input||!output)throw Error('Could not identify HotSync endpoints');
        endpoints={inEndpoint:input.endpointNumber,outEndpoint:output.endpointNumber};
      }
      log(`Connection configuration: ${JSON.stringify(endpoints)}; ${cfg.protocolStackType}`);
      abortCheck(signal);
      // The upstream _write does not catch a rejected transferOut promise.
      // Keep its read path, but report write failures through the stream callback.
      const repairFirstFrame=createInitialFrameRepair(id==='054c:0169'&&cfg.protocolStackType==='netSync',log);
      class SafeUsbStream extends api.UsbConnectionStream {
        push(chunk,encoding){
          return super.push(repairFirstFrame(chunk),encoding);
        }
        _write(chunk,encoding,callback){
          if(signal.aborted||closing){callback(Error('Connection cancelled'));return;}
          Promise.resolve().then(()=>{
            if(signal.aborted||closing)throw Error('Connection cancelled');
            return device.transferOut(endpoints.outEndpoint,chunk.buffer.slice(chunk.byteOffset,chunk.byteOffset+chunk.byteLength));
          }).then(r=>{
            if(r.status!=='ok')callback(Error('USB write failed: '+r.status));else callback(null);
          },callback);
        }
      }
      stream=new SafeUsbStream(device,endpoints);
      stream.on('error',e=>{if(!closing)log('USB stream: '+describe(e));});
      connection=new helper.USB_PROTOCOL_STACKS[cfg.protocolStackType](stream);
      stage('handshake','USB opened. Waiting for HotSync handshake.');
      const handshakeStart=Date.now();
      await bounded(connection.doHandshake(),25000,'HotSync handshake',signal);
      log(`Handshake complete (${Date.now()-handshakeStart} ms)`);
      stage('startup','Reading Palm system and user information');
      await bounded(connection.start(),15000,'HotSync session startup',signal);
      abortCheck(signal);
      // Never allow late continuations from a cancelled operation to issue new DLP requests.
      const execute=connection.dlpConnection.execute.bind(connection.dlpConnection);
      requestsAllowed=true;
      connection.dlpConnection.execute=async (...args)=>{
        abortCheck(signal);
        if(transportFault)throw transportFault;
        if(!requestsAllowed)throw Error('HotSync session closed');
        const name=args[0]?.constructor?.name||'DLP command';
        try {
          // Every acknowledged DLP command starts a new inactivity deadline.
          // A large install or backup can continue while replies are arriving.
          return await bounded(execute(...args),15000,name,signal);
        }catch(e){
          if(signal.aborted||e.message===name+' timed out'){
            transportFault=e;
            requestsAllowed=false;
            closing=true;
            log('DLP transport stopped: '+describe(e));
          }
          throw e;
        }
      };
      started=true;
      stage('transfer','HotSync handshake and session startup completed.');
      try{result=await bounded(operation(connection.dlpConnection),30*60*1000,'Transfer',signal);}
      catch(e){error=e;log('Transfer error: '+describe(e));}
      if(transportFault){error=error||transportFault;}
      if(!signal.aborted&&!transportFault&&error?.message!=='Transfer timed out'){
        stage('finishing','Waiting for Palm to acknowledge end of HotSync');
        try{await bounded(connection.end(),15000,'End of HotSync',signal);acknowledged=true;log('End of HotSync acknowledged.');}
        catch(e){error=error||e;log(describe(e));}
      }
    }catch(e){error=e;log(`${phase}: ${describe(e)}`);}
    finally{
      if(connection&&error&&!started){
        const events=connection.recorder?.dataEvents||[];
        const stats=type=>events.filter(e=>e.type===type).reduce((n,e)=>n+e.data.length,0);
        log(`Handshake diagnostics: USB received ${stats('read')} bytes, sent ${stats('write')} bytes. No file transfer started.`);
      }
      // Abort the stream first and close only the device selected for this session.
      // close() releases claimed interfaces and cancels pending WebUSB transfers.
      requestsAllowed=false;closing=true;
      stage('cleanup','Closing USB session');
      if(stream){try{stream.destroy();}catch(e){log('Stream close: '+describe(e));}}
      if(!setupDone){
        try{await bounded(setup,2000,'Pending USB setup');}catch(e){log(describe(e));}
      }
      try{if(device.opened)await bounded(device.close(),5000,'USB close');}
      catch(e){log('USB close: '+describe(e));cleanupOK=false;}
      if(!setupDone||device.opened)cleanupOK=false;
      log(cleanupOK?'USB session closed.':'USB cleanup not confirmed; close this tab before another session.');
    }
    return {result,error,started,cleanupOK,acknowledged};
  }
  return {run,bounded};
}
if(typeof module!=='undefined'){module.exports=makePalmSession;module.exports.createInitialFrameRepair=createInitialFrameRepair;}
else window.makePalmSession=makePalmSession;
