function statusArt(el,t){
 let s=fit(el);if(!s)return;let[g,w,h]=s;g.translate(w/2,h/2);
 if(el.id==='signal'){
 for(let j=1;j<=4;j++){let p=path(61,u=>[j*15*sin((u-.5)*2),36-j*15*cos((u-.5)*2)]);silk(g,p,'#69dbff',1.6,.7+.22*cos(3*t-j))}glint(g,[0,36],3,'#8dfaff')
 }else{
 g.save();g.beginPath();g.arc(0,0,50,0,TAU);g.clip();let wave=path(110,u=>[104*u-52,-34+sin(u*7+t)*3+sin(u*14-t)*1.6]);line(g,[...wave,[52,52],[-52,52]],'#0daa96',0,.25,true);silk(g,wave,'#6effe5',1);glow(g,0,47,48,'#30fdd3',.26);g.restore();silk(g,path(120,u=>[50*cos(TAU*u),50*sin(TAU*u)]),'#6cfbe3',1.3);g.font='500 27px -apple-system,sans-serif';g.textAlign='center';g.fillStyle='#efffff';g.fillText('86%',0,9)
 }}
const previews=pics.map(src=>{let im=new Image();im.src=src;return im});
function screen(t){
 let el=$('#display'),s=fit(el);if(!s)return;let[g,w]=s;
 el.style.filter='brightness('+state.brightness+'%)';el.style.transform=['none','scaleX(-1)','scaleY(-1)','rotate(180deg)'][state.tr];
 g.scale(w/240,w/240);g.fillStyle='#010409';g.fillRect(0,0,240,240);
 if(state.page>=2){g.drawImage(previews[state.page-2],0,0,240,240);return}
 range(75,i=>point(g,[rnd(i)*240,(rnd(142+i)*240+3*t)%240],rnd(i),i%2?'#78deff':'#af94ff',.55));
 if(!state.page){
 let coords=[[83,79],[165,154],[172,51],[55,178],[113,126]];
 if(state.garden)range(17,i=>line(g,path(20,u=>[i*14+4*sin(t+u*4+i),240-u*(18+rnd(i)*24)]),'#49e9da',1,.5));
 state.fish.forEach((f,i)=>animal(g,f.id,coords[i][0]+16*sin(t*.5+i),coords[i][1]+12*cos(t*.66+i),i===0?62:45,t+i));
 }else{
 let f=state.fish[0];animal(g,f.id,120,89,108,t);g.fillStyle='#e1f5ff';g.textAlign='center';g.font='16px -apple-system,sans-serif';g.fillText(species[f.id],120,28);g.font='15px -apple-system,sans-serif';g.fillText('饱食度    '+f.sat+'%',120,176);g.fillStyle='#a9d5ff';g.font='13px -apple-system,sans-serif';g.fillText('平均饱食度 '+avg()+'%     鱼数 '+state.fish.length+'/5',120,219);
 range(51,i=>point(g,[45+i*3,192],.9,'#88dbff',i*2<f.sat?.87:.23));glint(g,[45+1.5*f.sat,192],2.6,'#9cffff')
 }}
let prev=-100,elapsed=0;const reduce=matchMedia('(prefers-reduced-motion: reduce)');
function draw(now){
 requestAnimationFrame(draw);
 if(now-prev<31)return;
 elapsed+=min(65,now-prev)/1000;prev=now;
 time=elapsed;let phase=reduce.matches?0:time;
 if(current===0)tank($('#sea'),time);
 if(current===1)screen(phase);
 if(current===2)statusArt($('#signal'),phase);
 if(current===3){statusArt($('#orb'),phase);$('#currentTime').textContent=clockNow();$('#uptime').textContent=[Math.floor(now/3600000),Math.floor(now/60000)%60,Math.floor(now/1000)%60].map(fmt).join(':')}
 all('canvas[data-art]').forEach(c=>thumb(c,phase))
}
navigate(0);requestAnimationFrame(draw)
