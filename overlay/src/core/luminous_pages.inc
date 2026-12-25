#include "core/pages.h"
#include "type.h"
#include <cstdio>
#include <algorithm>
using namespace tank;
namespace pages {
namespace {
using gfx::Canvas;
constexpr Ink blue{80,179,255}, mist{144,222,255}, iris{147,126,255}, foam{79,244,219}, moon{255,215,155};
constexpr uint32_t white=0xe1f5ff, pale=0xa8d9fc, dim=0x7faacb;
using type::draw;
float unit(float v){return v-floorf(v);}
float seed(int i){unsigned v=i*0x9e3779b9u; v^=v>>16;v*=0x21f0aaad;v^=v>>15;return (v%65536)*.0000152587890625f;}
// The fixed radial lights are symmetric. Store one quadrant in flash.
// Reuse exact additive blending over snow. Empty pixels take a palette lookup.
template<int W,int H> struct Radiance {
    uint8_t a[H][W]{};
    int edge[H]{};
    constexpr Radiance(float rx,float ry,float power) {
        for(int y=0;y<H;y++)for(int x=0;x<W;x++){
            float v=y/ry,u=x/rx,r=1-v*v-u*u;
            int q=r>0?int(255*power*r*r*r):0;
            a[y][x]=q;
            if(q)edge[y]=x+1;
        }
    }
    void paint(Canvas& c,int cx,int cy,Ink col)const {
        auto color=gfx::rgb((col.r<<16)|(col.g<<8)|col.b);
        uint16_t lut[32];
        for(int k=0;k<32;k++)lut[k]=gfx::scale565(color,k);
        for(int j=0;j<H;j++){
            int w=edge[j];if(!w)break;
            for(int side=0;side<1+(j!=0);++side){
                int y=side?cy-j:cy+j;
                auto* dst=c.px+240*y+cx;
                for(int i=1-w;i<w;++i){
                    int power=a[j][abs(i)];
                    if(!dst[i])dst[i]=lut[power];
                    else gfx::add_px(c,cx+i,y,color,power);
                }
            }
        }
    }
};
constexpr Radiance<107,90> dialLight(106,89,.085f);
constexpr Radiance<92,92> orbLight(91,91,.072f);
constexpr Radiance<71,71> clearLight(24*2.9f,24*2.9f,.11f);
constexpr Radiance<59,59> mixedLight(20*2.9f,20*2.9f,.11f);
void glow(Canvas& c,P p,float rx,float ry,Ink col,float k){
    auto color=gfx::rgb((col.r<<16)|(col.g<<8)|col.b);
    const int x0=std::max(0,int(p.x-rx)),x1=std::min(240,int(p.x+rx)+1);
    const float invX=1/rx,invY=1/ry;
    for(int y=std::max(0,int(p.y-ry));y<std::min(240,int(p.y+ry)+1);++y){
        float r=1-sq((y-p.y)*invY);
        for(int x=x0;x<x1;++x){
            float a=r-sq((x-p.x)*invX);
            if(a>0){int amount=int(255*k*a*a*a); if(amount)gfx::add_px(c,x,y,color,amount);}
        }
    }
}
void star(Canvas& c,P p,Ink tone,float sz,float k){
    Pen a{c,tone,k};glow(c,p,sz*2.8f,sz*2.8f,tone,.14f*k);
    for(float j:{-1.f,1.f}){
        a.line(6,.73f,0,[&](float u){return p+P{j*sz*.87f*u,0};});
        a.line(6,.85f,0,[&](float u){return p+P{0,sz*1.24f*j*u};});
    }
    a.point(p,1.45f);
}
void snow(Canvas& c,float t){
    gfx::fill(c,0);
    for(int i=1;i<=86;++i){
        float f=seed(31+i*7),v=seed(i+95),x=10+220*seed(i*17)+3*rsin(t*.37f+i),y=6+228*unit(v+(1+3*f)*t/228);
        float b=(.15f+.51f*f*f)*(.75f+.25f*rcos(i*.3f+t*1.4f));
        if(y>149 && x>16 && x<224)b*=.48f;
        if(y<36 && fabsf(x-120)<72)b*=.27f;
        Pen{c,i%4?blue:iris}.point({x,y},b);
    }
}
void title(Canvas& c,const char* text,float t,Ink hue=mist){
    float sz=16;
    while(type::width(text,sz,2,1)>157 && sz>10)sz--;
    float w=std::min(157,type::width(text,sz,2,1))*.5f;
    draw(c,120,23,text,sz,white,2,1,157,.2f);
    for(float side:{-1.f,1.f}){
        float x=120+side*(w+14);
        star(c,{x,23},hue,3,.68f+.11f*rsin(t*1.1f));
        Pen{c,hue}.line(12,.42f,0,[&](float v){return P{x+side*(5+v*17),23};});
    }
}
void chevron(Canvas& c,float x,float y,float s,Ink hue){
    Pen pen{c,hue};for(float d:{-1.f,1.f})
        pen.line(10,1.1f,.42f,[&](float u){return P{x+7*s*(.5f-u),y+u*9*d};});
}
void portrait(Canvas& c,int sp,float t){
    float a=.14f*rsin(.59f*t),phase=t*lookup(sp)->cycle;
    P p{120+3*rsin(.56f*t),89+2.3f*rcos(1.15f*t)};
    switch(sp){
        case SP_GLIDER:manta({c,ice,1.24f},p+P{9,-1},-.47f+a,.51f+a,phase,t,1.94f,.58f*rcos(t*.72f));break;
        case SP_JELLY:medusa({c,{158,116,255},1.34f},p+P{1,-13},.25f+a,phase,t,2.09f,.33f);break;
        case SP_FIREWORK:firework(c,p,.12f+a,phase,t,1.51f);break;
        case SP_PHANTOM:phantom(c,p+P{0,-27},.12f+a,phase,t,1.24f,.1f);break;
        case SP_FLAPJACK:flapjack(c,p,.04f+a,phase,t,1.96f);break;
        case SP_COMB:ctenophore(c,Pose(p,1.98f,-.25f+a),phase,t);break;
    }
}
constexpr Ink amber{255,185,81}, coral{255,96,123};
void status(Canvas& c,const tank::Tank& tk,const SystemInfo& info,float t){
    int n=tk.fish_count();
    if(n==0){
        title(c,"星尘鲸",t);
        whale(c,.5f,t,1,108,0,0);
        draw(c,120,197,"过境访客",15,pale,3);
        return;
    }
    int i=std::clamp(info.status_fish,0,n-1),sp=tk.fish_species(i);
    uint32_t tint=lookup(sp)->tint;
    Ink hue{int(tint>>16),int(tint>>8&255),int(tint&255)};
    title(c,tk.fish_name(i),t,hue);
    portrait(c,sp,t);
    if(n>1){
        chevron(c,21,92,-1,mist);chevron(c,219,92,1,mist);
        for(int k=0;k<n;k++){
            P p{120+(k-(n-1)*.5f)*11,144};
            if(k==i)star(c,p,hue,2.7f,1.08f);
            else Pen{c,mist}.point(p,.55f);
        }
    }
    char b[64];
    float sat=tk.fish_satiety(i);
    snprintf(b,sizeof b,"%d%%",int(lroundf(sat)));
    Ink health=sat<15?coral:sat<40?amber:hue;
    draw(c,79,170,"饱食度",14,pale,1);
    draw(c,151,169,b,27,sat<15?0xff8491:sat<40?0xffc288:white,0,0,86,.21f);
    Pen line{c,health};
    for(int j=0;j<=50;j++){
        P p{45+j*3.f,191};
        line.point(p,j/50.f<=sat*.01f?.83f:.20f);
    }
    star(c,{45+sat*1.5f,191},health,4,1.2f);
    snprintf(b,sizeof b,"平均饱食度 %d%%",int(lroundf(tk.sat_avg())));
    draw(c,73,215,b,13,pale,.25f,0,120);
    Pen{c,iris}.point({140,215},1.15f);
    snprintf(b,sizeof b,"鱼数 %d/%d",n,tank::Tank::MAX_FISH);
    draw(c,185,215,b,13,pale,.25f);
}
// Fine depth-separated strands of light, and bright fragments of reflected moonlight.
void swell(Canvas& c,float y,float t,float amp,float k){
    for(int j=0;j<7;j++){
        Pen pen{c,j<3?iris:j==5?foam:blue};
        auto path=[&](float u){
            float a=(u-.5f)*tau;
            return P{8+224*u,y+1.15f*(j-3)+amp*(.65f*rsin(1.35f*a+.4f*t+j*.41f)+.34f*rsin(a*2.2f-.6f*t-j*.14f))};
        };
        for(int i=0;i<154;i++){
            float u=i/154.f, fade=rsin(u*tau*.5f);
            float light=k*fade*(.34f+.66f*sq(rcos(6*u+.4f*t+j*.7f)));
            P p=path(u);
            if(j==2||j==5)pen.segment(p,path((i+1)/154.f),light*.69f);
            else pen.point(p,light*(.15f+.58f*seed(i*173+j)));
            if((i+j*17)%21==0)pen.point(p,light*.9f);
        }
    }
}
void moonlight(Canvas& c,P p,float r,float t,bool day){
    Ink tone=day?amber:moon;
    if(r==24)clearLight.paint(c,p.x,p.y,tone);
    else mixedLight.paint(c,p.x,p.y,tone);
    Pen rim{c,tone};
    if(day){
        for(int i=0;i<14;++i){
            float a=t*.09f+i*tau/14;
            rim.line(6,.98f,.11f,[&](float u){return p+P{rcos(a),rsin(a)}*(r+4+(i%2?5:8)*u);});
        }
    }
    // Both arcs meet at the two horns of the crescent.
    float a0=-.68f,half=1.076f;
    float d=.58f;
    P e{rcos(a0),rsin(a0)};
    float cut=sqrtf(1+d*d-2*d*rcos(half));
    float inner=atan2f(rsin(half),rcos(half)-d);
    const float inv=1.f/r;
    for(int y=-int(r);y<=r;y++)for(int x=-int(r);x<=r;x++){
        float q=sqrtf(x*x+y*y)*inv;
        if(q>=1)continue;
        if(!day && sq(x*inv-d*e.x)+sq(y*inv-d*e.y)<cut*cut)continue;
        gfx::add_px(c,lroundf(p.x)+x,lroundf(p.y)+y,gfx::rgb(0xffd59f),int((.065f+.27f*q*q*q*q)*255));
    }
    auto edge=[&](float v){float a=a0+half+(tau-2*half)*v;return p+P{rcos(a),rsin(a)}*r;};
    if(day)rim.line(82,1.45f,1.45f,[&](float v){return p+P{rcos(tau*v),rsin(tau*v)}*r;});
    else{
        rim.line(75,1.28f,1.58f,edge,.19f);
        rim.line(48,.94f,1.0f,[&](float v){float a=a0+inner+(tau-2*inner)*v;return p+e*(d*r)+P{rcos(a),rsin(a)}*(cut*r);});
    }
}
void cloud(Canvas& c,P p,float k){
    Pen edge{c,mist,k};
    // Contour and short trailing curls.
    static constexpr P caps[][4]={
        {{-32,10},{-53,5},{-41,-16},{-26,-9}},
        {{-26,-9},{-20,-35},{12,-36},{16,-13}},
        {{16,-13},{39,-21},{46,10},{24,10}},
        {{24,10},{14,7},{-12,13},{-32,10}}
    };
    // Occlude only the portion of the sun or moon behind the foreground cloud.
    struct Cut {
        float left[43],right[43];
        Cut(){
            for(int j=0;j<43;j++){left[j]=50;right[j]=-50;}
            for(auto& path:caps){
                P a=path[0];
                for(int i=1;i<=25;i++){
                    P b=bez(path[0],path[1],path[2],path[3],i/25.f);
                    for(int j=0;j<43;j++){
                        int y=j-31;
                        if((a.y>y)!=(b.y>y)){
                            float x=tank::lerp(a.x,b.x,(y-a.y)/(b.y-a.y));
                            left[j]=fminf(left[j],x);
                            right[j]=fmaxf(right[j],x);
                        }
                    }
                    a=b;
                }
            }
        }
    };
    static const Cut mask;
    for(int y=-31;y<=11;++y){
        float lo=mask.left[31+y],hi=mask.right[31+y];
        if(lo<hi)gfx::hline(c,int(roundf(p.x+lo)),int(roundf(p.x+hi)),int(p.y)+y,0,246);
    }
    auto arc=[&](P a,P b,P d,P e,float h,float v){
        edge.line(21,h,v,[&](float u){return p+bez(a,b,d,e,u);},.13f);
    };
    glow(c,p,55,24,blue,.15f);
    float strengths[5]={.24f,1,1.35f,.64f,.24f};
    for(int i=0;i<4;++i){
        auto& a=caps[i];
        arc(a[0],a[1],a[2],a[3],strengths[i],strengths[i+1]);
    }
    arc({-49,6},{-32,6},{-12,6},{-9,2},.03f,.61f);
    arc({-9,2},{-2,-8},{6,3},{5,4},.61f,.01f);
    arc({-30,-4},{-27,-12},{-19,-11},{-17,-5},.63f,.08f);
    arc({5,14},{17,14},{28,14},{46,13},.03f,.56f);
}
void sky(Canvas& c,const SystemInfo& s,float t){
    int code=s.wx_code;
    bool clear=code==0, mixed=code==1||code==2;
    P p{clear?120.f:94.f,clear?77.f:65.f};
    if(mixed||clear)moonlight(c,p,clear?24:20,t,s.wx_is_day);
    if(!clear){
        float shift=3.5f*rsin(t*.35f);
        cloud(c,{(mixed?140:120)+shift,mixed?87.f:75.f},1);
        Pen light{c,blue};
        if(code>=95){
            Pen flash{c,moon,.9f+.27f*rcos(4*t)};
            flash.segment({124,86},{114,98},1.3f);
            flash.segment({114,98},{123,97},1.3f);
            flash.segment({123,97},{115,109},1.3f);
        }else if(code>=51){
            bool flakes=(code>=71&&code<=77)||code==85||code==86;
            for(int i=0;i<14;i++){
                float u=unit(t*(flakes?.6f:2.3f)+seed(i+23));
                P drop{93+shift+54*seed(i+426)-u*5,87+u*21};
                if(flakes)star(c,drop,mist,1.85f,rsin(u*3.14f)*.82f);
                else light.segment(drop,drop+P{-1,4},.9f*rsin(3.14f*u));
            }
        }else if(code>=45)for(int j=0;j<3;j++){
            float x=120+rsin(t+j)*7;
            light.line(25,.2f,.85f,[&](float u){return P{x-30+60*u,92+j*5.f};});
        }
    }
    star(c,{62,69},iris,3,.81f+.18f*rsin(t));
    star(c,{173,49},mist,4,.8f+.2f*rcos(t));
    star(c,{186,81},iris,2.3f,.72f);
    swell(c,116,t,6,.91f);
    for(int i=0;i<23;i++){
        float u=i/23.f;
        P v{(mixed?98.f:120.f)+(seed(i+31)-.5f)*52*(1-u)+3*rsin(1.2f*t+i),115+u*18};
        Pen{c,i%4?mist:moon}.segment(v,v+P{1+8*seed(i+13)*(1-u),0},(.19f+.62f*sq(rcos(i+.94f*t)))*(1-u));
    }
}
void weather(Canvas& c,const SystemInfo& s,float t){
    if(!s.wx_ok){
        title(c,"天气",t);
        draw(c,120,95,s.net_connected?"正在获取天气":"未联网",19,white);
        swell(c,136,t,8,.9f);
        if(s.net_mode==0){
            draw(c,120,165,s.ap_name,15,pale);
            draw(c,120,189,"密码 12345678",14,pale);
            draw(c,120,213,"打开 192.168.4.1",14,pale);
        }else draw(c,120,181,"等待天气更新",14,pale);
        return;
    }
    char b[160];
    snprintf(b,sizeof b,"%s  ·  %s",s.city?s.city:"",s.wx_text?s.wx_text:"");
    title(c,b,t);sky(c,s,t);
    snprintf(b,sizeof b,"%d°",int(lroundf(s.wx_temp)));
    draw(c,119,156,b,43,white,.2f,-1,166,.26f);
    snprintf(b,sizeof b,"体感 %d°",int(lroundf(s.wx_feels)));
    draw(c,44,192,b,13,pale,0,0,68);
    snprintf(b,sizeof b,"湿度 %d%%",s.wx_humidity);
    draw(c,118,192,b,13,pale,0,0,72);
    snprintf(b,sizeof b,"%.0f km/h",double(s.wx_wind));
    draw(c,201,192,b,13,pale,0,0,55);
    Pen wind{c,blue};
    for(int i=0;i<2;i++){
        wind.line(10,.34f,1,[&](float u){return P{161+u*9,190+4.f*i};});
        wind.line(9,1,.45f,[&](float u){return P{170+1.65f*rsin(u*4),190+4.f*i+(i?1:-1)*1.65f*(1-rcos(u*4))};});
    }
    snprintf(b,sizeof b,"%d 分钟前更新",std::max(0,s.wx_age_min));
    draw(c,120,217,b,12,dim,.65f);
}
P polar(float radius,float a){return P{120+radius*rsin(a),119-radius*rcos(a)};}
void clockFace(Canvas& c,const SystemInfo& s,float t){
    char b[64];
    constexpr const char* days[]={"日","一","二","三","四","五","六"};
    float second=s.time_ok?(s.sec+s.subsecond):0;
    float hand=second*tau/60;
    dialLight.paint(c,120,105,{42,94,227});
    for(int i=0;i<60;i++){
        float a=i*tau/60;
        float trail=fmodf(second+60-i,60);
        Ink h=i%5?blue:mist;
        Pen pen{c,h};
        if(i%5==0)pen.segment(polar(96,a),polar(i%15==0?103:100,a),.87f);
        else pen.point(polar(98,a),.48f);
        pen.point(polar(98,a),.89f*expf(-trail*.13f));
        if(i%5==0)pen.point(polar(91,a),.27f);
    }
    if(s.time_ok){
        Pen{c,iris}.line(100,.02f,.46f,[&](float u){return polar(98,hand-(1-u)*1.25f);},.22f);
        Pen{c,mist}.line(65,.03f,.89f,[&](float u){return polar(98,hand-(1-u)*.55f);});
        star(c,polar(98,hand),moon,6,1.34f);
    }
    if(s.time_ok){
        // Split at the date separators so every calendar day is available.
        snprintf(b,sizeof b,"%04d.",s.year);
        int left=type::width(b,14,.8f);
        draw(c,99-left*.5f,60,b,14,pale,.8,0,148,.12f);
        snprintf(b,sizeof b,"%02d.%02d",s.mon,s.day);
        draw(c,101+type::width(b,14,.8f)*.5f,60,b,14,pale,.8,0,148,.12f);
        snprintf(b,sizeof b,"周%s",days[s.wday%7]);
        draw(c,167,61,b,14,pale,.8,0,148,.12f);
        snprintf(b,sizeof b,"%02d",s.hour);
        draw(c,81,103,b,48,white,-1,-1,69,.23f);
        snprintf(b,sizeof b,"%02d",s.min);
        draw(c,159,103,b,48,white,-1,-1,69,.23f);
        for(float y:{94.f,110.f})star(c,{120,y},mist,2.75f,.84f+.23f*rcos(t*3.14f));
    }else{
        draw(c,120,103,"-- : --",38,white);
        draw(c,120,60,"等待网络对时",14,pale);
    }
    struct Fade {
        float value[114];
        Fade(){for(int i=0;i<114;i++)value[i]=powf(rsin(i/114.f*tau*.5f),.65f);}
    };
    static const Fade fade;
    // A small drifting jellyfish below the digits, with two faint currents.
    for(int j=0;j<4;++j){
        Pen k{c,j%2?iris:blue};
        for(int i=0;i<114;i++){
            float u=i/114.f;
            float x=52+136*u;
            float strength=fade.value[i]*(.19f+.54f*seed(7*i+j))*sat(fabsf(x-120)/39.f);
            k.point({x,166+7*rsin(u*7+.42f*t+j*.45f)+j*2.5f},strength);
        }
    }
    medusa({c,{157,130,255},1.25f},{120+6*rcos(.53f*t),156+3*rsin(.92f*t)},.15f+.31f*rcos(.48f*t),t*1.93f,t,1.39f,.24f*rcos(.48f*t));
}
constexpr int startVol=99, endVol=211;
void battery(Canvas& c,const SystemInfo& s,float t){
    int n=std::clamp(s.bat_pct,0,100);
    Ink hue=!s.bat_present?mist:s.charging?foam:n<16?coral:n<36?amber:foam;
    title(c,!s.bat_present?"外接电源":s.charging?"充电中":"电池供电",t,hue);
    P center{120,102};const int r=55;float radius=r;
    Pen lit{c,hue};
    float level=s.bat_present? r-2*r*n/100.f:r;
    orbLight.paint(c,120,102,hue);
    auto wave=[&](float x,int j){
        return level+std::min(1.f,(radius-fabsf(level))/5)*(2.8f*rsin(x*.062f+t*1.05f+j*1.44f)+1.7f*rcos(x*.093f-t*1.22f-j));
    };
    // Reuse the radial profile and the Y part of the wave. The X phase
    // advances every frame. Compute the vertical exponential by recurrence.
    struct Sphere {
        float rim[3026],ys[111],yc[111];
        Sphere(){
            for(int i=0;i<=3025;i++){
                float rho=sqrtf(float(i))/55.f;
                rim[i]=rho*rho*rho*rho;
            }
            for(int i=0;i<111;i++){ys[i]=rsin(.09f*(i-55));yc[i]=rcos(.09f*(i-55));}
        }
    };
    const auto& sphere=model<Sphere>();
    const auto tint=gfx::rgb((hue.r<<16)|(hue.g<<8)|hue.b);
    // Direct RGB565 equivalent of add_px. Restore replicated low bits
    // before quantizing each layer, including the blue depth contribution.
    auto add=[](uint16_t& dst,uint16_t col,int alpha) __attribute__((always_inline)){
        int red=dst>>11,green=(dst>>5)&63,blue=dst&31;
        int sr=col>>11,sg=(col>>5)&63,sb=col&31;
        red+=((red>>2)+(((sr*8+(sr>>2))*alpha)>>8))>>3;
        green+=((green>>4)+(((sg*4+(sg>>4))*alpha)>>8))>>2;
        blue+=((blue>>2)+(((sb*8+(sb>>2))*alpha)>>8))>>3;
        dst=(std::min(31,red)<<11)|(std::min(63,green)<<5)|std::min(31,blue);
    };
    for(int x=-r;x<=r;x++){
        int h=int(sqrtf(float(r*r-x*x)));
        float water=wave(x,0);
        int start=std::max(-h,int(floorf(water))+1);
        float light=.25f*expf(-(start-water)*(5.f/r));
        float ca=rcos(.28f*x+t),sa=rsin(.28f*x+t);
        auto *px=c.px+120+x+240*(102-h);
        for(int y=-h;y<=h;y++,px+=240){
            float surf=sphere.rim[x*x+y*y];
            float k=.021f+.083f*surf*surf;
            if(y>=start){
                float flicker=ca*sphere.yc[y+55]-sa*sphere.ys[y+55];
                k+=light+.105f*surf+.06f+.022f*flicker;
                light*=.9131007163f;
                add(*px,tint,int(255*std::min(.65f,k)));
                add(*px,gfx::rgb(0x2852f9),int((39.f/r)*(y-water)));
            }else add(*px,gfx::rgb(0x579eff),int(255*k));
        }
    }
    for(int j=0;j<4;j++){
        Pen p{c,j==1?blue:hue};
        for(int i=-55;i<55;i++){
            float x=i,y=wave(x,j);
            if(x*x+y*y<r*r && n>0 && n<100 && s.bat_present)
                p.segment({120+x,102+y},{121+x,102+wave(x+1,j)},(j?.37f:1.17f)*(.81f+.19f*rsin(x*.34f+t)));
        }
    }
    for(int i=0;i<52;++i){
        float x=96*seed(i+93)-48, y=55-unit(seed(i+44)+t*(.038f+.032f*seed(181+i)))*110;
        if(x*x+y*y<2704 && y>wave(x,0))lit.point({120+x,102+y},.31f+.51f*seed(i+33));
    }
    auto circle=[&](float a,float rr){return center+P{rr*rcos(a),rr*rsin(a)};};
    Pen{c,blue}.line(230,.64f,.64f,[&](float u){return circle(tau*u,radius);},.15f);
    for(int j=0;j<2;++j)lit.line(56,.15f,1.02f,[&](float u){return circle(j*3.14159f+u*1.72f+1.42f,radius);});
    for(int j=0;j<3;++j)Pen{c,mist}.line(20,1.07f,.03f,[&](float u){return circle(3.67f+.19f*j+.47f*u,51-2.0f*j);});
    for(int i=0;i<110;i++){
        float a=i*tau/110+t*.17f;
        lit.point(circle(a,61+1.4f*rsin(a*4+t)),(.14f+.45f*seed(i+4))*sq(rcos(a-.24f*t)));
    }
    star(c,circle(5.57f,radius),mist,4,.94f);
    star(c,circle(2.26f,radius),hue,3.4f,.86f);
    char b[80];snprintf(b,sizeof b,"%d%%",n);
    // Keep moving highlights visible at the edges, away from the percentage.
    if(s.bat_present){
        float extent=type::width(b,34,0,0)*.5f;
        float dimming=48+140*sat(1-fabsf(level-2)*.044f);
        float horizontal[101];
        for(int x=0;x<101;x++)horizontal[x]=sat((extent+5-fabsf(x-50.f))*.1f);
        for(int y=85;y<=123;y++){
            float v=sat((20-fabsf(y-104.f))*(1.f/9));
            for(int x=0;x<101;x++)if(horizontal[x]>0)
                gfx::blend_px(c,70+x,y,0,int(v*horizontal[x]*dimming));
        }
    }
    draw(c,120,104,s.bat_present?b:"USB",34,white,0,0,94,.24f);
    if(s.bat_present)snprintf(b,sizeof b,"%.2f V",double(s.bat_v));
    else snprintf(b,sizeof b,"无电池");
    for(float i:{0.f,1.f,2.f}){
        P a[]={{43,174},{38,182},{43,182},{39,189}};
        lit.segment(a[int(i)],a[int(i)+1],1.15f);
    }
    draw(c,74,182,b,14,pale,.3f,0,57);
    Pen{c,iris}.point({116,182},.82f);
    for(int j=0;j<2;j++)Pen{c,mist}.line(12,1,1,[&](float u){
        float a=(u-.5f)*1.77f;
        return P{138+(5+j*4)*rsin(a),186-(5+j*4)*rcos(a)};
    });
    Pen{c,mist}.point({138,186},1.46f);
    if(s.net_mode==1 && s.net_connected)snprintf(b,sizeof b,"%d dBm",s.rssi);
    else snprintf(b,sizeof b,"%s",s.net_mode==0?"配网模式":"未联网");
    draw(c,182,182,b,14,pale,.15f,0,66);
    int vol=std::clamp(s.volume,0,100);
    snprintf(b,sizeof b,"音量 %d",vol);
    draw(c,54,215,b,14,pale,.45f);
    for(int i=startVol;i<=endVol;i++){
        bool active=(i-startVol)*100<=vol*(endVol-startVol);
        Pen{c,active?foam:mist}.point({float(i),215},active?.72f:.23f);
    }
    star(c,{startVol+vol*.01f*(endVol-startVol),215},foam,4,1.28f);
}
}
int status_btn_hit(int x,int y){return y>=47 && y<157 ? (x<120?-1:1):0;}
bool battery_volume_hit(int,int y){return y>=199 && y<240;}
uint8_t battery_volume_from_px(int x){return std::clamp(int(lroundf(100.f*(x-startVol)/(endVol-startVol))),0,100);}
void render_page(Canvas& c,PageId page,tank::Tank& tk,const SystemInfo& info,float t){
    if(page==PAGE_TANK){tk.render(c);return;}
    snow(c,t);
    switch(page){
        case PAGE_STATUS:status(c,tk,info,t);break;
        case PAGE_WEATHER:weather(c,info,t);break;
        case PAGE_CLOCK:clockFace(c,info,t);break;
        case PAGE_BATTERY:battery(c,info,t);break;
        default:break;
    }
}
} // namespace pages
