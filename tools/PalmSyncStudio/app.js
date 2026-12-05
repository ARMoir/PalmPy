'use strict';
const $=id=>document.getElementById(id);
const ui=Object.fromEntries(['status','hint','reset','retry','progress','files','filelist','overwrite','install','device','list','all','backup','dblist','download','copy','log'].map(id=>[id,$(id)]));
let queue=[],databases=[],selected=new Set(),active=null,loadingFiles=false,downloadUrl=null;
let preferred=null,lastAttempt=null,blocked=false,detachmentRequired=null;
const engine=window.PalmSyncEngine;
function log(text){ui.log.textContent+=`[${new Date().toLocaleTimeString()}] ${text}\n`;ui.log.scrollTop=ui.log.scrollHeight;}
function status(title,hint){ui.status.textContent=title;ui.hint.textContent=hint;}
function progress(done,total){ui.progress.max=Math.max(1,total);ui.progress.value=done;}
function refresh(){const unavailable=!!active||blocked||!engine||!navigator.usb;ui.retry.disabled=unavailable||!lastAttempt;ui.reset.disabled=!!active&&active.stage==='cleanup';ui.install.disabled=unavailable||loadingFiles||!queue.length;ui.list.disabled=unavailable;ui.all.disabled=unavailable||!databases.length;ui.backup.disabled=unavailable||!selected.size;ui.files.disabled=!!active;ui.overwrite.disabled=!!active;for(const c of ui.dblist.querySelectorAll('input'))c.disabled=!!active;}
function renderList(){ui.dblist.replaceChildren();for(const db of databases){const label=document.createElement('label');label.className='db';const input=document.createElement('input');input.type='checkbox';input.checked=selected.has(db.name);input.addEventListener('change',()=>{if(input.checked)selected.add(db.name);else selected.delete(db.name);refresh();});const name=document.createElement('span');name.textContent=db.name;const meta=document.createElement('small');meta.textContent=[db.type,db.creator].filter(Boolean).join(' / ');label.append(input,name,meta);ui.dblist.append(label);}refresh();}
ui.files.addEventListener('change',async()=>{lastAttempt=null;loadingFiles=true;queue=[];ui.filelist.replaceChildren();refresh();try{const names=new Set();for(const f of ui.files.files){const li=document.createElement('li');try{const bytes=new Uint8Array(await f.arrayBuffer());const info=PalmFormat.inspect(bytes,f.name);const db=(info.prc?engine.pdb.RawPrcDatabase:engine.pdb.RawPdbDatabase).from(engine.Buffer.from(bytes));if(names.has(db.header.name))throw Error('Duplicate internal database name');names.add(db.header.name);queue.push({filename:f.name,db});li.textContent=`${f.name} · ${Math.ceil(f.size/1024)} KB`;}catch(e){li.textContent=`${f.name}: ${e.message}`;log(li.textContent);}ui.filelist.append(li);}}finally{loadingFiles=false;refresh();}});
// Each operation owns exactly one USBDevice and one HotSync session.
const sameDevice=(device,key)=>device.vendorId===key.vendorId&&device.productId===key.productId&&(!key.serialNumber||device.serialNumber===key.serialNumber);
const keyOf=device=>({vendorId:device.vendorId,productId:device.productId,serialNumber:device.serialNumber||''});
const sleep=ms=>new Promise(r=>setTimeout(r,ms));
if(navigator.usb)navigator.usb.addEventListener('disconnect',event=>{
  if(detachmentRequired&&sameDevice(event.device,detachmentRequired)){detachmentRequired=null;log('Previous Palm USB session disconnected.');}
});
async function pickPalm(s){
  if(!preferred){
    // Invoke the chooser directly within the original click's user activation.
    status('Choose your Palm','Start HotSync on the Palm, then select it in the browser USB picker.');
    return navigator.usb.requestDevice({filters:engine.api.USB_DEVICE_FILTERS});
  }
  const until=Date.now()+30000;
  while(Date.now()<until&&!s.controller.signal.aborted){
    const devices=await makePalmSession(engine.api,log).bounded(navigator.usb.getDevices(),5000,'USB enumeration',s.controller.signal);
    const matches=devices.filter(d=>sameDevice(d,preferred));
    if(detachmentRequired){
      if(!devices.some(d=>sameDevice(d,detachmentRequired)))detachmentRequired=null;
      else {status('Waiting for previous session','Cancel HotSync on the Palm. Once it disconnects, start a fresh HotSync.');await sleep(150);continue;}
    }
    if(matches.length===1)return matches[0];
    if(matches.length>1)throw Error('Multiple matching Palms; use Reset connection to choose a specific device.');
    status('Waiting for Palm','Start a fresh USB HotSync on the Palm.');
    await sleep(150);
  }
  throw Error(s.controller.signal.aborted?'Connection cancelled':'No fresh Palm HotSync detected within 30 seconds');
}
function start(label,operation){
  if(active||blocked)return;
  const s={label,stage:'waiting',controller:new AbortController()};
  active=s;lastAttempt=null;refresh();progress(0,1);log('Starting '+label);
  const runner=makePalmSession(engine.api,log);
  void(async()=>{
    let device=null,outcome=null;
    try{
      device=await pickPalm(s);
      if(s.controller.signal.aborted)throw Error('Connection cancelled');
      preferred=keyOf(device);
      outcome=await runner.run(device,operation,s.controller.signal,(stage,detail)=>{
        s.stage=stage;status(stage==='transfer'?'Connected':stage==='cleanup'?'Closing connection':label,detail);refresh();
      });
      if(!outcome.cleanupOK){blocked=true;status('USB cleanup incomplete','Close and reopen this browser tab before retrying. Do not change the driver.');}
      else if(outcome.error){
        if(!outcome.started){
          if(device.vendorId===0x054c&&device.productId===0x0169){
            detachmentRequired=keyOf(device);
            try{if(!(await runner.bounded(navigator.usb.getDevices(),5000,'USB disconnect check')).some(d=>sameDevice(d,detachmentRequired)))detachmentRequired=null;}catch{}
          }
          lastAttempt={label,operation};
          status('Ready to retry','Cancel HotSync on the Palm, click Retry, then start a fresh HotSync. Your selected files are retained.');
        }else status('Transfer incomplete or unconfirmed','Inspect the device before retrying. A file may have been partially written; no automatic retry.');
      }else if(outcome.acknowledged)status('Complete',outcome.result);
      else status('Transfer unconfirmed','Check the Palm before trying again.');
    }catch(e){
      log('Connection error: '+(e.message||e));
      lastAttempt={label,operation};
      status('Connection not started','Click Retry after starting a fresh HotSync. '+(e.message||e));
    }finally{active=null;refresh();}
  })();
}
ui.retry.addEventListener('click',()=>{if(!active&&!blocked&&lastAttempt){const {label,operation}=lastAttempt;start(label,operation);}});
ui.install.addEventListener('click',()=>{const items=queue.slice(),overwrite=ui.overwrite.checked;if(overwrite&&!confirm('Replacing a database deletes the existing copy first. Continue only if you have a backup.'))return;start('Install files',async conn=>{let done=0;progress(0,items.length);for(const item of items){log(`Installing ${item.filename} (${item.db.header.name})`);try{await engine.api.writeRawDb(conn,item.db,{overwrite});}catch(e){throw Error(`${done}/${items.length} completed; ${item.filename}: ${e.message||e}. The failed database may be incomplete.`);}done++;progress(done,items.length);log(`Written and closed: ${item.filename}`);}return `${done} file(s) installed. Check the Palm launcher.`;});});
ui.list.addEventListener('click',()=>start('List device',async conn=>{const list=await engine.api.readDbList(conn,{ram:true,rom:false});databases=list.sort((a,b)=>a.name.localeCompare(b.name));selected.clear();renderList();ui.device.textContent=`${conn.userInfo?.userName||'Palm device'} · ${databases.length} internal databases`;log(`Found ${databases.length} RAM databases.`);progress(1,1);return `${databases.length} database(s) listed.`;}));
ui.all.addEventListener('click',()=>{selected=selected.size===databases.length?new Set():new Set(databases.map(d=>d.name));renderList();});
function safeName(s){return s.replace(/[<>:"/\\|?*\x00-\x1f]/g,'_').replace(/[. ]+$/,'')||'database';}
function offerBackup(files,partial){if(downloadUrl)URL.revokeObjectURL(downloadUrl);const blob=new Blob(PalmFormat.zip(files),{type:'application/zip'});downloadUrl=URL.createObjectURL(blob);const a=document.createElement('a');a.href=downloadUrl;a.download=`PalmBackup-${new Date().toISOString().replace(/[:.]/g,'-')}${partial?'-partial':''}.zip`;a.textContent=`Download ${partial?'partial ':''}backup (${files.length} files)`;ui.download.replaceChildren(a);}
ui.backup.addEventListener('click',()=>{const names=[...selected];if(!confirm('The backup may include private records. Save it securely. Continue?'))return;start('Back up databases',async conn=>{const list=await engine.api.readDbList(conn,{ram:true,rom:false});const map=new Map(list.map(d=>[d.name,d]));const files=[],used=new Set(),errors=[];progress(0,names.length);for(let i=0;i<names.length;i++){const name=names[i];try{const dbInfo=map.get(name);if(!dbInfo)throw Error('Database not found on this device');log(`Reading ${name}`);const db=await engine.api.readRawDb(conn,name,{dbInfo,includeDeletedAndArchivedRecords:true});let base=safeName(name),ext=db.header.attributes.resDB?'.prc':'.pdb',file=base+ext,n=2;while(used.has(file.toLowerCase()))file=base+'-'+(n++)+ext;used.add(file.toLowerCase());files.push({name:file,data:new Uint8Array(db.serialize())});}catch(e){errors.push(`${name}: ${e.message||e}`);log(errors.at(-1));break;}progress(i+1,names.length);}if(files.length)offerBackup(files,!!errors.length);if(errors.length)throw Error(`${files.length}/${names.length} backed up. ${errors[0]}`);return `${files.length} database(s) backed up. Click Download backup.`;});});
ui.reset.addEventListener('click',()=>{
  if(active){
    if(active.stage==='cleanup')return;
    if((active.stage==='transfer'||active.stage==='finishing')&&!confirm('A transfer may be incomplete if cancelled. Continue only if necessary.'))return;
    active.controller.abort();status('Cancelling','Closing the selected USB connection. Close the USB picker if it is open.');
  }else if(blocked){location.reload();}
  else{preferred=null;detachmentRequired=null;lastAttempt=null;status('Ready','Select an operation and choose a Palm. Existing file selections are retained.');refresh();}
});
ui.copy.addEventListener('click',async()=>{try{await navigator.clipboard.writeText(ui.log.textContent);ui.copy.textContent='Copied';setTimeout(()=>ui.copy.textContent='Copy log',1500);}catch{log('Clipboard unavailable. Select and copy the log manually.');}});
if(!engine){status('Engine missing','Close this page and run Start.cmd again.');log('The browser engine did not load.');}else if(!navigator.usb){status('WebUSB unavailable','Open http://127.0.0.1:8765/ in desktop Microsoft Edge or Google Chrome.');log('WebUSB is not available.');}else{log('Ready. PalmSync Studio 0.2.1. Browser WebUSB available. No native libusb or WSL needed.');const d=engine.api.debug;d.enable('palm-sync:usb');d.log=(...args)=>{const text=args.map(x=>typeof x==='string'?x:String(x)).join(' ').replace(/%[cs]/g,'');if(/Could not|Error syncing|Starting handshake|Handshake complete|Waiting for device|Found device|Claimed interface|Closing device|configuration:|Disconnected/i.test(text))log(text);};}
refresh();
