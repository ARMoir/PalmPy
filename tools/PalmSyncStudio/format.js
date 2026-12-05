/* Binary validation and store-only ZIP generation. */
(function(root){
  function inspect(bytes,filename){
    if(bytes.length<78)throw Error('File is too short to be a Palm database');
    const v=new DataView(bytes.buffer,bytes.byteOffset,bytes.byteLength);
    const name=new TextDecoder('windows-1252').decode(bytes.subarray(0,32)).split('\0')[0];
    if(!name)throw Error('Database has no name');
    const attrs=v.getUint16(32),prc=!!(attrs&1),n=v.getUint16(76),width=prc?10:8;
    if(!/\.(prc|pdb)$/i.test(filename))throw Error('Choose a PRC or PDB file');
    if(v.getUint32(72)!==0)throw Error('Chained record lists are not supported');
    const end=78+n*width;if(end>bytes.length)throw Error('Truncated record table');
    const offsets=[];
    for(const at of [52,56]){const o=v.getUint32(at);if(o){if(o<end||o>bytes.length)throw Error('Invalid metadata offset');offsets.push(o);}}
    for(let i=0;i<n;i++){const at=78+i*width;const o=v.getUint32(at+(prc?6:0));if(o<end||o>bytes.length)throw Error('Invalid record offset');offsets.push(o);if(prc&&String.fromCharCode(...bytes.subarray(at,at+4))==='boot')throw Error('System boot resources are not supported');}
    const creator=String.fromCharCode(...bytes.subarray(64,68));if(creator==='ptch'||(attrs&0x20))throw Error('System patches and reset-after-install databases are not supported');
    offsets.sort((a,b)=>a-b);for(let i=0;i<offsets.length;i++){if((offsets[i+1]??bytes.length)-offsets[i]>65500)throw Error('A record is too large for classic HotSync');}
    return {name,prc,n};
  }
  const crcTable=Uint32Array.from({length:256},(_,n)=>{for(let i=0;i<8;i++)n=(n&1)?0xedb88320^(n>>>1):n>>>1;return n>>>0;});
  function crc32(data){let c=0xffffffff;for(const b of data)c=crcTable[(c^b)&255]^(c>>>8);return (c^0xffffffff)>>>0;}
  function zip(files){const chunks=[],central=[];let pos=0,cs=0;const enc=new TextEncoder();
    if(files.length>65535)throw Error('Too many files');
    for(const f of files){const name=enc.encode(f.name),data=f.data,crc=crc32(data);if(name.length>65535||data.length>0xffffffff||pos+data.length>0xffffffff)throw Error('Backup exceeds ZIP size limit');
      const h=new Uint8Array(30+name.length),v=new DataView(h.buffer);v.setUint32(0,0x04034b50,true);v.setUint16(4,20,true);v.setUint16(6,0x800,true);v.setUint16(12,0x21,true);v.setUint32(14,crc,true);v.setUint32(18,data.length,true);v.setUint32(22,data.length,true);v.setUint16(26,name.length,true);h.set(name,30);
      const c=new Uint8Array(46+name.length),w=new DataView(c.buffer);w.setUint32(0,0x02014b50,true);w.setUint16(4,20,true);w.setUint16(6,20,true);w.setUint16(8,0x800,true);w.setUint16(14,0x21,true);w.setUint32(16,crc,true);w.setUint32(20,data.length,true);w.setUint32(24,data.length,true);w.setUint16(28,name.length,true);w.setUint32(42,pos,true);c.set(name,46);chunks.push(h,data);central.push(c);pos+=h.length+data.length;cs+=c.length;}
    const e=new Uint8Array(22),v=new DataView(e.buffer);v.setUint32(0,0x06054b50,true);v.setUint16(8,files.length,true);v.setUint16(10,files.length,true);v.setUint32(12,cs,true);v.setUint32(16,pos,true);return [...chunks,...central,e];
  }
  const api={inspect,crc32,zip};if(typeof module!=='undefined'&&module.exports)module.exports=api;else root.PalmFormat=api;
})(typeof globalThis!=='undefined'?globalThis:this);
