import {spawn} from 'node:child_process';
import {writeFileSync,mkdtempSync,mkdirSync} from 'node:fs';
import {pathToFileURL} from 'node:url';
import {resolve} from 'node:path';
import {once} from 'node:events';
const sleep=t=>new Promise(r=>setTimeout(r,t));
mkdirSync('build/browser',{recursive:true});
const child=spawn('/Applications/Google Chrome.app/Contents/MacOS/Google Chrome',['--headless=new','--disable-background-networking','--no-default-browser-check','--no-first-run','--disable-sync','--disable-extensions','--remote-debugging-port=0','--user-data-dir='+mkdtempSync(resolve('build/browser/test-')),'about:blank']);
let timer=setTimeout(()=>{child.kill();process.exit(2)},45000);
try{
const port=await new Promise((res,rej)=>{child.once('exit',rej);child.stderr.on('data',buf=>{let m=String(buf).match(/ws:\/\/127.0.0.1:(\d+)/);if(m)res(m[1])})});
const list=await(await fetch('http://127.0.0.1:'+port+'/json')).json();
let ws=new WebSocket(list.find(x=>x.type==='page').webSocketDebuggerUrl);await once(ws,'open');let n=0,waiters=new Map(),errors=[];
ws.onmessage=e=>{let data=JSON.parse(e.data);if(data.id)waiters.get(data.id)?.(data.result??data.error);if(data.method==='Runtime.exceptionThrown'&&errors.length<3){let err=data.params.exceptionDetails;errors.push([err.lineNumber,err.exception?.description]);console.log(errors.at(-1))}};
const send=(method,params={})=>new Promise(r=>{waiters.set(++n,r);ws.send(JSON.stringify({id:n,method,params}))});
const ev=async expression=>{let data=await send('Runtime.evaluate',{expression,returnByValue:true});if(data.exceptionDetails)throw Error(data.exceptionDetails.exception?.description);return data.result.value};
const resize=(width,height,scale=1)=>send('Emulation.setDeviceMetricsOverride',{width,height,deviceScaleFactor:scale,mobile:width<780});
const shot=async name=>{await sleep(380);let r=await send('Page.captureScreenshot',{format:'png'});writeFileSync('build/browser/'+name+'.png',Buffer.from(r.data,'base64'))};
await send('Runtime.enable');await send('Page.enable');await resize(1360,880);await send('Page.navigate',{url:pathToFileURL(resolve('docs/index.html')).href});await sleep(450);await shot('pc');await ev('document.querySelector(".phonebtn").click()');await shot('mode');await ev('document.querySelector(".phonebtn").click()');
await resize(390,844,2);await shot('phone');
const click=async action=>ev('document.querySelector(\'[data-act="'+action+'"]\').click()');
if(process.argv.includes('all')){
for(let w of [320,360,375,390,430,768,800,1024,1440]){await resize(w,860);await sleep(70);console.log(w,await ev('[document.documentElement.scrollWidth,document.body.scrollHeight]'))}
await resize(390,844,2);
await click('book');await shot('book');await click('close');for(let a of ['feed','stir','clear','scene','env:1','book','bio:6','visit','add','select:2','qty:1','qty:1'])await click(a);
await shot('adding');await click('place');console.log(await ev('[state.fish.length,state.garden,avg(),document.querySelector(".add").disabled]'));await shot('garden');
for(let a of ['fish:2','drop:1','release:1','expand','expand','tab:1','vol:5','prism','pg:3','turn:-1'])await click(a);
await shot('ctl');for(let a of ['tab:2','scan','ssid:1','connect'])await click(a);await shot('net');
for(let a of ['resetNet','forget','tab:3'])await click(a);await shot('sys');
console.log(await ev('[state.fish.length,state.net,state.tr,state.volume,state.page]'))
}
console.log('errors',errors.length);if(errors.length)process.exitCode=1;ws.close()
}finally{clearTimeout(timer);child.kill()}
