const $=s=>document.querySelector(s),all=s=>[...document.querySelectorAll(s)];
const icons={
 phone:'<rect x="5.5" y="2" width="13" height="20" rx="2.5"/><path d="M10 18.6h4"/>',
 fish:'<path d="M2 12C6 6 12 4 18 10L22 6V18L18 14C12 20 6 18 2 12Z"/><circle cx="8" cy="11" r=".8" fill="currentColor"/>',
 ctl:'<path d="M3 6H11M17 6H21M3 17H6M12 17H21"/><circle cx="14" cy="6" r="3"/><circle cx="9" cy="17" r="3"/>',
 wifi:'<path d="M2 8a16 16 0 0 1 20 0M5.5 12a10.4 10.4 0 0 1 13 0M9 16a5 5 0 0 1 6 0"/><circle cx="12" cy="19.5" r="1" fill="currentColor"/>',
 sys:'<rect x="5" y="5" width="14" height="14" rx="3"/><path d="M9 2v3M15 2v3M9 19v3M15 19v3M2 9h3M2 15h3M19 9h3M19 15h3"/><rect x="9" y="9" width="6" height="6" rx="1"/>',
 bat:'<rect x="1" y="6.5" width="19" height="11" rx="2.5"/><path d="M23 10.6v2.8"/><rect x="3" y="8.5" width="12" height="7" fill="currentColor" stroke="none" rx="1"/>',
 waves:'<path d="M2 7q2.5-3 5 0t5 0 5 0 5 0M2 12q2.5-3 5 0t5 0 5 0 5 0M2 17q2.5-3 5 0t5 0 5 0 5 0"/>',
 down:'<path d="m5 9 7 7 7-7"/>',next:'<path d="m9 5 7 7-7 7"/>',prev:'<path d="m15 5-7 7 7 7"/>',add:'<path d="M12 4v16M4 12h16"/>',minus:'<path d="M4 12h16"/>',expand:'<path d="M4 10V4h6M14 4h6v6M20 14v6h-6M10 20H4v-6"/>',close:'<path d="M5 5l14 14M19 5 5 19"/>',more:'<path d="M5 12h.1m7 0h.1m7 0h.1" stroke-width="3.2"/>',check:'<path d="m4 12 5 5 11-11"/>',sun:'<circle cx="12" cy="12" r="4"/><path d="M12 1v3m0 16v3M1 12h3m16 0h3M4 4l2 2m12 12 2 2M4 20l2-2M18 6l2-2"/>',sound:'<path d="M3 9h4l5-5v16l-5-5H3zM16 8q3 4 0 8M19 5q6 7 0 14"/>',prism:'<path d="M12 3 2 20H22ZM12 3v12L2 20M12 15l10 5"/>',clock:'<circle cx="12" cy="12" r="9"/><path d="M12 6v6l4 2"/>',status:'<path d="M3 20h18M6 16V9m6 7V4m6 12v-4"/>',screen:'<rect x="2" y="4" width="20" height="14" rx="3"/><path d="M8 21h8"/>',drop:'<path d="M12 2C9 7 5 11 5 14a7 7 0 0 0 14 0c0-3-4-7-7-12Z"/>',
 feed:'<g transform="rotate(32 25 22)"><rect x="16" y="5" width="19" height="7" rx="2"/><path d="M18 12v4l-3 4v10q0 3 3 3h15q3 0 3-3V20l-3-4v-4Z" fill="currentColor" fill-opacity=".1"/><path d="M15 23q5-4 10 0t11 0M21 27h.1m6 2h.1m4-3h.1" stroke-width="2.2"/></g><path d="M9 30h.1M12 36h.1M18 40h.1M7 41h.1" stroke-width="3.5"/>',
 stir:'<path d="M21 7c-8-1-16 4-16 9s9 9 20 9 18-4 18-10S33 5 21 9M11 16c1-5 23-8 25-1 2 6-21 7-19 1q1-2 9-2M8 23q9 11 31 3M14 32q9 5 18 0M20 39q3 1 6-1"/>',
 clear:'<path d="M24 5C20 13 11 20 11 29a13 13 0 0 0 26 0c0-9-9-16-13-24Z" fill="currentColor" fill-opacity=".08"/><path d="M12 28q6-4 12 0t12 0M16 32q1 4 5 5M37 7v9m-4.5-4.5h9M9 14v5m-2.5-2.5h5"/>',
 whale:'<path d="M4 24q6-9 21-4c6 1 10 1 11-3-5-1-6-5-6-8q6-1 9 5 2-5 7-5c0 5-2 8-6 9q-3 17-21 17-17 0-15-11Z" fill="currentColor" fill-opacity=".09"/><path d="M5 28q7 3 12 0M26 29q0 8-9 10l2-5M12 24h.3M16 14q0-4-4-4m7 3q0-6 4-7"/>',
 book:'<path d="M23.8 15Q17 9 4 11v26q13-2 20 4 7-6 20-4V11q-12-2-20 4v26M10 19l8 1.5M10 25l8 1.5M30 29l8-1.5M34 16v8m-4-4h8"/>',dice:'<rect x="3" y="3" width="18" height="18" rx="4"/><path d="M8 8h.1M16 8h.1M12 12h.1M8 16h.1M16 16h.1" stroke-width="2.8"/>'
};
const svg=(k,l=24)=>'<svg aria-hidden="true" viewBox="0 0 '+l+' '+l+'">'+icons[k]+'</svg>';
const species=['幽蓝蝠鲼','紫月水母','极光栉水母','烟花水母','巨型幽灵水母','深海扁平章鱼','星尘鲸'];
const colors=['#63e7ff','#bb91ff','#60ffe2','#ff948b','#ff73b1','#ffb087','#71beff'];
const about=['宽大的胸鳍像两片缓慢起伏的翼。转弯时，靠近你的那侧会抬高，长尾顺着水流弯曲。','每次伞盖收紧，触须都会稍晚一步跟上。紫色的光沿伞缘流动，舒展开时又逐渐变淡。','细密的彩色光点沿栉板依次掠过，转身时能透过身体看见远侧的光带。','细长的触手从中心向外散开。伞缘的暖色光点跟随收缩，像一朵在深水中绽开的烟花。','宽阔的伞盖下拖着长长的口腕，悬停时像几条被暗流托起的丝带。','耳朵一样的小鳍交替摆动，柔软的腕膜收放，让它在水中轻轻起伏。','这位过境访客只向前游动。巨大的身影掠过后，尾流会卷起一片海洋雪。它不占用鱼缸名额。'];
const pages=['鱼缸','状态','天气','时间','电量'],tabs=['home','control','network','system'];
const state={autoEvents:true,eventSeconds:120,lockTouch:false,fish:[{id:0,sat:78},{id:1,sat:66}],garden:false,brightness:85,volume:15,sound:true,tr:0,page:0,net:'Abyss_2.4G',city:'北京'};
let current=0,selected=0,qty=1,detailIndex=0,foodTimer,noticeTimer,modal=$('#modal'),time=0;
const fmt=n=>String(n).padStart(2,'0'),avg=()=>Math.round(state.fish.reduce((a,f)=>a+f.sat,0)/state.fish.length);
function toast(s){let m=$('.msg');m.textContent=s;m.hidden=false;clearTimeout(noticeTimer);noticeTimer=setTimeout(()=>m.hidden=true,2200)}
const portrait=(id,cls='portrait')=>'<canvas class="'+cls+'" aria-hidden="true" data-art="'+id+'"></canvas>';
const button=(action,text,cls='ghost')=>'<button type="button" class="'+cls+'" data-act="'+action+'">'+text+'</button>';
const meter=(s,c)=>'<div class="meter" style="--pct:'+s+'%;--t:'+c+'"><i></i></div>';
const escapeText=v=>String(v).replaceAll('&','&amp;').replaceAll('<','&lt;').replaceAll('>','&gt;').replaceAll('"','&quot;');
function updateHome(){
 let n=state.fish.length;
 $('.heading').innerHTML=(state.garden?'深海花园':'无尽深海')+svg('down');
 $('#count').innerHTML=n+'<em> / 5</em>';$('#avg').innerHTML=avg()+'<i>%</i>';$('#capacity').textContent=n+' / 5';
 $('.add').innerHTML=svg('add')+(n===5?'鱼缸已满':'添加生物');$('.add').disabled=n===5;
 $('#least').textContent='最低饱食度 '+min(...state.fish.map(f=>f.sat))+'%';
 $('#remaining').textContent=n===5?'已满缸':'还可添加 '+(5-n)+' 只';
 $('#residents').innerHTML=state.fish.map(({id,sat},i)=>'<button data-act="fish:'+i+'" class="resident" style="--t:'+colors[id]+'">'+portrait(id)+'<div class="flex"><div class="line"><h3>'+species[id]+'</h3>'+svg('more')+'</div><div class="line sub"><span>饱食度</span><b class="value">'+sat+'%</b></div>'+meter(sat,colors[id])+'</div></button>').join('')
}
$('nav').innerHTML=['鱼缸','控制','网络','系统'].map((n,i)=>button('tab:'+i,svg(['fish','ctl','wifi','sys'][i])+n,'tab')).join('');
function mobileMode(active){
 document.body.classList.toggle('phone',active);
 $('#phoneStyle').media=active?'(min-width:781px)':'not all';
 $('.phonebtn').innerHTML=svg(active?'screen':'phone')+'<span>'+(active?'桌面视图':'手机视图')+'</span>';
 $('.phonebtn').setAttribute('aria-label',active?'桌面视图':'手机视图');
 window.scrollTo(0,0);
}
mobileMode(location.hash==='#phone');
$('#wifi').innerHTML=svg('wifi');$('#power').innerHTML='86%'+svg('bat');$('#env').innerHTML=svg('waves')+'当前环境';$('.expand').innerHTML=svg('expand');
$('.tools').innerHTML=['投喂','搅水','换水','随机事件','浮游图鉴'].map((label,i)=>{let k=['feed','stir','clear','whale','book'][i];return '<button data-act="'+k+'" style="--t:'+['#ffbd80','#67dcff','#67efd3','#86bfff','#bd9aff'][i]+'">'+svg(k,48)+'<span>'+label+'</span></button>'}).join('');
function openSheet(title,html,back=''){
 modal.innerHTML='<div class="modalHead line"><div class="row">'+(back?button(back,svg('prev'),'textbtn'):'')+'<h2>'+title+'</h2></div><button class="circle" data-act="close" aria-label="关闭">'+svg('close')+'</button></div><div class="modalBody">'+html+'</div>';
 if(!modal.open)modal.showModal();modal.scrollTop=0;$('.msg').hidden=true;
}
modal.addEventListener('click',e=>{if(e.target===modal){let r=modal.getBoundingClientRect();if(e.clientX<r.left||e.clientX>r.right||e.clientY<r.top||e.clientY>r.bottom)modal.close()}});
function grid(add){return '<div class="speciesgrid">'+species.slice(0,add?6:7).map((s,i)=>button((add?'select:':'bio:')+i,portrait(i,'')+s,'species'+(add&&selected===i?' chosen':''))).join('')+'</div>'}
function addSheet(){
 openSheet('添加生物',grid(true)+button('select:6',svg('dice')+' 随机选择','choice mt'+(selected===6?' chosen':''))+'<div class="line mt"><div>投放数量<br><small>剩余空间 '+(5-state.fish.length)+' 只</small></div><div class="step row"><button aria-label="减少" data-act="qty:-1">'+svg('minus')+'</button><b id="qty"></b><button aria-label="增加" data-act="qty:1">'+svg('add')+'</button></div></div>'+button('place','','accent wide mt'));updateQty()
}
function updateQty(){
 const free=5-state.fish.length;qty=clamp(qty,1,free);$('#qty').textContent=qty;
 $('[data-act="qty:-1"]').disabled=qty<=1;$('[data-act="qty:1"]').disabled=qty>=free;
 $('[data-act="place"]').textContent=selected===6?'随机投放 '+qty+' 只':'投放 '+qty+' 只'+species[selected]
}
function inspect(i){let f=state.fish[i];detailIndex=i;let n=state.fish.filter(x=>x.id===f.id).length;
 openSheet(species[f.id],portrait(f.id,'largeArt')+'<div class="line">饱食度 <b style="color:'+colors[f.id]+'">'+f.sat+'%</b></div>'+meter(f.sat,colors[f.id])+'<p>'+about[f.id]+'</p>'+(state.fish.length===1?'<p class="mt">鱼缸内至少保留一只生物。</p>':'<div class="line mt">'+button('drop:0','放生这只','danger wide')+(n>1&&n<state.fish.length?button('drop:1','放生同类 × '+n,'danger wide'):'')+'</div>'))}
function pageTitle(t,sub){return '<div class="pagehead line"><h2>'+t+'</h2><span class="sub">'+sub+'</span></div>'}
const panel=(title,content)=>'<div class="panel"><h3>'+title+'</h3>'+content+'</div>';
const info=rows=>'<div class="info">'+rows.map(([l,v])=>'<div><span>'+l+'</span><b>'+v+'</b></div>').join('')+'</div>';
function toggle(label,k,val){return '<button class="switch" aria-label="'+label+'" data-act="'+k+'" role="switch" aria-checked="'+val+'"><i></i></button>'}
function slider(k,title,ico,lo){return '<div class="line"><h3 class="row">'+svg(ico)+title+'</h3><b class="value" id="'+k+'Value">'+state[k]+'%</b></div><div class="row slider">'+(lo?'':'<button aria-label="减小音量" data-act="vol:-5">'+svg('minus')+'</button>')+'<input type="range" min="'+lo+'" max="100" step="5" id="'+k+'" aria-label="'+title+'" value="'+state[k]+'" style="--p:'+(state[k]-lo)/(100-lo)*100+'%">'+(lo?'':'<button aria-label="增大音量" data-act="vol:5">'+svg('add')+'</button>')+'</div>'}
const eventNames=['','星尘鲸过境','幽光鱼群','浮游星潮'];
let eventDue=performance.now()+120000,lastKind=0,eventDirty=false;
function eventPanel(){
 return '<div class="panel encounters"><div class="line"><h3 class="row">'+svg('whale',48)+'随机事件</h3>'+toggle('自动随机事件','auto',state.autoEvents)+'</div>'+
 '<div class="line mt"><label for="seconds" class="sub">触发间隔</label><div class="row"><input id="seconds" type="number" min="1" max="86400" step="1" inputmode="numeric" value="'+state.eventSeconds+'">秒'+button('apply','保存','soft')+'</div></div>'+
 '<p id="countdown" class="hint" aria-live="off"></p><p class="hint">星尘鲸过境 · 幽光鱼群 · 浮游星潮</p>'+button('randomNow','手动触发一次','accent wide mt')+'</div>';
}
function eventControls(){
 if(current!==1||!$('#seconds'))return;
 const locked=!!state.tr||state.lockTouch;
 const guard=$('[data-act=lock]');
 guard.setAttribute('aria-checked',locked);guard.disabled=!!state.tr;
 $('#lockHint').textContent=state.tr?'棱镜模式已自动锁定触屏。切回正常直看可解除，按键和手机仍可操作。':locked?'触屏已锁定，按键和手机仍可操作。':'直看模式下可独立锁定触屏，避免棱镜压屏误触。';
 $('[data-act=auto]').setAttribute('aria-checked',state.autoEvents);
 if(!eventDirty&&document.activeElement!==$('#seconds'))$('#seconds').value=state.eventSeconds;
 eventClock();
}
function eventClock(){
 if(current!==1||!$('#countdown'))return;
 const next=state.autoEvents?'下次触发约 '+max(0,Math.ceil((eventDue-performance.now())/1000))+' 秒后':'自动已关闭，仍可手动触发';
 const txt=next+(lastKind?' · 上次为'+eventNames[lastKind]:'');
 if($('#countdown').textContent!==txt)$('#countdown').textContent=txt;
}
function eventInput(){
 const value=$('#seconds').value;
 if(!/^[0-9]+$/.test(value)||+value<1||+value>86400){toast('请输入 1 至 86400 的整数秒数');$('#seconds').focus();return 0}
 return +value;
}
document.addEventListener('input',e=>{if(e.target.id==='seconds')eventDirty=true});
document.addEventListener('keydown',e=>{if(e.target.id==='seconds'&&e.key==='Enter')$('[data-act=apply]').click()});

function controls(){
 eventDirty=false;
 $('#control').innerHTML=pageTitle('设备控制','模拟屏幕 · 240 × 240')+'<div class="cards"><div class="panel"><div class="line"><h3 class="row">'+svg('screen')+'屏幕页面</h3><span class="value" id="pageNow">'+pages[state.page]+(state.page>1?' · 样张':'')+'</span></div><div class="view"><canvas id="display"></canvas></div><div class="modes">'+pages.map((p,i)=>button('pg:'+i,svg(['fish','status','sun','clock','bat'][i])+p,state.page===i?'chosen':'')).join('')+'</div><div class="line mt">'+button('turn:-1',svg('prev')+'上一页','textbtn')+button('turn:1','下一页'+svg('next'),'textbtn')+'</div></div><div class="stack">'+eventPanel()+'<div class="panel">'+slider('volume','音量','sound',0)+'<div class="line"><span class="sub">环境水声与音效</span>'+toggle('声音','sound',state.sound)+'</div></div><div class="panel">'+slider('brightness','屏幕亮度','sun',10)+'<p class="hint">夜间 22:00–07:00 自动调低至 55%</p></div><div class="panel"><div class="line"><h3 class="row">'+svg('prism')+'棱镜模式</h3>'+toggle('棱镜模式','prism',state.tr!==0)+'</div><div class="seg">'+['正常直看','左右镜像','上下翻转','旋转 180°'].map((s,i)=>button('tr:'+i,s,state.tr===i?'chosen':'')).join('')+'</div><div class="line mt"><h3>锁定触屏</h3>'+toggle('锁定触屏','lock',false)+'</div><p class="hint" id="lockHint"></p></div></div></div>'
 eventControls()
}
function network(){
 $('#network').innerHTML=pageTitle('网络设置','本地模拟')+'<div class="cards"><div class="stack"><div class="panel"><h3>当前网络</h3><canvas class="statusIcon" id="signal"></canvas><div class="statusTitle">'+(escapeText(state.net)||'等待配网')+'</div>'+info([['信号强度',state.net?'−58 dBm':'—'],['IP 地址',state.net?'192.168.1.23':'192.168.4.1'],['局域网域名','cybertank.local'],['天气城市',state.city]])+'</div>'+panel('重新配网','<p class="hint">清除模拟连接，预览鱼缸开启配网热点后的状态。</p>'+button('resetNet','清除网络设置','danger mt wide'))+'</div><div class="panel"><div class="line"><h3>选择 Wi-Fi</h3>'+button('scan',svg('wifi')+'扫描网络','textbtn')+'</div><div class="networks"></div><div class="group"><label>Wi-Fi 名称<input id="ssid" maxlength="32" value="'+escapeText(state.net)+'" placeholder="选择或输入演示网络"></label><label>Wi-Fi 密码<input disabled placeholder="预览模式无需输入密码"></label><label>天气城市<select id="city">'+cities.map(s=>'<option '+(state.city===s?'selected':'')+'>'+s+'</option>').join('')+'</select></label>'+button('connect','模拟连接','accent wide')+'<p class="hint">仅演示页面流程，不扫描真实网络，也不会修改鱼缸的配网信息。</p></div></div></div>'
}
function clockNow(){return new Date().toTimeString().slice(0,8)}
function system(){
 $('#system').innerHTML=pageTitle('系统状态','本地模拟')+'<div class="cards"><div class="stack"><div class="panel"><div class="line"><h3>电源</h3><span class="sub">电池供电</span></div><canvas id="orb" class="statusIcon"></canvas>'+info([['电池电压','4.08 V'],['当前亮度',state.brightness+'%']])+'</div>'+panel('鱼缸状态',info([['缸内生物',state.fish.length+' / 5'],['平均饱食度',avg()+'%'],['最低饱食度',min(...state.fish.map(f=>f.sat))+'%'],['屏幕页面',pages[state.page]]]))+'</div><div class="stack">'+panel('环境',info([['时间','<i id="currentTime" style="font-style:normal">'+clockNow()+'</i>'],['天气',state.city+' · 多云 7°'],['当前环境',state.garden?'深海花园':'无尽深海']]))+panel('固件与硬件',info([['固件版本','1.2.3-abyss.13'],['本次重启原因','上电启动'],['运行时间','<span id="uptime">00:00:00</span>'],['芯片','ESP32-S3'],['空闲内部内存','42 KB'],['PSRAM','8 MB'],['Flash','16 MB'],['MAC 地址','02:00:00:00:00:01']]))+'</div></div>'
}
function navigate(i){current=i;all('nav button').forEach((b,j)=>{b.classList.toggle('active',i===j);b.setAttribute('aria-current',i===j?'page':'false');$('#'+tabs[j]).hidden=j!==i});[updateHome,controls,network,system][i]();window.scrollTo(0,0)}
function setSlider(input,val){input.value=val;state[input.id]=+input.value;$('#'+input.id+'Value').textContent=input.value+'%';input.style.setProperty('--p',100*(input.value-input.min)/(input.max-input.min)+'%')}
document.addEventListener('input',e=>{if(e.target.type==='range')setSlider(e.target,e.target.value)});
function full(){zen=!zen;$('.hero').classList.toggle('zen',zen);$('.expand').innerHTML=svg(zen?'close':'expand');$('.expand').setAttribute('aria-label',zen?'退出全屏':'全屏观赏')}
document.addEventListener('keydown',e=>{if(e.key==='Escape'&&zen)full()});
function whale(){
 let available=[1,2,3].filter(i=>time>=[0,whaleAt+whaleDuration,shoalAt+9,bloomAt+8][i]);
 let pool=available.filter(i=>i!==lastKind);
 if(!pool.length)pool=available.length?available:[lastKind===2?3:2];
 lastKind=pool[Math.floor(Math.random()*pool.length)];
 if(lastKind===1)whaleAt=time;
 if(lastKind===2)shoalAt=time;
 if(lastKind===3)bloomAt=time;
 toast(eventNames[lastKind]);eventClock()
}
setInterval(()=>{
 if(state.autoEvents&&performance.now()>=eventDue){
   const period=state.eventSeconds*1000;
   eventDue+=period*(1+Math.floor((performance.now()-eventDue)/period));
   whale()
 }
 eventClock()
},200);
document.addEventListener('click',e=>{
 const b=e.target.closest('[data-act]');if(!b||b.disabled)return;
 const [k,param]=b.dataset.act.split(':'),i=Number(param);
 switch(k){
 case 'tab':$('.msg').hidden=true;navigate(i);break;
 case 'phone':mobileMode(!document.body.classList.contains('phone'));break;
 case 'expand':full();break;
 case 'close':modal.close();break;
 case 'scene':openSheet('切换环境',['无尽深海','深海花园'].map((s,j)=>button('env:'+j,svg(j?'drop':'waves')+'<span class="flex">'+s+'<small>'+(j?'幽光海羽，点亮深海的边缘':'深蓝海水，缓慢飘落的海洋雪')+'</small></span>'+((!!j===state.garden)?svg('check'):''),'choice'+(!!j===state.garden?' chosen':''))).join(''));break;
 case 'env':state.garden=!!i;updateHome();modal.close();break;
 case 'feed':feedAt=time;let fullNow=avg()===100;state.fish.forEach(f=>f.sat=min(100,f.sat+12));updateHome();toast(fullNow?'大家都已经吃饱了':'已投喂 · 平均饱食度 '+avg()+'%');break;
 case 'stir':stirAt=time;toast('水流已搅动');break;
 case 'clear':cleanAt=time;toast('正在换水');clearTimeout(foodTimer);foodTimer=setTimeout(()=>toast('换水完成'),1900);break;
 case 'randomNow':case 'whale':if(current!==0)navigate(0);whale();break;
 case 'auto':state.autoEvents=!state.autoEvents;eventDue=performance.now()+state.eventSeconds*1000;eventControls();break;
 case 'apply':{const seconds=eventInput();if(!seconds)break;if(seconds!==state.eventSeconds)eventDue=performance.now()+seconds*1000;state.eventSeconds=seconds;eventDirty=false;eventControls();toast('间隔已设为 '+seconds+' 秒');break}
 case 'lock':state.lockTouch=!state.lockTouch;eventControls();break;
 case 'book':openSheet('浮游图鉴',grid(false));break;
 case 'bio':openSheet(species[i],portrait(i,'largeArt')+'<p>'+about[i]+'</p>'+button(i===6?'visit':'add:'+i,i===6?'触发随机事件':state.fish.length===5?'已满缸 · 查看缸内生物':'添加到鱼缸','accent wide mt'),'book');break;
 case 'visit':modal.close();whale();break;
 case 'fish':inspect(i);break;
 case 'drop':{let id=state.fish[detailIndex].id;openSheet('确认放生','<p>放生'+(i?'所有':'这一只')+species[id]+'？放生后会腾出鱼缸空间。</p><div class="line mt">'+button('fish:'+detailIndex,'取消','soft wide')+button('release:'+i,'确认放生','danger wide')+'</div>');break}
 case 'release':{let id=state.fish[detailIndex].id,next=state.fish.filter((f,j)=>i?f.id!==id:j!==detailIndex);if(next.length)state.fish=next;modal.close();updateHome();toast('已放生'+species[id]);break}
 case 'add':if(state.fish.length>=5){modal.close();$('#residents').scrollIntoView({block:'center'});break}selected=param?i:0;qty=1;addSheet();break;
 case 'select':selected=i;all('[data-act^="select:"]').forEach((el,j)=>el.classList.toggle('chosen',j===i));updateQty();break;
 case 'qty':qty+=i;updateQty();break;
 case 'place':for(let j=0;j<qty&&state.fish.length<5;j++)state.fish.push({id:selected===6?Math.floor(Math.random()*6):selected,sat:80});updateHome();modal.close();toast('已添加 '+qty+' 只生物');break;
 case 'vol':setSlider($('#volume'),state.volume+i);break;
 case 'sound':state.sound=!state.sound;b.setAttribute('aria-checked',state.sound);break;
 case 'prism':case 'tr':state.tr=k==='tr'?i:(state.tr?0:2);all('.seg button').forEach((el,j)=>el.classList.toggle('chosen',state.tr===j));$('[data-act=prism]').setAttribute('aria-checked',!!state.tr);eventControls();break;
 case 'turn':case 'pg':state.page=k==='pg'?i:(state.page+i+5)%5;all('.modes button').forEach((el,j)=>el.classList.toggle('chosen',state.page===j));$('#pageNow').textContent=pages[state.page]+(state.page>1?' · 样张':'');break;
 case 'scan':$('.networks').innerHTML=['Abyss_2.4G','DeepBlue','Coral_Guest'].map((v,j)=>button('ssid:'+j,'<span class="row">'+svg('wifi')+v+'</span><small>−'+[58,65,78][j]+' dBm</small>','')).join('');break;
 case 'ssid':$('#ssid').value=b.querySelector('span').textContent;break;
 case 'connect':if(!$('#ssid').value.trim()){toast('请选择或输入演示网络');break}state.net=$('#ssid').value.trim();state.city=$('#city').value;network();toast('模拟网络已更新');break;
 case 'resetNet':openSheet('清除网络设置','<p>只清除本次预览中的连接信息。</p><div class="line mt">'+button('close','取消','soft wide')+button('forget','确认清除','danger wide')+'</div>');break;
 case 'forget':state.net='';modal.close();network();toast('已进入模拟配网模式');break;
 }
});
