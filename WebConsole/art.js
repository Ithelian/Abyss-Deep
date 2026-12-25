const {sin,cos,PI,abs,pow,sqrt,min,max,exp}=Math,TAU=PI*2,lerp=(a,b,k)=>a+(b-a)*k,clamp=(x,a,b)=>min(b,max(a,x));
function rnd(i){let n=Math.imul(i+2987,0x9e3779b9);n^=n>>>16;n=Math.imul(n,0x85ebca6b);n^=n>>>13;return(n>>>0)/4294967296}
const range=(n,fn)=>{for(let i=0;i<n;i++)fn(i,i/n)};
function line(g,pts,col,w=1,opacity=1,fill=false){
 g.globalAlpha=clamp(opacity,0,1);g.beginPath();g.moveTo(...pts[0]);for(let i=1;i<pts.length;i++)g.lineTo(...pts[i]);if(fill){g.closePath();g.fillStyle=col;g.fill()}else{g.strokeStyle=col;g.lineWidth=w;g.stroke()}g.globalAlpha=1
}
function path(n,f){let array=[];for(let i=0;i<=n;i++)array.push(f(i/n));return array}
function point(g,[x,y],r,col,a=1){
 g.globalAlpha=clamp(a,0,1);g.fillStyle=col;g.beginPath();g.arc(x,y,r,0,TAU);g.fill();g.globalAlpha=1
}
function glow(g,x,y,r,col,a=1,stretch=1){
 g.save();g.translate(x,y);g.scale(1,stretch);let gr=g.createRadialGradient(0,0,0,0,0,r);gr.addColorStop(0,col);gr.addColorStop(.32,col+'62');gr.addColorStop(1,col+'00');g.globalAlpha=clamp(a,0,1);g.fillStyle=gr;g.fillRect(-r,-r,2*r,2*r);g.restore()
}
function silk(g,pts,col,w,a=1){line(g,pts,col,w*6,a*.065);line(g,pts,col,w*2.5,a*.19);line(g,pts,col,w,a*.91);line(g,pts,'#e4fcff',w*.45,a*.7)}
function glint(g,p,r,col){glow(g,...p,r*5,col,.53);point(g,p,r,col);point(g,p,r*.53,'#fff')}
function bez(a,b,c,d,t){let u=1-t;return [0,1].map(i=>u*u*u*a[i]+3*u*u*t*b[i]+3*u*t*t*c[i]+t*t*t*d[i])}
function manta(g,t,detail){
 let phase=t*1.9+.24,theta=-.55+.095*sin(t*.66),bank=.36+.17*sin(t*.88),roll=bank+.15*sin(phase-.45);
 let project=(x,y)=>[cos(theta)*x-sin(theta)*y,sin(theta)*x+cos(theta)*y];
 function wing(x,y){let f=abs(y)/27,q=phase-1.55*f+.048*x,lift=f*(2.9+9.2*sin(q))+1.1*sin(phase-.35)*f*f,span=y*(1-.13*sin(q)**2*f),z=lift*cos(bank)-span*sin(bank);return project(x+.255*z-1.7*f*f*cos(q),span*cos(roll)+lift*sin(roll))}
 let c='#49d9ff',b='#438fff',hi='#9cfaff';
 function tail(u){return project(-15.7-27*u,u*(1.1+3.4*sin(phase*.72-u*3.6))+4.5*u*u*sin(t*.82))}
 let tailPath=path(68,tail);line(g,tailPath,c,.16,.4);range(58,(i,u)=>point(g,tail(u),.05+.09*rnd(300+i),c,(1-u)*.84));
 for(let side of [-1,1]){
  let part=([x,y])=>wing(x,side*y);
  function edge(u){return bez([12.7,4],[13.6,10.3],[8.4,23.7],[-4.8,26.8],u)}
  function back(u){return u<.23?bez([-15.7,0],[-18.7,.8],[-14.7,3.1],[-13.1,5.1],u/.23):bez([-13.1,5.1],[-8.4,11.6],[-7.1,26.2],[-4.8,26.8],(u-.23)/.77)}
  function surf(u,v){let [x,y]=back(u),[a,h]=edge(u);return part([lerp(x,a,v),lerp(y,h,v)-1.35*sin(v*PI)*(1-u)])}
  const lead=path(65,u=>part(edge(u))),trail=path(65,u=>part(back(u))),horn=path(20,u=>part(bez([12.7,4],[14.5,4.9],[18.7,5.7],[19.5,3.8],u))),lip=path(18,u=>part(bez([19.5,3.8],[15.6,4.4],[14.3,1.2],[14.1,0],u)));
  line(g,[...lead,...trail.slice().reverse(),part([14.1,0]),...lip.slice().reverse(),...horn.slice().reverse()],b,0,.078,true);
  range(detail?28:12,(i,v)=>{let vv=1-pow(v,1.7);line(g,path(31,u=>surf(u,vv)),i%4?b:c,.09,.035+.075*vv)});
  range(detail?25:10,(i,u)=>{line(g,path(26,v=>surf(u*.9+.08*sin(PI*v),v)),b,.08,.048+.06*(1-u))});
  if(detail)range(690,(i)=>{let u=rnd(1100+i),v=rnd(i+560);point(g,surf(u,v),.025+.09*rnd(300+i),i%4?c:'#a2faff',(.12+.53*pow(v,5))*(.7+.3*sin(i+t*1.3)))});
  for(let j=0;j<4;j++)line(g,path(40,u=>surf(u,.97-j*.056+sin(PI*u)*.025)),j%2?b:c,.12,.22-j*.038);
  const strength=side>0?1:.88;
  silk(g,lead,c,.38,strength);silk(g,trail,b,.27,.78);line(g,trail,c,.14,.85);silk(g,horn,hi,.37);silk(g,lip,c,.31,.9);
  silk(g,path(36,u=>part(bez([11.9,5.2],[4.8,1.3],[1.8,4.5],[-14,.25],u))),c,.21,.55);
  line(g,path(30,u=>part(bez([10,5],[7.2,4.2],[-1,6],[-13,1],u))),b,.18,.7);
  range(detail?136:47,(i,u)=>{let n=rnd(i+170);point(g,surf(u,1-rnd(i+600)**2*.14),.04+n*.17,hi,n*.76);point(g,surf(u,rnd(i+200)**2*.12),.04+n*.13,c,n*.67)});
  range(12,(i,u)=>{point(g,part([8-19*u,2.8+sin(4*u)+rnd(i)]),.12+rnd(i+33)*.18,hi,.3+.5*rnd(i))});
  glint(g,part([12.7,4.96]),.59,hi);glint(g,part([-4.8,26.8]),.46,c);glint(g,part([-13.1,5.1]),.31,c);
 }
}
function medusa(g,t,detail,id=1){
 const long=id===4,phase=2.1*t,pulse=.5+.5*cos(phase-.37*(1-cos(phase))),r=(long?15.3:14.8)-3.6*pulse,h=13+4.5*pulse,a=.27+.14*sin(.8*t),col=long?'#ff77b3':'#a77aff',hi=long?'#ffb9dc':'#e7beff',cold=long?'#db498d':'#646fff';
 let q=(x,y,z=0)=>{const f=155/(155-z);y+=z*(.23+.095*sin(t));return [(x*cos(a)-y*sin(a))*f,(x*sin(a)+y*cos(a))*f]};
 function bell(v,u){let w=r*sin(PI*u*.5)*(1-.27*(1-u*u)*(1-.76*pulse));return q(w*cos(v),-4-h*cos(PI*u*.5)+.66*cos(8*v+.4*t)*u*u,w*sin(v))}
 let rim=path(100,u=>bell(TAU*u,1));line(g,rim,col,0,.09,true);
 range(long?7:detail?19:10,(i,f)=>{
  let ang=f*TAU+.3*sin(t*.86),len=(long?37:17)+(long?8:13)*rnd(102+i),width=long?1.1:.09+rnd(104+i)*.24;
  let strand=u=>{let w=r*(.83-.56*u)*cos(ang)+u*(1.8+u*3)*sin(t*1.5-u*5+i*.72)+5*u*u*sin(.77*t+.86);return q(w,-4+len*u+u*1.8*sin(phase-u*3+i),r*sin(ang)*(1-u))};
  let pts=path(32,strand);
  for(let j=0;j<4;j++)line(g,pts.slice(j*8,j*8+9),i%3?col:hi,width,(1-j*.23)*(.35+.46*rnd(i)));
  if(detail)range(24,(k,u)=>point(g,strand(u),(.05+.16*rnd(k*2+i))*(long?2:1),hi,(1-u)*rnd(i+k+23)))
 });
 for(let side of [-1,1]){let p=path(33,u=>bell(side<0?PI:0,u));line(g,[...p,q(0,-3)],col,0,.12,true);silk(g,p,col,.42)}
 range(detail?48:22,(i,u)=>{
  let v=u*TAU+.08*sin(t),p=path(28,x=>bell(v,x));line(g,p,i%3?col:hi,i%6?.11:.28,i%6?.2:.52);
  if(detail)range(20,(j,x)=>point(g,bell(v,x),.04+.105*rnd(i+j*6),hi,.45*rnd(402+j+i)));
 });
 range(12,(i,u)=>line(g,path(72,v=>bell(v*TAU,1-u)),i%2?col:cold,.11,.17));
 silk(g,rim,col,.34,.78);silk(g,path(56,u=>bell(u*PI,1)),hi,.21,.88);
 range(13,(i,u)=>glint(g,bell(u*TAU,1),.15+.23*rnd(i+6),hi));
 for(let i of [-1,1]){silk(g,path(31,u=>bell(PI*.5+i*.7+.25*u,u)),hi,.26,.73);line(g,path(26,u=>bell(PI*.5+i*.45,u)),hi,.13,.5)}
}
function special(g,id,t){
 if(id===2){
 g.rotate(-.34+.16*sin(t));range(18,(i,f)=>{let a=f*TAU+t*.4;
 let loc=u=>[15*sin(PI*u)**.78*cos(a)*(1+.12*cos(TAU*u+t)),41*u-20+4*sin(PI*u)*sin(a)];
 line(g,path(55,loc),'#68faff',.21,.36);range(27,(j,u)=>line(g,[loc(u),loc(u+.018)],'hsl('+(170+115*(.5+.5*sin(12*u+t*2+a)))+',100%,74%)',.57,.32+.55*sin(a)**2))});
 for(let j of [-1,1])silk(g,path(27,u=>[j*(2+3*sin(u*3+t)*u),20+8*u]),'#60eafe',.2,.58)
 }else if(id===3){
 range(77,(i,f)=>{let a=TAU*f+t*.075,r=(i%2?19:23)+3*sin(i*5.1+t),p=u=>[r*u*cos(a+.095*sin(6*u+t)),r*u*sin(a+.095*sin(6*u+t))];line(g,path(35,p),'#ff6f80',.19,.62);glint(g,p(1),.37,'#ffb382');point(g,p(.68),.36,'#fff8bc')});range(8,(i,u)=>line(g,path(66,v=>[(4+u*9)*cos(TAU*v),(4+u*9)*sin(TAU*v)]),'#ff906f',.22,.6));glow(g,0,0,9,'#ff7033',.6)
 }else if(id===5){
 g.rotate(.16*sin(t));for(let j of [-1,1]){silk(g,path(60,u=>bez([0,-15],[j*15,-18],[j*11,4],[j*19,12],u)),'#ff9064',.49);silk(g,path(39,u=>bez([j*10,-8],[j*24,-24+4*sin(t*3)],[j*20,-2],[j*11,-3],u)),'#ffaf75',.36);glint(g,[j*8,-1],1.4,'#ffcf98')}
 range(23,(i,u)=>{let v=2*u-1;line(g,path(23,k=>[v*(10+10*k),-6+18*k+3*sin(4*v+t)*k]),'#ff9f77',.26,.41)});silk(g,path(67,k=>[(k-.5)*38,12+2*sin(21*k+t*3)]),'#ffbb96',.5)
 }else{
 const f=(x,y)=>[x,y+3.9*sin(x*.092-1.45*t)*max(0,-x/26)];let prof=u=>{let x=29-55*u,w=10.2*sin(PI*u)**.48*(1-.85*u);return[x,w]};
 for(let j of [-1,1]){silk(g,path(98,u=>{let [x,y]=prof(u);return f(x,y*j)}),'#73cbff',.31);silk(g,path(44,u=>{let [x,y]=bez([-25,0],[-28,8*j],[-35,8*j],[-37,j*8],u);return f(x,y)}),'#78baff',.27);line(g,path(27,u=>f(-25-12*u,j*8*pow(u,2.5))),'#90dfff',.27)}
 range(480,(i)=>{let [x,y]=prof(rnd(i));point(g,f(x,y*(2*rnd(520+i)-1)),.06+.17*rnd(i+44),'#7bd7ff',.75*rnd(i+72))});
 silk(g,path(36,u=>bez([10,5],[6,12],[-5,16],[-10,15],u)),'#64c6ff',.33);line(g,path(34,u=>bez([-10,15],[-4,13],[1,9],[3,7],u)),'#6696ff',.3);silk(g,path(17,u=>bez([1,-7],[-1,-9],[-3,-11],[-4,-11],u)),'#72afff',.32);line(g,path(21,u=>[29-u*17,1+sin(u*PI)*3]),'#c3edff',.26);glint(g,[15,1.3],.48,'#b9fdff')
 }
}
function animal(g,id,x,y,size,t,detail=false){
 g.save();g.globalCompositeOperation='lighter';g.translate(x,y);g.scale(size/54,size/54);g.lineJoin='round';g.lineCap='round';
 if(!id)manta(g,t,detail);else if(id===1||id===4){if(id===4){g.scale(.8,.8);g.translate(0,-9)}medusa(g,t,detail,id)}else special(g,id,t);g.restore()
}
function fit(el,scale=2){let r=min(devicePixelRatio||1,scale);if(el.clientWidth===0)return;let w=el.clientWidth,h=el.clientHeight;if(el.width!==Math.round(w*r)||el.height!==Math.round(h*r)){el.width=Math.round(w*r);el.height=Math.round(h*r)}let g=el.getContext('2d');g.setTransform(r,0,0,r,0,0);g.clearRect(0,0,w,h);return [g,w,h]}
let background,backKey='';
function ocean(g,w,h,garden){
 let key=[w,h,garden,devicePixelRatio].join();
 if(key!==backKey){
 backKey=key;background=document.createElement('canvas');let d=min(2,devicePixelRatio);background.width=w*d;background.height=h*d;const b=background.getContext('2d');b.scale(d,d);
 let gradient=b.createLinearGradient(0,0,0,h);gradient.addColorStop(0,'#073559');gradient.addColorStop(.36,'#05203f');gradient.addColorStop(.83,'#030d22');gradient.addColorStop(1,'#020a18');b.fillStyle=gradient;b.fillRect(0,0,w,h);
 b.globalCompositeOperation='lighter';glow(b,w*.66,-h*.09,w*.44,'#067bae',.63,h/w*1.9);
 range(100,(i,u)=>{let x=w*(.18+.86*rnd(i+83)),width=(1+pow(rnd(i+90),4)*41)*w/950,lean=((x/w-.82)*.75-.22)*h;
 let beam=b.createLinearGradient(0,0,0,h*(.27+rnd(i+24)*.85));beam.addColorStop(0,'#42ddff');beam.addColorStop(1,'#1998ff00');
 line(b,[[x,0],[x+width,0],[x+width*2+lean,h],[x+lean-width/2,h]],beam,0,.008+.053*rnd(i+174)**3,true)});
 range(2100,(i)=>{let x=rnd(i+160)*w,y=pow(rnd(i+52),2)*h*.19,alpha=.12*rnd(212+i)*max(0,1-5*y/h)*(1-abs(x/w-.68));line(b,path(7,u=>[x+u*rnd(i+31)*w*.048,y+sin(u*4+i)*(.25+y*.054)]),'#48cfff',.3+rnd(i+2)*1.5,alpha)});
 glow(b,.84*w,h*.55,w*.25,'#291979',.43,1.2);glow(b,.48*w,h*1.26,w*.37,'#033874',.45,.4);
 if(garden){
 range(32,(i,u)=>{let x=w*u,ht=h*(w/h<1.75&&u<.63?.42:1)*(.1+.24*rnd(i+31))*(.6+abs(u-.5)),c=['#36ccc0','#995df1','#36a5e7'][i%3];let stem=v=>[x+sin(v*2.7+i)*ht*.2,h+5-v*ht];line(b,path(45,stem),c,.94,.52);range(30,(j,v)=>{let p=stem(v),s=(j%2?1:-1)*ht*.14*(1-v*.67);let q=[p[0]+s,p[1]-abs(s)*rnd(i*19+j)];line(b,[p,q],c,.7,.34);glint(b,q,.5+rnd(j+42)*.8,c)})})}
 b.globalCompositeOperation='source-over';
 let dark=b.createLinearGradient(0,0,w,0);dark.addColorStop(0,'#010915a6');dark.addColorStop(.48,'#0107110f');dark.addColorStop(.77,'#01081600');dark.addColorStop(1,'#020a1b44');b.fillStyle=dark;b.fillRect(0,0,w,h);
 }
 g.drawImage(background,0,0,w,h)
}
let stirAt=-100,feedAt=-100,whaleAt=-100,cleanAt=-100,zen=false;
function tank(el,t){
 const size=fit(el);if(!size)return;let [g,w,h]=size;let mobile=w/h<1.75;
 ocean(g,w,h,state.garden);
 const eventTime=t;if(reduce.matches)t=1.6;let swirl=clamp(1-(eventTime-stirAt)/5,0,1),clear=eventTime-cleanAt;
 g.globalCompositeOperation='lighter';
 range(Math.round(w*h/680)+70,(i,f)=>{
 let depth=rnd(i+159),x=(w*rnd(i+730)+sin(i+t*.19)*9+5000*w+swirl*65*sin(t*2+i*.04))%w,y=(h*rnd(i+4)+depth*t*6+sin(t*.18+i)*4+h*100+swirl*30*cos(i+.74*t))%h;
 let c=i%7?'#54cfff':'#b394ff',a=(.15+.85*rnd(i+120))*(.66+.34*sin(t*1.12+i))*(mobile?.76:(.5+x/w*.65)),r=.3+pow(depth,5)*1.22;
 if(i%9===1)glow(g,x,y,6*r,c,a*.43);
 point(g,[x,y],r,c,a*.87);
 if(i%59===4){line(g,[[x,y-4],[x,y+4]],'#9bdfff',.8,a*.7);line(g,[[x-3,y],[x+3,y]],'#9bdfff',.7,a*.66);glow(g,x,y,8,c,.5)}
 });
 let pass=(eventTime-whaleAt)/12;
 if(pass<1){let x=w*(pass*2.3-.57),y=h*(.41-.12*pass+.05*sin(pass*PI));animal(g,6,x,y,min(w*.81,h*1.9),t,true);range(155,(i,u)=>point(g,[x-w*(.27+u*.28),y+h*(.07*sin(5*u+t)+.15*u*rnd(i))],rnd(i)*1.7,'#9adfff',.63*(1-u)))}
 let n=state.fish.length;
 state.fish.forEach(({id},i)=>{
  const cols=mobile?[[.408,.465],[.775,.528],[.705,.25],[.152,.57],[.759,.79]]:[[.567,.514],[.841,.491],[.714,.247],[.368,.723],[.722,.807]];
  let [u,v]=cols[i];if(zen&&mobile){u=[.37,.74,.6,.19,.65][i];v=[.42,.63,.2,.72,.84][i]}if(n===1)u=mobile?.51:.635;if(zen&&n===2&&!mobile)u-=.16;
  const phi=i*4.25,base=min(w*(zen?1:.71),h),s=base*(mobile?[.654,.412,.206,.206,.195]:[.81,.486,.27,.26,.24])[i]*(n>2?.85:1);
  let x=u*w+sin(.36*t+phi)*min(w*(mobile?.033:.052),72)+swirl*12*sin(3*t+i),y=v*h+h*(mobile?.022:.049)*(sin(.69*t+phi)+.42*cos(t*1.3+phi))+swirl*8*cos(3*t+i);
  if(i===0&&id===0)x+=s*.044;
  if(mobile&&!zen&&i===0&&id===0)y=min(y,h*.724-.45*s);
  if(id===1||id===4)y+=s*.042*sin(t*1.7);
  animal(g,id,x,y,s,t+(i?1.27:0),true)
 });
 let food=(eventTime-feedAt)/4;
 if(food<1)range(64,(i,u)=>{let x=w*((mobile?.58:.68)+.30*(rnd(i)-.5))+.06*w*sin(t+i)*food,y=h*(food*1.28-.22*rnd(i+88));if(!mobile||zen||y>h*.21&&y<h*.75)glint(g,[x,y],.56+rnd(i+211)*1.15,'#ffbf73')});
 if(clear<2){let y=h*(clear*.77-.28);range(8,(i,u)=>line(g,path(100,f=>[w*f,y+13*sin(f*9+u*3+t)+u*14]),'#66eaff',1,.32*(1-u)))}
 g.globalCompositeOperation='source-over';
}
function thumb(el,t){let size=fit(el);if(!size)return;let [g,w,h]=size,id=+el.dataset.art;animal(g,id,w*.5+(id===0?w*.05:id===6?w*.04:0),h*.49,min(w,h)*(id===6?.77:.92),t+id*1.27,w>160)}
