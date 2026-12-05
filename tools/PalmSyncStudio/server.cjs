// Local-only web server and browser bundle builder. No native USB calls.
const fs = require('node:fs');
const path = require('node:path');
const os = require('node:os');
const http = require('node:http');
const { spawn } = require('node:child_process');
const { createRequire } = require('node:module');
const { pipeline } = require('node:stream/promises');
const here = __dirname;
const repo = process.env.PALM_SYNC_SOURCE || path.join(os.homedir(), 'PalmSync', 'palm-sync-master');
const bundle = path.join(here, 'engine.js');
async function build() {
  if (fs.existsSync(bundle) && fs.statSync(bundle).size > 1000) return;
  if (!fs.existsSync(path.join(repo, 'src', 'index-browser.ts'))) throw Error('Cannot find the existing palm-sync source at ' + repo + '. Set PALM_SYNC_SOURCE to its folder if it is elsewhere.');
  const req = createRequire(path.join(repo, 'package.json'));
  const browserify = req('browserify');
  const tsify = req('tsify');
  // The temporary entry is placed beside the upstream entry so its normal browser
  // mappings and dependency resolution are used. No existing source is modified.
  const entry = path.join(repo, 'src', `palmsync-studio-${process.pid}.js`);
  const tmp = bundle + '.tmp';
  fs.writeFileSync(entry, `module.exports = {api: require('./index-browser.ts'), Buffer: require('buffer').Buffer, pdb: require('palm-pdb')};\n`, {flag:'wx'});
  try {
    console.log('Preparing the browser USB engine from your existing palm-sync installation...');
    const b = browserify(entry, {basedir:repo, standalone:'PalmSyncEngine', browserField:'browserify', fullPaths:true, plugin:[[tsify,{forceConsistentCasingInFileNames:false}]]});
    await pipeline(b.bundle(), fs.createWriteStream(tmp));
    fs.renameSync(tmp,bundle);
  } finally { fs.rmSync(entry,{force:true}); fs.rmSync(tmp,{force:true}); }
}
async function main(){
  await build();
  const routes = {'/':['index.html','text/html; charset=utf-8'],'/app.js':['app.js','application/javascript'],'/session.js':['session.js','application/javascript'],'/format.js':['format.js','application/javascript'],'/engine.js':['engine.js','application/javascript']};
  const server = http.createServer((req,res)=>{
    if(req.method!=='GET' || !routes[req.url]) {res.writeHead(404);res.end('Not found');return;}
    const [file,type]=routes[req.url];
    res.writeHead(200,{'Content-Type':type,'Cache-Control':'no-store','X-Content-Type-Options':'nosniff','Content-Security-Policy':"default-src 'self'; style-src 'self' 'unsafe-inline'; script-src 'self'; connect-src 'self'; img-src 'self' data:; object-src 'none'; base-uri 'none'; frame-ancestors 'none'"});
    fs.createReadStream(path.join(here,file)).on('error',()=>res.destroy()).pipe(res);
  });
  server.on('error',e=>{console.error(e.message);process.exitCode=1;});
  server.listen(8765,'127.0.0.1',()=>{
    const url='http://127.0.0.1:8765/';
    console.log('PalmSync Studio: '+url+'\nKeep this window open. Close it when finished.');
    if(process.platform==='win32') {
      const pf=process.env['ProgramFiles(x86)']||'C:\\Program Files (x86)';
      const edge=path.join(pf,'Microsoft','Edge','Application','msedge.exe');
      if(fs.existsSync(edge)) {const p=spawn(edge,[url],{detached:true,stdio:'ignore'});p.on('error',()=>{});p.unref();}
      else {const p=spawn('cmd.exe',['/c','start','',url],{detached:true,stdio:'ignore'});p.on('error',()=>{});p.unref();}
    }
  });
}
main().catch(e=>{console.error('\n'+(e.stack||e));process.exitCode=1;});
