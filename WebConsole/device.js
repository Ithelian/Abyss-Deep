// Small state snapshots only. Artwork runs locally in the browser.
const codes=[7,12,19,22,23,24];
let live=null,online=false,focusSpecies=-1,restarting=false,timer,started=false,reading=false,pending=0;
let chain=Promise.resolve(),revision=0;
const sliding=new Map();
const powerText=()=>live.batp&&live.bat>=0?live.bat+'%':'USB';
const uptime=()=>[Math.floor(live.up/3600),Math.floor(live.up/60)%60,live.up%60].map(fmt).join(':');
function system(){
 const d=live;
 $('#system').innerHTML=pageTitle('系统状态','设备实况')+'<div class="cards"><div class="stack"><div class="panel"><div class="line"><h3>电源</h3><span class="sub">'+(d.chg?'充电中':d.batp?'已接电池':'USB 供电')+'</span></div><canvas id="orb" class="statusIcon"></canvas>'+
 info([['电池电压',d.batp?d.batv.toFixed(2)+' V':'—'],['当前亮度',d.br+'%']])+'</div>'+
 panel('鱼缸状态',info([['缸内生物',d.fish+' / '+d.maxfish],['平均饱食度',d.sat+'%'],['最低饱食度',d.satlow+'%'],['屏幕页面',d.gallery?'图鉴':pages[d.page]]]))+'</div><div class="stack">'+
 panel('环境',info([['时间',d.timeok?escapeText(d.time):'待校时'],['天气',escapeText(d.city)+' · '+(d.wxok?escapeText(d.wx):'暂无数据')],['当前环境',d.garden?'深海花园':'无尽深海']]))+
 panel('固件与硬件',info([['固件版本',escapeText(d.fw)],['重启原因码',d.rr],['运行时间',uptime()],['芯片',escapeText(d.chip)+' · '+d.cpu+' MHz'],['可用堆内存',d.heap+' KB'],['可用 PSRAM',d.psram_free+' KB'],['Flash',d.flash+' MB'],['MAC 地址',escapeText(d.mac)]]))+'</div></div>';
}
function detailPage(g,t){
 const n=state.page;
 const color=['','','#84d8ff','#c7a6ff','#67ffdb'][n];
 glow(g,120,120,92,color,.12);
 range(90,i=>point(g,[120+86*cos(TAU*i/90),120+86*sin(TAU*i/90)],i%5?1:2,color,.36+.24*sin(i*.21+t)));
 g.textAlign='center';g.fillStyle=color;g.font='15px sans-serif';
 g.fillText(n===2?live.city:pages[n],120,79);
 g.fillStyle='#f1fbff';g.font=(n===2?24:38)+'px sans-serif';
 g.fillText(n===2?(live.wxok?live.wx:'暂无数据'):n===3?live.time:powerText(),120,132,168);
 g.font='14px sans-serif';g.fillStyle=color;
 g.fillText(n===2?'天气':n===3?(live.timeok?'设备时间':'等待校时'):live.batp?live.batv.toFixed(2)+' V':'外接供电',120,172);
}
function badge(ok){
 online=ok;
 $('.preview').innerHTML='<i class="dot" style="background:'+(ok?'#68ffdb':'#ffab80')+'"></i>'+(ok?(live.mode?'已连接':'热点直连'):'重连中');
 $('#wifi').style.opacity=ok?1:.3;
}
function sync(d){
 if(!d.flist?.length||d.flist.some(([sp])=>!codes.includes(sp)))throw Error('等待鱼缸状态');
 const fish=d.flist.map(([sp,sat])=>({id:codes.indexOf(sp),sat}));
 const changed=!live||d.garden!==live.garden||JSON.stringify(d.flist)!==JSON.stringify(live.flist);
 if(live&&modal.open&&JSON.stringify(fish.map(f=>f.id))!==JSON.stringify(state.fish.map(f=>f.id)))modal.close();
 if(live&&live.eventSerial!==d.eventSerial&&d.eventKind)toast(eventNames[d.eventKind]);
 lastKind=d.eventKind||0;
 eventDue=performance.now()+d.remaining*1000;
 whaleDuration=d.whaleDuration||17.5;
 whaleAt=d.whaleAge>=0?time-d.whaleAge:-100;
 shoalAt=d.shoalAge>=0?time-d.shoalAge:-100;
 bloomAt=d.bloomAge>=0?time-d.bloomAge:-100;
 Object.assign(state,{autoEvents:!!d.autoEvents,eventSeconds:d.eventSeconds,lockTouch:!!d.lockTouch});
 live=d;
 Object.assign(state,{fish,garden:!!d.garden,sound:!!d.snd,tr:d.tr,page:d.page,net:d.ssid,city:d.city});
 for(let [key,val] of [['brightness',d.br],['volume',d.vo]]){
   if(sliding.has(key))continue;
   state[key]=val;
   if(current===1&&+$('#'+key).value!==val)setSlider($('#'+key),val);
 }
 badge(true);
 $('#power').innerHTML=powerText()+svg('bat');
 if(!started){
   started=true;$('main').hidden=false;$('.msg').hidden=true;navigate(0);requestAnimationFrame(draw);
 }else if(current===0&&changed)updateHome();
 else if(current===1)marks();
 else if(current===3)system();
}
function marks(){
 eventControls();
 all('.modes button').forEach((b,i)=>b.classList.toggle('chosen',i===state.page));
 all('.seg button').forEach((b,i)=>b.classList.toggle('chosen',i===state.tr));
 $('[data-act=prism]').setAttribute('aria-checked',!!state.tr);
 $('[data-act=sound]').setAttribute('aria-checked',state.sound);
 $('#pageNow').textContent=live.gallery?'图鉴':pages[state.page];
}
async function request(url,body){
 const abort=new AbortController(),limit=setTimeout(()=>abort.abort(),8500);
 try{
   let res=await fetch(url,{signal:abort.signal,cache:'no-store',...(body?{method:'POST',body:new URLSearchParams(body)}:{})});
   if(!res.ok)throw Error('HTTP '+res.status);
   return url==='/save'?await res.text():await res.json();
 }finally{clearTimeout(limit)}
}
function schedule(delay=2400){
 clearTimeout(timer);
 if(!document.hidden&&!restarting)timer=setTimeout(poll,delay);
}
async function poll(){
 if(reading||pending||document.hidden||restarting)return;
 reading=true;const stamp=revision;
 try{let d=await request('/api');if(stamp===revision)sync(d)}
 catch(e){badge(false);if(!started)toast('正在等待鱼缸连接…')}
 finally{reading=false;schedule(revision===stamp?2400:140)}
}
function send(cmd,v=0,n=1,success){
 if(!online||restarting){toast('请等待重新连接');return}
 clearTimeout(timer);revision++;pending++;
 chain=chain.then(async()=>{
  try{
    const d=await request('/api',{cmd,v,n});
    if(!d.ok)throw Error();
    success?.();
  }catch(e){toast('未确认操作结果，请查看设备状态');}
  finally{if(!--pending)schedule(150)}
 });
}
function slide(el,val){
 setSlider(el,val);
 const key=el.id;
 clearTimeout(sliding.get(key));
 sliding.set(key,setTimeout(()=>{
   sliding.delete(key);send(key==='brightness'?'bright':'vol',state[key]);
 },230));
}
document.addEventListener('input',e=>{if(e.target.type==='range')slide(e.target,e.target.value)});
function rebootNote(forget){
 restarting=true;clearTimeout(timer);
 openSheet('鱼缸正在重启',forget?'<p>连接 CyberTank-XXXX 热点，使用默认密码 12345678，再打开 http://192.168.4.1/。</p>':'<p>请将手机连接到同一个 Wi-Fi，随后访问 http://cybertank.local/ 或鱼缸显示的 IP 地址。</p>');
 setTimeout(()=>{restarting=false;schedule(0)},12000);
}
async function action(k,i,b){
 if(!online||restarting){toast('请等待重新连接');return}
 switch(k){
 case 'env':modal.close();if(state.garden!==!!i)send('rescape');break;
 case 'feed':send(k,0,1,()=>{feedAt=time;toast('已发送投喂')});break;
 case 'clear':send(k,0,1,()=>{cleanAt=time;toast('已发送换水')});break;
 case 'stir':send(k,0,1,()=>{stirAt=time;toast('水流已搅动')});break;
 case 'randomNow':case 'visit':case 'whale':
   modal.close();if(current!==0)navigate(0);send('event');break;
 case 'auto':
   state.autoEvents=!state.autoEvents;eventControls();
   send('events',+state.autoEvents,state.eventSeconds);break;
 case 'apply':{
   const seconds=eventInput();if(!seconds)break;
   eventDirty=false;state.eventSeconds=seconds;
   send('events',+state.autoEvents,seconds,()=>toast('已提交 '+seconds+' 秒间隔'));break;
 }
 case 'lock':state.lockTouch=!state.lockTouch;eventControls();send('touchlock',+state.lockTouch);break;
 case 'book':openSheet('浮游图鉴',grid(false)+button('gallery',live.gallery?'退出设备图鉴':'在设备上查看图鉴','accent wide mt'));break;
 case 'gallery':modal.close();send(k);break;
 case 'drop':openSheet('确认放生','<p>放生'+(i?'所有':'一只')+species[focusSpecies]+'？</p><div class="line mt">'+button('fish:'+detailIndex,'取消','soft wide')+button('release:'+i,'确认放生','danger wide')+'</div>');break;
 case 'release':modal.close();if(state.fish[detailIndex]?.id===focusSpecies)send('fishrelease',codes[focusSpecies],i?state.fish.filter(f=>f.id===focusSpecies).length:1);break;
 case 'place':modal.close();send('fishadd',codes[selected]??-1,qty);break;
 case 'vol':slide($('#volume'),state.volume+i);break;
 case 'sound':state.sound=!state.sound;marks();send('snd',+state.sound);break;
 case 'prism':case 'tr':state.tr=k==='tr'?i:state.tr?0:2;marks();send('tr',state.tr);break;
 case 'turn':case 'pg':state.page=k==='pg'?i:(state.page+i+5)%5;marks();send('page',state.page);break;
 case 'scan':{
   const box=$('.networks');box.textContent='扫描中…';b.disabled=true;
   try{
     let list=await request('/scan');
     if(!list.length){await new Promise(resolve=>setTimeout(resolve,2500));list=await request('/scan')}
     box.innerHTML=list.map((d,j)=>button('ssid:'+j,'<span class="row">'+svg('wifi')+escapeText(d.ssid)+'</span><small>'+d.rssi+' dBm</small>','')).join('')||'未发现网络，请手动输入';
   }catch{box.textContent='扫描失败，请重试'}finally{b.disabled=false}
   break;
 }
 case 'ssid':$('#ssid').value=b.querySelector('span').textContent;break;
 case 'connect':{
   const ssid=$('#ssid').value,pass=$('#pass').value,city=$('#city').value;
   if(!ssid||new TextEncoder().encode(ssid).length>32){toast('请输入有效的 Wi-Fi 名称');break}
   b.disabled=true;
   try{await request('/save',{ssid,pass,city});rebootNote(false)}catch{toast('未确认保存，请检查网络')}finally{b.disabled=false}
   break;
 }
 case 'resetNet':openSheet('清除网络设置','<p>将删除设备保存的 Wi-Fi 并重启，确认继续？</p><div class="line mt">'+button('close','取消','soft wide')+button('forget','确认清除','danger wide')+'</div>');break;
 case 'forget':send('resetwifi',0,1,()=>rebootNote(true));break;
 }
}
function startConsole(){
 setInterval(eventClock,500);
 document.addEventListener('visibilitychange',()=>schedule(0));
 poll();
}
