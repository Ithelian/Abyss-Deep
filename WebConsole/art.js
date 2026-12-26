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
 blueWhale(g,t);
 }
}
// Same body stations, projection and 0.18 Hz tail cycle as the device.
function blueWhale(g,t,u=.5){
 const phase=1.2+TAU*.18*t+.055*sin(.55*t),beat=phase-1.8;
 const p=2*u-1,drive=1-.62*exp(-(((u-.54)/.106)**2)),roll=.33+.17*cos(TAU*(u-.52))+.035*sin(.48*t);
 const yaw=-.54*p,dist=155+35*p*p, pitch=-.082*p+.014*drive*cos(phase-.3);
 const cp=cos(pitch),sp=sin(pitch),cy=cos(yaw),sy=sin(yaw),cr=cos(roll),sr=sin(roll);
 function project(x,y,z=0){
  let down=y*cr+z*sr,side=z*cr-y*sr,forward=x*cp-down*sp;
  let k=.58*155/(dist-sy*forward-cy*side);
  return [k*(forward*cy-side*sy),k*(sp*x+cp*down+.34*drive*sin(phase-.24))];
 }
 function spine(x){
  let a=clamp((5-x)/42,0,1),v=phase-1.8*a;
  return [x+drive**2*1.16*a**3*sin(v-.24)**2,drive*7.35*a*a*(.46+.54*a)*sin(v)];
 }
 let [bx,by]=spine(-37);
 const fluke=(aft,span,bend=0)=>{
  let f=abs(span)/10.6,twist=drive*(-.35*cos(beat)+.14*sin(beat))*(1-.32*f);
  return project(bx-aft*cos(twist),by+aft*sin(twist)+bend+f*f*(.53-.92*drive*cos(beat)),span)
 };
 const keys=[[-37,0,1.05,1.2],[-32,-.1,1.85,1.5],[-24,-.43,3.16,2.65],[-15,-.71,4.92,4.47],[-5,-.8,6.52,5.9],[7,-.73,7.57,6.85],[17,-.88,7.68,6.98],[25,-1.21,6.72,6.39],[33,-1.6,5.08,5.74],[39,-1.89,3.78,4.9],[43,-2,2.5,3.71],[44.6,-2,1.23,2.12],[45,-2,0,0]];
 function skin(x,angle){
  let i=0;while(i<keys.length-2&&x>keys[i+1][0])i++;
  let a=keys[max(0,i-1)],b=keys[i],c=keys[i+1],d=keys[min(keys.length-1,i+2)],h=c[0]-b[0],v=(x-b[0])/h;
  let f=j=>lerp(b[j],c[j],v*v*(3-2*v))+v*(1-v)*h*((1-v)*(c[j]-a[j])/(c[0]-a[0])-v*(d[j]-b[j])/(d[0]-b[0]));
  let [xx,yy]=spine(x);
  return project(xx,yy+f(1)+f(2)*sin(angle),f(3)*cos(angle));
 }
 const ice='#80caff',pearl='#c1e9ff';
 for(let s of [-1,1]){
  let edge=x=>skin(x,s*PI/2-roll);
  silk(g,path(118,v=>edge(-37+82*(1-(1-v)**1.5))),s<0?ice:pearl,.21,.88);
  let tip=fluke(10.25,10.6*s);
  silk(g,path(33,v=>bez(fluke(0,.73*s,.78*s),fluke(1.9,4.9*s,-.53),fluke(5.9,9.6*s,-.5),tip,v)),ice,.23,.8);
  silk(g,path(33,v=>bez(tip,fluke(8.1,7.1*s),fluke(8.7,1.4*s,.2),fluke(7.1,0),v)),pearl,.19,.79);
 }
 let [dx,dy]=spine(-23.5);
 line(g,[skin(-25,-PI/2-roll),project(dx,dy-5.17),project(dx+1.7,dy-4.95),skin(-19,-PI/2-roll)],ice,.24);
 range(210,i=>{let x=68*rnd(i)-30,a=-1.25+1.65*rnd(i+320);point(g,skin(x,a),.04+.125*rnd(i+21),ice,.23+.58*rnd(i+87)*(.7+.3*sin(.92*t+i)))});
 silk(g,path(45,v=>skin(23.5+21.44*v,.29+.19*v-.18*sin(v*PI))),pearl,.16,.83);
 range(5,i=>line(g,path(33,v=>skin(10+v*(33-i*.82),.55+.135*i+.11*cos(5*v))),ice,.104,.38));
 let dip=.37+.22*(.44*sin(.41*t+.5)+.075*sin(phase-.43));
 for(let j of [-1,1])silk(g,path(46,v=>{
  let l=11.65*v,c=j*1.98*sqrt(max(0,1-v*v))*(1-.60*v);
  return project(15.7-.72*l+.31*c-.32*v*v,2.45+.694*sin(dip)*l+.94*c+.61*sin(v*PI),6.15+.694*cos(dip)*l-.06*c+.28*v*v);
 }),j===1?pearl:ice,.21);
 glint(g,skin(20.2,.005),.33,pearl);
}
let shoalAt=-100,bloomAt=-100,whaleDuration=17.5;
function encounters(g,w,h,t){
 let a=t-shoalAt;
 if(a>=0&&a<9)range(19,i=>{
  let v=i*2.4,z=.5+.5*sin(v+1),x=w*(333-442*a/9+51*sin(v)+9*cos(a*.93+v))/240;
  let y=h*(94+31*sin(v*.78)+22*sin(x/w*5+.57*a)+3*sin(a*2+v))/240;
  let length=(5+6*z)*min(w,h)/240;
  let locus=q=>[x+length*q,y+q*q*2.4*sin(10*a+v)+q*2*cos(v)];
  line(g,path(11,locus),'#61eaff',.75+z*.7,.37+.49*z);glint(g,[x,y],1+z,'#bbefff');
  range(4,j=>point(g,locus(.12+.22*j),.72,'#63fdff',.59));
  let [xx,yy]=locus(1);line(g,[[xx+2,yy-2],[xx,yy],[xx+2,yy+2]],'#8efbff',.7,.63);
 });
 let b=t-bloomAt;
 if(b>=0&&b<8)range(196,i=>{
  let v=i*2.4,r=10+rnd(i)*151,pulse=clamp(1-abs(b-.033*r-1.12-.24*sin(v)),0,1);
  if(pulse>0)glint(g,[w*(98+r*cos(v+.043*b))/240,h*(137+.72*r*sin(v+.043*b)-2*b)/240],pulse*(1.2+rnd(79+i)*1.7),i%3?'#6afbdd':'#9eabff');
 });
 const u=(t-whaleAt)/whaleDuration;
 if(u<0||u>=1)return;
 const size=min(w*.83,h*1.98),x=u*(w+size*1.16)-size*.58,y=h*(.34-.10*(2*u-1)**2);
 g.save();g.translate(x,y);g.scale(size/54,size/54);blueWhale(g,t-whaleAt,u);g.restore();
 range(80,(i,f)=>point(g,[x-size*(.51+.18*f),y+size*(.024*sin(f*7+t)+.073*sin(t*1.13-1.8-f)+.18*(rnd(i)-.5))],rnd(211+i)*1.45,'#8bcfff',.48*(1-f)));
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
 encounters(g,w,h,eventTime);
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
