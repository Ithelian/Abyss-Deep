// Prism mode. All dimensions and velocities are in native LCD pixels and seconds.
#include "tank.h"
#include <math.h>
#include <initializer_list>
#include <string.h>
#ifdef ESP32
#include <esp_heap_caps.h>
#include <esp_timer.h>
#include <Arduino.h>
#undef sq
#pragma GCC optimize ("O3","no-math-errno","no-trapping-math")
#include <new>
#include <stdlib.h>
#endif

namespace tank {
#ifdef ESP32
unsigned waitUs=0,mergeUs=0;
#endif
namespace {
constexpr float tau=6.28318530718f;
inline float sq(float a){return a*a;}
inline float limit(float x,float a,float b){return fminf(b,fmaxf(x,a));}
inline float sat(float x){return limit(x,0,1);}
inline float lerp(float a,float b,float t){return a+(b-a)*t;}
inline float px(float col){return PAD_X+(col+.5f)*CELL_W;}
inline float py(float row){return PAD_Y+(row+.5f)*CELL_H;}
inline float col(float x){return (x-PAD_X)/CELL_W-.5f;}
inline float row(float y){return (y-PAD_Y)/CELL_H-.5f;}
struct P {
    float x,y;
    P operator+(P b)const{return {x+b.x,y+b.y};}
    P operator-(P b)const{return {x-b.x,y-b.y};}
    P operator*(float k)const{return {x*k,y*k};}
};
struct Ink { int r,g,b; };
constexpr Ink ice{114,190,255}, violet{133,82,255}, gold{255,196,102}, pink{255,117,190};

// A tiny additive light brush with a sub-pixel core. Restrict the halo to the
// immediate vicinity of each strand to keep the black field optically empty.
// Index the same quadratic halo and soft inner core as the Mac renderer.
// Compile into flash instead of rebuilding the kernel at each frame.
struct Brush {
    // Each tap packs the original weight and its pixel offset. Keep the
    // brightest first, so an all-zero RGB565 contribution ends the scan.
    uint32_t tap[256][32]{};
    constexpr Brush(){
        for(int phase=0;phase<256;phase++){
            int n=0;
            for(int i=0;i<36;i++){
                float dx=(i%6)-2-(phase%16)/16.f,dy=i/6-2-(phase/16)/16.f;
                float d=dx*dx+dy*dy;
                float halo=1-.112f*d, core=1-.65f*d;
                if(core<0)core=0;
                unsigned w=d>=8.9f?0:unsigned((core*core+.143f*halo*halo)*256+.5f);
                if(!w)continue;
                uint32_t entry=(w<<16)|((i/6)*gfx::W+i%6);
                int j=n++;
                while(j>0 && tap[phase][j-1]<entry){
                    tap[phase][j]=tap[phase][j-1]; --j;
                }
                tap[phase][j]=entry;
            }
        }
    }
};
constexpr Brush brush;
static constexpr float fleck[] = {0.000000f,0.068088f,-0.765900f,0.937232f,-0.725081f,0.770276f,-0.440905f,-0.568327f,0.984019f,-0.992422f,0.999108f,-0.711808f,-0.252566f,0.596950f,-0.541507f,0.849063f,-0.872549f,0.286329f,-0.243870f,0.151522f,0.632803f,-0.988162f,0.868099f,-0.899015f,0.610064f,0.404222f,-0.920177f,0.932512f,-0.966010f,0.829968f,0.052227f,-0.388390f,0.328478f,-0.728079f,0.948719f,-0.492208f,0.472893f,-0.361925f,-0.478061f,0.998751f,-0.961592f,0.976661f,-0.753923f,-0.224971f,0.809515f,-0.816435f,0.887603f,-0.919004f,0.152102f,0.156311f,-0.098481f,0.579770f,-0.991308f,0.674875f,-0.673191f,0.553468f,0.307098f,-0.967440f,0.999366f,-0.999823f,0.867574f,0.036697f,-0.656524f,0.651419f};
// Segment sampling positions do not depend on the pose.
struct Samples {
    float mid[16][16]{};
    float path[49][49]{};
    constexpr Samples(){
        for(int n=1;n<16;n++)for(int i=0;i<n;i++)mid[n][i]=(i+.5f)/n;
        for(int n=1;n<=48;n++)for(int i=0;i<=n;i++)path[n][i]=float(i)/n;
    }
};
constexpr Samples samples;
// On ESP32-S3 libm already uses the FPU sqrt0.s instruction.
inline float lengthRoot(float x){return sqrtf(x);}
// Short-arc reconstruction for drawing only. Reduce modulo pi/2 in three
// parts to keep the remainder precise. Large phases go through libm.
template<int shift> inline float trig(float a){
    if(!(fabsf(a)<2048.f))return shift?cosf(a):sinf(a);
    float x=fabsf(a);
    int q=int(x*.6366197723675814f+.5f);
    float n=float(q);
    float r=((x-n*1.5703125f)-n*.0004837512969970703125f)-n*7.549789954891882e-8f;
    float z=r*r;
    float p;
    if((q+shift)&1)p=1.f+z*(-.5f+z*(.0416666418f+z*(-.0013888397f+z*.0000247609f)));
    else p=r+r*z*(-.1666666664f+z*(.0083333315f+z*(-.000198409f+z*.0000027526f)));
    return (bool((q+shift)&2) != (!shift && a<0))?-p:p;
}
inline float rsin(float a){return trig<0>(a);}
inline float rcos(float a){return trig<1>(a);}

struct Pen {
    gfx::Canvas& canvas;
    Ink ink;
    float light=1;
    void point(P p,float power) {
        float k=power*light;
        if(k<.012f) return;
        // 1/16 pixel phases. Convert the tint once per splat, then blend
        // the small footprint using integer RGB565, including saturation.
        int fx=int(p.x*16.f+4096.5f)-4096,fy=int(p.y*16.f+4096.5f)-4096;
        int x0=(fx>>4)-2,y0=(fy>>4)-2;
        if(x0>=canvas.cx1 || y0>=canvas.cy1 || x0+6<=canvas.cx0 || y0+6<=canvas.cy0)return;
        if(canvas.touched){
            int left=(x0<0?0:x0)/8,right=(x0+5>=240?239:x0+5)/8;
            uint32_t mask=(1u<<left)|(1u<<right);
            canvas.touched[(y0<0?0:y0)/8]|=mask;
            canvas.touched[(y0+5>=240?239:y0+5)/8]|=mask;
        }
        const auto* taps=brush.tap[((fy&15)<<4)|(fx&15)];
        int red=int(k*ink.r*4+.5f),green=int(k*ink.g*8+.5f),blue=int(k*ink.b*4+.5f);
        int peak=red>green?red:green;
        peak=peak>blue?peak:blue;
        auto add=[=](uint16_t& dst,int w) __attribute__((always_inline)) {
            int r=(dst>>11)+((red*w+4096)>>13);
            int g=((dst>>5)&63)+((green*w+4096)>>13);
            int b=(dst&31)+((blue*w+4096)>>13);
            dst=uint16_t(((r>31?31:r)<<11)|((g>63?63:g)<<5)|(b>31?31:b));
        };
        if(x0>=canvas.cx0 && x0+6<=canvas.cx1 && y0>=canvas.cy0 && y0+6<=canvas.cy1){
            auto *dst=canvas.px+y0*gfx::W+x0;
            for(int i=0;i<32;++i){
                uint32_t tap=taps[i];
                int w=tap>>16;
                if(w*peak<4096)break;
                add(dst[tap&65535],w);
            }
        }else{
            for(int i=0;i<32;++i){
                uint32_t tap=taps[i];
                int w=tap>>16;
                if(w*peak<4096)break;
                int x=x0+(tap&65535)%gfx::W,y=y0+(tap&65535)/gfx::W;
                if(x>=canvas.cx0 && x<canvas.cx1 && y>=canvas.cy0 && y<canvas.cy1)
                    add(canvas.px[y*gfx::W+x],w);
            }
        }
    }
    void segment(P a,P b,float strength) {
        P d=b-a;
        float len=lengthRoot(d.x*d.x+d.y*d.y);
        int n=1+int(len*1.48f);
        if(n==1){point(a+d*.5f,.645f*strength*len);return;}
        float weight=.645f*strength*len/n;
        if(n<16){
            for(int i=0;i<n;i++)point(a+d*samples.mid[n][i],weight);
        }else for(int i=0;i<n;i++)point(a+d*((i+.5f)/n),weight);
    }
    template<class Path> void line(int n,float begin,float end,Path path,float grain=0) {
        P a=path(0);
        for(int i=1;i<=n;i++){
            float t=n<=48?samples.path[n][i]:float(i)/n;
            P b=path(t);
            float intensity=lerp(begin,end,t);
            // Bright flecks stay attached to the contour during a stroke.
            if(grain>0){

                intensity*=1+grain*fleck[i&63];
            }
            segment(a,b,intensity);
            a=b;
        }
    }
};
P bez(P a,P b,P c,P d,float t){
    float v=1-t;
    return a*(v*v*v)+b*(3*v*v*t)+c*(3*v*t*t)+d*(t*t*t);
}
// Local coordinates: nose along +x, wing span along y, dorsal lift along z.
// Distal fin rays lag the shoulder; a bank turns part of that lift into
// apparent span. Project both sides independently, including at turns.
void manta(Pen pen,P center,float heading,float bank,float cycle,float time,float size,float turn){
    float cs=rcos(heading),sn=rsin(heading);
    float cb=rcos(bank),sb=rsin(bank);
    auto screen=[&](float x,float y){
        return center+P{cs*x-sn*y,sn*x+cs*y}*size;
    };
    float shoulder=rsin(cycle-.35f),roll=bank+.15f*rsin(cycle-.45f);
    float rollC=rcos(roll),rollS=rsin(roll);
    auto wing=[&](P p){
        float f=fabsf(p.y)/27.f;
        float beat=cycle-1.55f*f+.048f*p.x;
        float lift=f*(2.9f+9.2f*rsin(beat))+1.1f*shoulder*f*f;
        float span=p.y*(1-.13f*sq(rsin(beat))*f);
        float y=span*rollC+lift*rollS;
        float z=lift*cb-span*sb;
        return screen(p.x+.255f*z-1.7f*f*f*rcos(beat),y);
    };
    pen.light*=.94f+.084f*rsin(time*1.88f);
    // Faint whip tail with a wave travelling to its tip, bending behind a turn.
    pen.line(31,.64f,.018f,[&](float u){
        float a=-turn*.48f*u;
        return screen(-15.7f-24*u*rcos(a),u*(1.1f+3.4f*rsin(cycle*.72f-u*3.6f))+20*u*rsin(a));
    },.26f);
    for(float side=-1;side<=1;side+=2){
        auto part=[&](P p){return wing({p.x,p.y*side});};
        auto curve=[&](P a,P b,P c,P d,int steps,float k0,float k1,float grain){
            pen.line(steps,k0,k1,[&](float u){return part(bez(a,b,c,d,u));},grain);
        };
        float k=side>0?1.02f:.84f;
        // Swept leading and trailing edges, narrowing into the caudal peduncle.
        curve({12.7f,4.0f},{13.6f,10.3f},{8.4f,23.7f},{-4.8f,26.8f},36,1.11f*k,.91f*k,.46f);
        curve({-4.8f,26.8f},{-7.1f,26.2f},{-8.4f,11.6f},{-13.1f,5.1f},30,.96f*k,.65f*k,.49f);
        curve({-13.1f,5.1f},{-14.7f,3.1f},{-18.7f,.8f},{-15.7f,0},9,.85f,1.07f,.17f);
        // Short curled cephalic lobes.
        curve({12.7f,4},{14.5f,4.9f},{18.7f,5.7f},{19.5f,3.8f},10,.89f,1.1f,.15f);
        curve({19.5f,3.8f},{15.6f,4.4f},{14.3f,1.2f},{14.1f,0},10,.92f,.66f,0);
        curve({9.8f,5.4f},{7.4f,3.9f},{4.2f,2.7f},{-10.2f,1.1f},18,.27f,.018f,.14f);
        curve({11.1f,6.4f},{10.2f,10.6f},{5.2f,20.4f},{-4.8f,26.8f},20,.11f,.025f,0);
        pen.point(part({12.6f,4.85f}),1.53f);
        pen.point(part({-4.8f,26.8f}),.46f);
        pen.point(part({-13.f,5.2f}),.41f);
    }
}

// The local vertical is the swimming axis. Positive z faces the viewer.
// Rotation precedes perspective so near and far edges of a bell separate.
struct Volume {
    P center;
    float k,c,s,h,v;
    Volume(P p,float scale,float tilt,float elevation):
        center(p),k(scale),c(rcos(tilt)),s(rsin(tilt)),h(rcos(elevation)),v(rsin(elevation)){}
    P operator()(float x,float y,float z)const{
        float y1=y*h+z*v, z1=z*h-y*v;
        return center+P{x*c-y1*s,x*s+y1*c}*(k*155/(155-z1));
    }
    P orbit(float r,float a,float y)const{return (*this)(r*rcos(a),y,r*rsin(a));}
};

// A long refill with a short power stroke. Drive both the rim and jet from
// one phase so bell, drift and the delayed wake stay locked at any frame rate.
float squeeze(float phase){return .5f+.5f*cosf(phase-.37f*(1-cosf(phase)));}
float squeezeDraw(float phase){
    return .5f+.5f*rcos(phase-.37f*(1-rcos(phase)));
}
void medusa(Pen pen,P center,float tilt,float phase,float t,float size,float wake){
    float pulse=squeezeDraw(phase+.43f), rim=squeezeDraw(phase+.12f);
    float width=13.4f-5.2f*rim, height=12.0f+6.6f*pulse;
    float lip=5.6f+1.2f*rim;
    float twist=.34f*rsin(.73f*t);
    Volume q(center,size,tilt,.21f+.21f*rsin(.91f*t)+.09f*(1-rim));
    pen.light*=.93f+.09f*pulse;
    auto bell=[&](float a,float u){
        float r=width*rsin(1.5708f*u)*(1-.31f*(1-u*u)*(1-.78f*pulse));
        return q.orbit(r,a,lip-height*rcos(1.5708f*u)+.45f*rcos(8*(a-twist))*u*u);
    };
    struct Jet {float lag,r,s,c,wave;};
    Jet jet[27];
    for(int j=0;j<=26;j++){
        float u=samples.path[26][j],lag=phase+.12f-2.95f*u;
        jet[j]={lag,(13.4f-5.2f*squeezeDraw(lag))*(.96f-.32f*u),rsin(lag),rcos(lag),2*rsin(t*1.52f-u*3)};
    }
    for(int i=0;i<5;i++){
        float a=(i+.4f)*tau/5+twist;
        float length=21+4*rsin(4.2f*i+1);
        float ca=rcos(a),sa=rsin(a),power=.67f+.17f*sa;
        P prev{};
        for(int j=0;j<=26;j++){
            float u=samples.path[26][j];const Jet& h=jet[j];
            float x=h.r*ca+(tilt-wake)*length*u*u+u*(2.3f*rsin(h.lag+i*.63f)+h.wave);
            P p=q(x,lip+u*(length-1.8f*h.s),h.r*sa+u*2*h.c);
            if(j)pen.segment(prev,p,lerp(power,.013f,u)*(1+.23f*fleck[j]));
            prev=p;
        }
    }
    pen.line(26,.25f,.21f,[&](float u){return bell((1+u)*tau*.5f,1);});
    for(int i=0;i<5;i++){
        bool edge=i==0||i==4;
        float a=i*tau/8+(edge?0:twist);
        float k=edge?1.10f:i==2?.31f:.56f;
        pen.line(22,k*.47f,k,[&](float u){return bell(a,u);},.23f);
    }
    pen.line(32,.63f,.56f,[&](float u){return bell(u*tau*.5f,1);},.19f);
    for(int i=0;i<4;i++)pen.point(bell((i+.5f)*tau/8,1),.52f);
}
// Model coordinates are longitudinal, ventral and transverse. The camera is
// fixed at the origin looking down -Z. X always increases during a passage.
struct V3 {
    float x,y,z;
    V3 operator+(V3 b)const{return {x+b.x,y+b.y,z+b.z};}
    V3 operator-(V3 b)const{return {x-b.x,y-b.y,z-b.z};}
    V3 operator*(float k)const{return {x*k,y*k,z*k};}
};
V3 spline(V3 a,V3 b,V3 c,V3 d,float u){
    float v=1-u;
    return a*(v*v*v)+b*(3*v*v*u)+c*(3*v*u*u)+d*(u*u*u);
}
struct WhalePose {
    V3 origin,forward,down,nearSide;
    float phase,drive,light;
    static constexpr float focal=348.f;
    WhalePose(float u,float age,float start,float lane,float slope){
        float p=2*u-1;
        // A gentle arc through depth. At the closest point 89 model units
        // project to about 200 pixels. Heading follows the path tangent.
        float distance=155+35*p*p;
        float arc=lane<100?12:-10;
        // Routine swimming: Gough et al. 2021, 0.18 Hz. Ease into a short glide.
        phase=start+tau*.18f*age+.055f*sinf(.55f*age);
        drive=1-.62f*expf(-sq((u-.54f)/.106f));
        float screen=213*p+7;
        float dx=(213*distance+screen*70*p)/focal;
        origin={screen*distance/focal,(lane-120+arc*p*p+slope*p)*distance/focal+.34f*drive*sinf(phase-.24f),-distance};
        float yaw=atan2f(-70*p,dx);
        float pitch=atan2f((2*arc*p+slope)*distance/focal,dx)+.014f*drive*cosf(phase-.3f);
        float roll=.33f+.17f*cosf(tau*(u-.52f))+.035f*sinf(.48f*age);
        float cy=cosf(yaw),sy=sinf(yaw),cp=cosf(pitch),sp=sinf(pitch);
        forward={cy*cp,sp,sy*cp};
        V3 belly{-cy*sp,cp,-sy*sp}, flank{-sy,0,cy};
        down=belly*cosf(roll)-flank*sinf(roll);
        nearSide=belly*sinf(roll)+flank*cosf(roll);
        light=.98f-.34f*p*p;
    }
    P project(V3 v)const{
        V3 world=origin+forward*v.x+down*v.y+nearSide*v.z;
        return P{120,120}+P{world.x,world.y}*(focal/-world.z);
    }
    // The torso stays quiet while the wave builds toward the peduncle.
    template<bool fast=false> V3 flex(V3 v)const{
        if(v.x>=5)return v;
        float a=sat((5-v.x)/42);
        float bend=phase-1.8f*a;
        v.y+=drive*7.35f*a*a*(.46f+.54f*a)*(fast?rsin(bend):sinf(bend));
        v.x+=drive*drive*1.16f*a*a*a*sq(fast?rsin(bend-.24f):sinf(bend-.24f));
        return v;
    }
    V3 fluke(float aft,float span,float camber=0.f)const{
        float beat=phase-1.8f, pitch=drive*(-.35f*cosf(beat)+.14f*sinf(beat));
        float tip=fabsf(span)/10.6f;
        float twist=pitch*(1-.32f*tip);
        return flex({-37,0,0})+V3{-aft*cosf(twist),aft*sinf(twist)+camber+tip*tip*(.53f-.92f*drive*cosf(beat)),span};
    }
};
// Cubic loft of elliptical sections. The coordinates are x, center height,
// vertical radius, and half breadth. Dense sections round the rostrum.
struct Station { float x,y,h,w; };
Station hull(float x){
    constexpr Station keys[]={
        {-37,0,1.05f,1.2f},{-32,-.1f,1.85f,1.5f},{-24,-.43f,3.16f,2.65f},
        {-15,-.71f,4.92f,4.47f},{-5,-.8f,6.52f,5.9f},{7,-.73f,7.57f,6.85f},
        {17,-.88f,7.68f,6.98f},{25,-1.21f,6.72f,6.39f},{33,-1.6f,5.08f,5.74f},
        {39,-1.89f,3.78f,4.9f},{43,-2.0f,2.5f,3.71f},{44.6f,-2.0f,1.23f,2.12f},{45,-2,0,0}
    };
    constexpr int last=sizeof(keys)/sizeof(keys[0])-1;
    int i=0;
    while(i<last-1 && x>keys[i+1].x)i++;
    auto a=keys[i?i-1:0],b=keys[i],c=keys[i+1],d=keys[i+1<last?i+2:last];
    float step=c.x-b.x,t=sat((x-b.x)/step);
    auto interp=[&](float l,float m,float n,float r){
        return lerp(m,n,t*t*(3-2*t))+t*(1-t)*step*((1-t)*(n-l)/(c.x-a.x)-t*(r-m)/(d.x-b.x));
    };
    return {x,interp(a.y,b.y,c.y,d.y),interp(a.h,b.h,c.h,d.h),interp(a.w,b.w,c.w,d.w)};
}

// The model is immutable. Only the pose, illumination and projection vary.
// Store lookup data in external RAM when available; no per-frame allocations.
template<class T> const T& model(){
#ifdef ESP32
    static const T* const ptr=[](){
        void* p=heap_caps_malloc(sizeof(T),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
        if(!p)p=heap_caps_malloc(sizeof(T),MALLOC_CAP_8BIT);
        if(!p)abort();
        return new(p) T;
    }();
    return *ptr;
#else
    static const T obj;
    return obj;
#endif
}
struct Reef {
    struct Grain { P p; float k; } dust[85];
    struct Vane {float u,v,w,tip;} vane[46];
    Reef(){
        for(int i=0;i<85;i++){
            float r=fmodf(.618034f*i+.1f,1.f);
            float x=239-80*r,y=237-(x-163)*.046f+3.65f*sinf(i*8.354f)+1.38f*cosf(i*1.32f);
            dust[i]={{x,y},.36f*(1-r*r)*(.72f+.27f*sinf(3.7f*i))};
        }
        int j=0;
        for(int n=9;n<=14;n+=5)for(int i=0;i<n;i++)for(int side=-1;side<=1;side+=2){
            float v=(i+.5f)/n,u=.18f+.79f*v+.014f*side;
            float w=(n==9?34.f:59.f)*(.068f+.136f*powf(sinf(v*tau*.5f),.62f));
            w*=1+.083f*sinf(2.61f*i+side)+.09f*side;
            vane[j++]={u,v,w,.14f+.48f*sq(sinf(i*2.6f+side*.75f))};
        }
    }
};
struct Body {
    struct Fin {
        float length,chord,x,y,z;
        static Fin node(float v,float sign){
            // Smooth, tapered blue-whale flipper. Span ~13% of 89.1-unit body.
            float w=1.98f*sqrtf(sat(1-v*v))*(1-.60f*v);
            return {v*11.65f,sign*w,-.32f*v*v,.61f*sinf(v*tau*.5f),.28f*v*v};
        }
    } edge[2][41], vein[30], speck[8];
    Station ring[49];
    float flick[49];
    V3 jaw[31],pleat[5][33],star[62],brow[7],eye;
    static V3 skin(float x,float a){
        auto h=hull(x);
        return {x,h.y+h.h*sinf(a),h.w*cosf(a)};
    }
    Body(){
        for(int i=0;i<=40;i++){
            edge[0][i]=Fin::node(float(i)/40,-1);
            edge[1][i]=Fin::node(float(i)/40,1);
        }
        for(int i=0;i<=29;i++)vein[i]=Fin::node(.04f+.94f*(float(i)/29),.46f);
        for(int i=1;i<9;i++)speck[i-1]=Fin::node(i*.108f,-1);
        for(int i=0;i<=48;i++){
            ring[i]=hull(i<=40?-37+2.f*i:45-2*sq((48-i)/8.f));
            flick[i]=.94f+.085f*sinf(i*2.51f);
        }
        for(int i=0;i<=30;i++){
            float v=float(i)/30;
            jaw[i]=skin(23.5f+21.44f*v,.29f+.19f*v-.18f*sinf(v*3.14f));
        }
        for(int i=0;i<5;i++)for(int j=0;j<=32;j++){
            float v=float(j)/32;
            pleat[i][j]=skin(10+v*(33-i*.82f),.55f+.135f*i+.11f*cosf(v*5));
        }
        for(int i=0;i<62;i++){
            float f=(i+.5f)/62,x=lerp(-30,39,f);
            float a=-.56f+.55f*sinf(i*42.145f)+.11f*sinf(4.3f*i);
            star[i]=(x>17 && a>-.30f)?V3{100,0,0}:skin(x,a);
        }
        for(int i=0;i<7;i++)brow[i]=skin(31+2.05f*i,-.75f+.065f*cosf(3*i));
        eye=skin(20.2f,.005f);
    }
};

void whale(gfx::Canvas& canvas,float u,float age,float start,float lane,float slope,int count){
    WhalePose q(u,age,start,lane,slope);
    float intensity=q.light*(count>4?.73f:1.f), phase=q.phase;
    Pen blue{canvas,{111,188,255},intensity}, pearl{canvas,{169,218,255},intensity};
    Pen deep{canvas,{60,125,239},intensity}, aqua{canvas,{83,220,251},intensity};
    const auto& body=model<Body>();
    auto curve=[&](Pen pen,V3 a,V3 b,V3 c,V3 d,float from,float to,int n=26){
        pen.line(n,from,to,[&](float r){return q.project(spline(a,b,c,d,r));},.14f);
    };
    // Right pectoral only. The far (left) fin would show through the luminous outline.
    auto rightPectoral=[&](){
        constexpr float f=1.f;
        float trim=.44f*rsin(.41f*age+.5f)+.075f*rsin(phase-.43f);
        float dip=.37f+.22f*trim;
        V3 root{15.7f,2.45f,6.15f*f};
        V3 along{-.72f,.694f*rsin(dip),.694f*f*rcos(dip)};
        V3 chord{.31f,.94f,-.06f*f};
        auto fin=[&](const Body::Fin& node){
            return q.project(root+along*node.length+chord*node.chord+V3{node.x,node.y,f*node.z});
        };
        auto outline=[&](Pen line,const Body::Fin* shape,int n,float lo,float hi,float grain){
            P a=fin(shape[0]);
            for(int j=1;j<=n;j++){
                P b=fin(shape[j]);
                line.segment(a,b,lerp(lo,hi,samples.path[n][j])*(1+grain*fleck[j]));
                a=b;
            }
        };
        for(int k=0;k<2;k++){
            Pen line=k?pearl:blue;
            outline(line,body.edge[k],40,.37f,1.f,.16f);
        }
        outline(deep,body.vein,29,.025f,.22f,0);
        for(auto& node:body.speck)pearl.point(fin(node),.48f);
    };
    // Project 49 elliptical rings. The two silhouette generators are the
    // extrema normal to each projected spine segment, including bank.
    P upper{},lower{},backA{},backB{};
    for(int i=0;i<=48;i++){
        Station h=body.ring[i];
        float x=h.x;
        V3 axis=q.flex<true>({x,h.y,0});
        P center=q.project(axis);
        P tangent=q.project(q.flex<true>({x+.1f,h.y,0}))-center;
        P a=q.project(axis+V3{0,h.h,0})-center;
        P b=q.project(axis+V3{0,0,h.w})-center;
        float r=atan2f(tangent.x*a.y-tangent.y*a.x,tangent.x*b.y-tangent.y*b.x);
        auto section=[&](float angle){return q.project(axis+V3{0,h.h*rsin(angle),h.w*rcos(angle)});};
        P top=section(r+tau*.5f),bottom=section(r);
        if(i==6)backA=top;
        if(i==9)backB=top;
        if(i){
            float flick=body.flick[i];
            blue.segment(upper,top,(i>6&&i<=9?.035f:1.02f)*flick);
            pearl.segment(lower,bottom,(i<17?.59f:i>19&&i<26?.31f:.79f)*flick);
        }
        upper=top;lower=bottom;
    }
    auto dorsal=[&](float x,float y){return q.project(q.flex<true>({x,y,0}));};
    P peak=dorsal(-23.5f,-5.17f);
    P d0=dorsal(-22.1f,-3.85f),d1=dorsal(-22.4f,-4.37f);
    P d2=dorsal(-21.75f,-5.17f),d3=dorsal(-20.25f,-4.69f);
    blue.line(14,.77f,1,[&](float v){return bez(backA,d0,d1,peak,v);});
    blue.line(16,1,.97f,[&](float v){return bez(peak,d2,d3,backB,v);});
    // Both blades use the same attachment. Heave and pitch are in quadrature,
    // allowing the flukes to feather through the top and bottom of a stroke.
    V3 base=q.flex<true>({-37,0,0});
    auto fluke=[&](float aft,float span,float camber=0.f){return q.fluke(aft,span,camber);};
    for(int side=-1;side<=1;side+=2){
        float f=side;
        V3 root=fluke(0,.73f*f,.78f*f), tip=fluke(10.25f,10.6f*f), notch=fluke(7.1f,0);
        Pen edge=side>0?pearl:blue;
        curve(edge,root,fluke(1.9f,4.9f*f,-.53f),fluke(5.9f,9.6f*f,-.5f),tip,.69f,.98f);
        curve(edge,tip,fluke(8.1f,7.1f*f),fluke(8.7f,1.4f*f,.2f),notch,.96f,.59f);
        curve(deep,base,fluke(4,3*f),fluke(5,7*f),tip,.11f,.39f);
    }
    // Lower jaw, throat pleats and eye stay attached to the rotating skin.
    auto stroke=[&](Pen pen,const V3* nodes,int n,float from,float to){
        P a=q.project(nodes[0]);
        for(int i=1;i<=n;i++){
            P b=q.project(nodes[i]);
            pen.segment(a,b,lerp(from,to,samples.path[n][i]));
            a=b;
        }
    };
    stroke(pearl,body.jaw,30,.41f,.92f);
    for(auto& line:body.pleat)stroke(blue,line,32,.042f,.36f);
    for(int i=0;i<62;i++){
        V3 v=body.star[i];
        if(v.x>45)continue;
        float k=.18f+.27f*sq(rcos(.87f*age+3.3f*i))+(i%7==0?.94f:.14f);
        (i%4?pearl:aqua).point(q.project(q.flex<true>(v)),k);
    }
    for(auto v:body.brow)blue.point(q.project(v),.76f);
    P eye=q.project(body.eye);
    pearl.point(eye,1.76f);blue.point(eye+P{1,0},.83f);
    rightPectoral();
}

struct Pose {
    P origin;
    float size,c,s;
    Pose(P p,float k,float angle):origin(p),size(k),c(rcos(angle)),s(rsin(angle)){}
    P operator()(float x,float y)const{return origin+P{x*c-y*s,x*s+y*c}*size;}
};
constexpr Ink teal{84,223,246};
void ctenophore(gfx::Canvas& canvas,Pose q,float phase,float t){
    Pen shell{canvas,{83,184,228}}, cyan{canvas,teal}, purple{canvas,{147,79,255}};
    // Meridian projection from an eight-ribbed, slightly tilted translucent body.
    auto sphere=[&](float a,float v){
        float radius=13.7f*rsin(v)*(1+.18f*rcos(v))*(1+.042f*rsin(phase-2*v));
        return q(radius*rcos(a),-19.f*rcos(v)+radius*.25f*rsin(a));
    };
    for(int j=0;j<2;j++){
        shell.line(43,.68f,.77f,[&](float u){return sphere(j*tau/2,u*tau/2);},.19f);
        shell.line(26,.58f,.012f,[&](float u){
            float h=j?1.f:-1.f;
            return q(h*(5.8f+3.f*rsin(4*u+phase)*u-2.3f*u)+4*u*rsin(t-u*5),14+u*21);
        });
    }
    // The eight comb rows share radii and heights at each latitude.
    P lat[41];
    for(int j=0;j<41;j++){
        float u=j<26?samples.path[25][j]:(j-26+.5f)/15.f;
        float v=.24f+2.65f*u;
        lat[j]={13.7f*rsin(v)*(1+.18f*rcos(v))*(1+.042f*rsin(phase-2*v)),rcos(v)};
    }
    for(int i=0;i<8;i++){
        float a=i*tau/8+t*.35f;
        float front=sat(.5f+.5f*rsin(a));
        float depth=.115f+.96f*front*front;
        float sa=rsin(a),ca=rcos(a),sb=rsin(a+.096f),cb=rcos(a+.096f);
        auto path=[&](int j){return q(lat[j].x*ca,-19.f*lat[j].y+lat[j].x*.25f*sa);};
        P prev=path(0);
        for(int j=1;j<=25;j++){
            P p=path(j);
            shell.segment(prev,p,lerp(.29f*depth,.35f*depth,samples.path[25][j]));
            prev=p;
        }
        for(int j=0;j<15;j++){
            float u=(j+.5f)/15.f;
            float ripple=phase*2-11*u+.58f*i;
            float e=.50f+1.63f*sq(.5f+.5f*rcos(ripple));
            float k=.5f+.5f*rcos(phase-7.7f*u+1.5f*i);
            P pos=path(j+26);
            cyan.point(pos,depth*e*k);
            purple.point(pos,depth*e*(1-k));
            if(front>.60f) {
                P side=q(lat[j+26].x*cb,-19.f*lat[j+26].y+lat[j+26].x*.25f*sb);
                cyan.segment(pos,side,depth*e*.51f*k);
                purple.segment(pos,side,depth*e*.52f*(1-k));
            }
        }
    }
    shell.line(22,.28f,.3f,[&](float u){return q(1.55f*rsin(tau*u),8.5f*rcos(tau*u)-1);});
    cyan.point(q(0,-17.5f),.82f);
}
// Radial canals lie on a shallow dome. A changing viewing angle reveals
// their branches individually and then foreshortens them into a thin rim.
void firework(gfx::Canvas &c,P center,float tilt,float phase,float t,float size,int first=0,int endRay=16){
    float beat=squeezeDraw(phase), r=19-3*beat;
    float spin=.27f*t+.15f*rsin(phase);
    Volume q(center,size,tilt+.13f*rsin(.63f*t),.83f+.52f*rcos(.68f*t+.63f));
    Pen rim{c,{151,104,255}},vein{c,{255,137,161}},tip{c,{255,199,99}};
    auto disk=[&](float a,float u){
        return q.orbit(r*u,a,(-6-3*beat)*lengthRoot(fmaxf(0,1-u*u))+3+.36f*rcos(32*(a-spin))*u*u);
    };
    for(int i=first;i<endRay;i++){
        float a=spin+i*tau/16, depth=.67f+.32f*rsin(a);
        float length=7+6*sq(rsin(1.2f*i));
        P rays[14];
        for(int j=0;j<=13;j++){
            float u=samples.path[13][j];
            float lag=phase-1.84f*u;
            rays[j]={r+u*(8.3f-3.4f*rcos(lag)+1.25f*rsin(i*4+lag+u*4)),rsin(t*1.21f-u*3+i)};
        }
        for(int side=-1;side<=1;side+=2){
            float end=a+side*tau/64;
            float strength=depth*(1.28f+.38f*rcos(i*2.4f-phase));
            P p=q.orbit(r,end,3.36f);
            for(int j=1;j<=13;j++){
                float u=samples.path[13][j];
                P next=q.orbit(rays[j].x,end+.10f*u*rays[j].y,3.36f+u*length);
                rim.segment(p,next,lerp(.69f*depth,.03f,u)*(1+.2f*fleck[j]));
                p=next;
            }
            tip.point(disk(end,1),strength*1.35f);
            float flash=.5f+.5f*rcos(phase*2-a*3);
            tip.point(disk(a+side*tau/64*sq(flash),.56f+.44f*flash),.62f*depth*flash);
            vein.line(8,.65f*depth,.82f*depth,[&](float u){
                return disk(a+side*tau/64*u*u,.56f+.44f*u);
            });
        }
        vein.line(9,.31f,.63f*depth,[&](float u){
            return disk(a+.036f*rsin(u*tau*.5f),.17f+.39f*u);
        });
        tip.point(disk(a,.56f),depth*.7f);
        rim.line(9,.72f*depth,.72f*depth,[&](float u){return disk(a+tau/16*u,1);});
    }
    if(first==0)tip.line(42,.71f,.74f,[&](float u){
        float a=u*tau;
        return disk(spin+a,.122f+.041f*rcos(a*4));
    });
}

// Each oral arm is a strip in space. Its two sides cross in projection
// when the strip turns edge on. Its base follows the bell before the tip.
void phantom(gfx::Canvas &c,P center,float tilt,float phase,float t,float size,float wake){
    float pulse=squeezeDraw(phase),edge=squeezeDraw(phase-.52f);
    Volume q(center,size,tilt,.19f+.23f*rsin(.78f*t+.3f));
    Pen rose{c,{255,108,167}}, plum{c,{169,86,234}}, pearlEdge{c,{255,174,211}};
    float radius=17-4.2f*edge, height=13+5*pulse, twist=.55f*rsin(.68f*t);
    auto dome=[&](float a,float u){
        float r=radius*rsin(u*tau/4)*(1-.064f*edge*sq(u));
        return q.orbit(r,a,5-height*rcos(u*tau/4)+.97f*sq(u)*rcos(12*(a-twist)));
    };
    struct Width {
        float w[47];
        Width(){
            for(int j=0;j<=46;j++){
                float u=samples.path[46][j];
                w[j]=(1-.95f*powf(u,3.4f))*(3.0f+1.11f*rsin(3.6f*u));
            }
        }
    };
    static const Width width;
    struct Strip {float r,wave,travel;};
    Strip cache[47];
    for(int j=0;j<=46;j++){
        float u=samples.path[46][j];
        cache[j]={6.4f+u*11+2*rsin(4*u)*squeezeDraw(phase-3*u),rsin(phase-7*u),rsin(phase-3*u)};
    }
    for(int i=0;i<4;i++){
        float a=tau*i/4+.36f+twist, d=.65f+.31f*rsin(a);
        float len=48+6*rcos(i*4.8f+.8f);
        P prev[5];
        for(int j=0;j<=46;j++){
            float u=samples.path[46][j];
            float bend=phase-5.7f*u+i*1.7f;
            float az=a+.32f*u*rsin(bend-t*.4f)-.63f*u;
            float w=width.w[j];
            float roll=az+u*6.2f-.88f*t+.51f*rsin(bend);
            float r=cache[j].r;
            float x=r*rcos(az)+(tilt-wake)*len*u*u+u*(5.6f*rsin(bend)+3*cache[j].wave);
            float z=r*rsin(az)+4*u*rcos(bend+i);
            float y=2+u*len+u*(2.56f*rcos(bend)-3.4f*cache[j].travel);
            float co=rcos(roll),si=rsin(roll),sb=rsin(bend);
            float grain=1+.10f*fleck[j];
            for(int k=-2;k<=2;k++){
                float side=k*.5f;
                P p=q(x+side*w*co,y+.65f*side*sb,z+side*w*si);
                if(j){
                    bool hem=abs(k)==2;
                    float light=lerp(d*(hem?1.06f:.27f),d*(hem?.41f:.093f),u);
                    (k==2?rose:plum).segment(prev[k+2],p,light*grain);
                }
                prev[k+2]=p;
            }
        }
    }
    P bellSamples[19];
    for(int j=0;j<=18;j++){
        float u=samples.path[18][j];
        bellSamples[j]={radius*rsin(u*tau/4)*(1-.064f*edge*sq(u)),rcos(u*tau/4)};
    }
    for(int i=0;i<12;i++){
        float a=i*tau/12+twist, d=.62f+.30f*rsin(a+.26f);
        float bend=rcos(12*(a-twist)),ca=rcos(a),sa=rsin(a);
        P before{};
        for(int j=0;j<=18;j++){
            float u=samples.path[18][j];
            P p=q(bellSamples[j].x*ca,5-height*bellSamples[j].y+.97f*sq(u)*bend,bellSamples[j].x*sa);
            if(j)plum.segment(before,p,lerp(.06f,.39f*d,u));
            before=p;
        }
        rose.line(12,d,d,[&](float u){return dome(a+u*tau/12,1);},.13f);
        rose.line(10,.32f*d,.29f*d,[&](float u){return dome(a+u*tau/12,.88f);});
    }
    for(int side=0;side<2;side++){
        pearlEdge.line(28,.51f,.82f,[&](float u){return dome(side*tau/2,u);},.13f);
    }
}

// The body turns continuously around the vertical. Fins, eyes and all
// eight arms share that rotation, while the mantle stays rounded.
void flapjack(gfx::Canvas &c,P center,float tilt,float phase,float t,float size){
    float beat=squeezeDraw(phase);
    float spin=1.66f*rsin(t*.54f+.04f);
    const auto beatAngle=sin(phase);
    Volume q(center,size,tilt,.34f+.42f*rsin(t*.69f+.25f));
    Pen salmon{c,{255,120,93}}, amber{c,{255,185,112}}, red{c,{224,77,107}};
    auto head=[&](float a,float u){
        return q.orbit((11.7f-.9f*beat)*rsin(u*1.74f),a,1.3f-(11.2f+beat*2.4f)*rcos(u*1.74f));
    };
    for(int i=0;i<8;i++){
        float a=tau*i/8+spin;
        auto arm=[&](float angle,float u){
            float lag=phase-2.15f*u+.53f*rcos(angle*3-spin);
            float pulse=squeezeDraw(lag),spread=22.4f-8.1f*pulse;
            float scallop=sq(rsin((angle-spin)*4));
            float r=lerp((11.7f-.9f*beat)*rsin(1.74f),spread,u)-u*u*(1.65f*scallop);
            float y=1.3f-(11.2f+beat*2.4f)*rcos(1.74f)+u*(3.5f+6*pulse)+u*u*(1.7f*rcos(angle*3-spin+phase)-2.25f*scallop);
            return q.orbit(r,angle+.10f*u*beatAngle,y);
        };
        float d=.57f+.42f*rsin(a+.37f);
        red.line(12,d*.25f,d*.29f,[&](float u){return arm(a+tau*u/8,.78f);});
        for(int m=1;m<=4;m++) amber.point(arm(a,.39f+.13f*m),d*.51f);
        salmon.line(14,d,d,[&](float u){return arm(a+tau*u/8,1);},.14f);
        amber.line(12,.17f,.64f*(.58f+.4f*rsin(a)),[&](float u){return arm(a,u);});
        red.line(12,.045f,.19f,[&](float u){return head(a,u);});
        P tip=arm(a,1);
        P out=(arm(a,.99f)-arm(a,.80f))*.94f;
        P hook=tip+out+P{size*rcos(a),-1.6f*size};
        amber.line(8,.78f*d,.33f*d,[&](float u){
            return bez(tip,tip+out,hook+P{size*1.4f*rcos(a),size},hook,u);
        });
    }
    for(int j=0;j<2;j++){
        float a=j*tau/2+spin;
        float flap=rsin(phase*2+.21f*j);
        auto fin=[&](float u){
            float f=rsin(tau*.5f*u);
            float along=.46f+u*.31f;
            float radius=(11.7f-.9f*beat)*rsin(along*1.74f);
            float y=1.3f-(11.2f+beat*2.4f)*rcos(along*1.74f);
            return q.orbit(radius+f*(5.7f-1.1f*flap),a+.29f*rcos(tau*.5f*u),
                           y+f*(3.05f*flap-3.9f));
        };
        float sideLight=.65f+.35f*rsin(a);
        amber.line(22,.99f*sideLight,.87f*sideLight,fin);
        red.segment(fin(.51f),head(a,.57f),.43f);
        salmon.line(28,.54f,1.04f,[&](float u){return head(j*tau/2,u);},.14f);
        float eyeAngle=spin+(j?2.54f:.60f), z=rsin(eyeAngle);
        float vis=sat((z+.12f)*4.4f);
        if(vis>.02f){
            P eye=head(eyeAngle,.79f);
            amber.line(19,.9f*vis,.87f*vis,[&](float u){
                float r=1.56f*size;
                return eye+P{r*rcos(tau*u)*(.64f+.36f*z),r*.81f*rsin(tau*u)};
            });
            amber.point(eye+P{-.59f*size,-.61f*size},.95f*vis);
        }
    }
}

struct Resident {
    uint8_t id;
    const char* label;
    float cycle,width,scale;
    uint32_t tint;
};
constexpr Resident catalog[]={
    {SP_GLIDER,"幽蓝蝠鲼",2.08f,40.5f,1.4f,0x8bdfff},
    {SP_JELLY,"紫月水母",3.04f,24.3f,3.40f,0xb085ff},
    {SP_COMB,"极光栉水母",1.83f,26,2.95f,0x85efff},
    {SP_FIREWORK,"烟花水母",1.48f,38,2.42f,0xffb4a6},
    {SP_PHANTOM,"巨型幽灵水母",1.26f,40,2.04f,0xe998ca},
    {SP_FLAPJACK,"深海扁平章鱼",1.93f,37,2.96f,0xffac89}
};
const Resident* lookup(int id){
    for(auto& r:catalog)if(id==r.id)return &r;
    return nullptr;
}
P exhibitCenter(bool single,int i,int sp){
    P p=single?P{120,116}:P{float(60+(i%2)*120),float(60+(i/2)*120)};
    p.y-=sp==SP_PHANTOM?(single?36:19):sp==SP_JELLY?(single?17:9):0;
    return p;
}

} // namespace

const char* abyss_label(int sp){
    if(sp==SP_WHALE)return "星尘鲸";
    auto* r=lookup(sp);
    return r?r->label:"";
}

void Tank::begin_abyss(int preview,const TankSave* saved){
    // Start at the same RNG position as P2 so the water, whale path and gallery stay in sync.
    rng_=0x2ebee500u;
    t_=waterVx_=waterVy_=petTime_=0;
    clear_cursor();
    cursorStamp_=-100;
    petFish_=-1;
    pelletSeq_=fish_n_=pellet_n_=heart_n_=0;
    ev_=Events{};
    garden_=false; gardenLight_=0; init_water();
    preview_=(preview>=0 && preview<=INSPECTIONS)?preview:-1;
    visit_=Passage{};
    serial_=0;lastEvent_=None;shoalAge_=bloomAge_=-1;
    leftUs_=int64_t(interval_)*1000000;
    (void)rng_next();
    if(preview_==0){for(int i=0;i<GRID_COUNT;i++)add_fish(newSpecies[gridScene[i]-1]);}
    else if(preview_==sceneFor(SP_WHALE))call_whale();
    else if(preview_>0)add_fish(newSpecies[preview_-1]);
    else {
        if(saved && saved->fish_count>0 && saved->fish_count<=8){
            for(int i=0;i<saved->fish_count && fish_n_<MAX_FISH;i++){
                const auto& item=saved->fish[i];
                if(!lookup(item.species) || !isfinite(item.satiety))continue;
                add_abyss(item.species,limit(item.satiety,0,100));
            }
        }
        if(!fish_n_){add_fish(SP_GLIDER);add_fish(SP_JELLY);}
    }
}

void Tank::configure_events(bool enabled,int seconds){
    if(seconds<1 || seconds>maxInterval)return;
    if(enabled!=automatic_ || seconds!=interval_)leftUs_=int64_t(seconds)*1000000;
    automatic_=enabled;interval_=seconds;
}

Tank::Encounter Tank::trigger_event(bool automatic){
    if(preview_>=0 || (automatic&&!automatic_))return None;
    // An animal in transit must not be teleported back to the left edge.
    // The other two effects can overlap the whale and renew independently.
    Encounter options[3];int n=0;
    for(int i=Whale;i<=Bloom;i++)
        if(event_age(i)<0 && i!=lastEvent_)options[n++]=Encounter(i);
    if(!n)for(int i=Whale;i<=Bloom;i++)
        if(event_age(i)<0)options[n++]=Encounter(i);
    if(!n)options[n++]=(lastEvent_==Shoal?Bloom:Shoal);
    uint32_t x=eventSeed_;
    x^=x<<13;x^=x>>17;x^=x<<5;
    eventSeed_=x;
    lastEvent_=options[x%n];
    if(lastEvent_==Whale)call_whale();
    if(lastEvent_==Shoal)shoalAge_=0;
    if(lastEvent_==Bloom)bloomAge_=0;
    ++serial_;
    return lastEvent_;
}

// Small, distant photophores pass behind the residents. No fish slots or food.
void Tank::paint_encounters(gfx::Canvas& c){
    if(shoalAge_>=0){
        float t=shoalAge_,u=t/9.f;
        Pen cyan{c,{66,222,235}},silver{c,{157,220,255}};
        for(int i=0;i<19;i++){
            float a=2.4f*i, z=.5f+.5f*rsin(a+1);
            float x=333-442*u+51*rsin(a)+9*rcos(t*.93f+a);
            if(x< -3 || x>243)continue;
            float y=94+31*rsin(a*.78f)+22*rsin(x*.021f+.57f*t)+3*rsin(t*2+a);
            float k=(.45f+.59f*z)*(.8f+.2f*rsin(4*t+a));
            silver.point({x,y},1.36f*k);
            cyan.point({x+2*z,y-1.1f},.62f*k);
            silver.point({x+2*z,y+1.1f},.49f*k);
            for(int j=1;j<=5;j++){
                float q=float(j)/5;
                P p{x+q*(5+6*z),y+q*q*1.9f*rsin(10*t+a)+q*2*rcos(a)};
                cyan.point(p,k*(1-.62f*q));
                if(j==5 && z>.55f){
                    cyan.point(p+P{1.6f,-1.3f},k*.49f);
                    cyan.point(p+P{1.6f,1.3f},k*.41f);
                }
            }
        }
    }
    if(bloomAge_>=0){
        float t=bloomAge_;
        Pen cyan{c,{65,255,210}},lilac{c,{127,150,255}};
        uint32_t seed=0xb1ae2987u;
        for(int i=0;i<170;i++){
            seed=1664525u*seed+1013904223u;
            float a=i*2.39996f, r=10+float(seed>>24)*.59f;
            float pulse=sat(1-fabsf(t-.033f*r-1.12f-.24f*rsin(a)));
            if(pulse<=0)continue;
            float b=a+.043f*t;
            P p{98+r*rcos(b),137+.72f*r*rsin(b)-2*t};
            float k=pulse*pulse*(.62f+.92f*sq(rsin(a*7)));
            (i%3?cyan:lilac).point(p,k);
            cyan.point(p+P{1.1f,1.f},.4f*k);
            lilac.point(p+P{-1.f,1.f},.25f*k);
        }
    }
}

bool Tank::call_whale(){
    if((preview_>=0 && preview_!=sceneFor(SP_WHALE)) || whale_active())return false;
    auto& w=visit_;
    w.age=0; shedIn_=0;
    w.duration=rnd(16.5f,18.5f);
    w.phase=rnd(0,tau);
    w.slope=rnd(-11,11);
    if(preview_>0){w.lane=116;return true;}
    // Choose a clear band once. Predict where the rays will be at mid-passage.
    float best=-1;
    const float bands[]={49,113,162};
    for(float lane:bands){
        float gap=240;
        for(int i=0;i<fish_n_;i++){
            auto& f=fish_[i];
            float future=py(f.y)+limit(drift_[i].vy*3,-24,24);
            if(f.species==SP_JELLY){
                float u=.21f*(t_+.5f*w.duration-1.6f)+f.seed;
                future=119-36*cosf(u*1.43f)-12*sinf(1.23f*u)+17*cosf(u*2.45f);
            }
            if(f.species==SP_GLIDER){
                float u=.195f*(t_+.5f*w.duration)-.6f+f.seed;
                future=120-51*cosf(u+.97f)+14*sinf(2*u+2.07f);
            }
            gap=fminf(gap,fabsf(lane-future));
        }
        gap+=rnd(0,4);
        if(gap>best){best=gap;w.lane=lane;}
    }
    return true;
}

bool Tank::add_abyss(int species,float satiety){
    if(fish_n_>=MAX_FISH)return false;
    const Resident* r=lookup(species);
    if(species<0){
        // Fill every species once before reusing the least represented one.
        int least=MAX_FISH+1;
        for(auto& option:catalog){
            int count=0;
            for(int j=0;j<fish_n_;j++)if(fish_[j].species==option.id)count++;
            if(count<least){r=&option;least=count;}
            if(!least)break;
        }
    }
    if(!r)return false;
    Fish& f=fish_[fish_n_];
    f=Fish{};
    f.species=r->id;
    f.satiety=satiety<0?72.f:clampf(satiety,0,100);
    bool used[MAX_FISH+2]={};
    for(int i=0;i<fish_n_;++i)used[fish_[i].id]=true;
    f.id=2;
    while(used[f.id])++f.id;
    // Retain P2's random stream for placement without creating any glyphs.
    if(rnd(0,1)<.2f)rng_next();
    rng_next();rng_next();
    f.greed=(r->id==SP_GLIDER?1.f:.8f)*rnd(.85f,1.2f);
    f.rest=rnd(0,1)<.35f;
    for(int k=0;k<8;k++)rng_next();
    ++fish_n_;
    init_swimmer(fish_n_-1);
    return true;
}

void Tank::init_swimmer(int i){
    Fish &f=fish_[i]; int sp=f.species;
    auto &r=*lookup(sp);
    bool ray=sp==SP_GLIDER;
    f.color=gfx::rgb(r.tint); f.span=r.width/CELL_W;
    P center;
    if(preview_>=0)center=exhibitCenter(preview_>0,i,sp);
    else if(i<2 && (ray||sp==SP_JELLY))center=ray?P{76,85}:P{144,95};
    else{
        float best=-1;
        for(int a=0;a<14;a++){
            P p{rnd(53,187),rnd(46,188)};
            float near=400;
            for(int j=0;j<i;j++)near=fminf(near,hypotf(px(fish_[j].x+.5f*fish_[j].span)-p.x,py(fish_[j].y)-p.y));
            if(near>best){best=near;center=p;}
        }
    }
    f.x=col(center.x)-f.span*.5f; f.y=row(center.y);
    f.seed=preview_>=0?0:i<2?0:i*2.4f;
    Drift& m=drift_[i];m=Drift();
    m.cycle=ray?2.48f:sp==SP_JELLY?tau-.26f:fmodf(1.4f+f.seed,tau);
    m.vx=ray?11:sp==SP_JELLY?9:3; m.vy=ray?8:-3;
    m.angle=ray?.68f:sp==SP_JELLY?.45f:.08f;
    m.bank=ray?.71f:1; m.wake=m.angle;
}
bool Tank::hit_abyss(int i,float dx,float dy)const{
    auto& f=fish_[i]; auto& m=drift_[i];
    if(preview_>0){float z=lookup(f.species)->scale;dx/=z;dy/=z;}
    if(f.species==SP_GLIDER)return dx*dx+dy*dy<420;
    return fabsf(dx)<18 && dy>-25 && dy<28;
}
// Keep the water independent of the resident simulation's random sequence.
void Tank::init_water(){
    (void)model<Body>(); (void)model<Reef>();
    uint32_t seed=0x4d534e57u;
    auto sample=[&](){seed=1664525u*seed+1013904223u;return (seed>>8)/16777216.f;};
    for(int i=0;i<snowCount;i++){
        // Jittered strata prevent both clumps and obvious rows on the small LCD.
        float x=(i%6+.04f+.92f*sample())*40;
        float y=(i/6+.04f+.92f*sample())*40;
        float depth=.07f+.91f*sample();
        snow_[i]={x,y,0,0,0,depth,sample()*tau};
    }
    nextEddy_=0; shedIn_=0;
    for(auto& e:eddies_)e={0,0,10,0};
}
constexpr float wakeLife=5.8f;
void Tank::step_current(float dt){
    gardenLight_=limit(gardenLight_+(garden_?1:-1)*dt*1.65f,0,1);
    // Use the very same 3D points as the tips in the whale renderer. Shed
    // two vortices of opposite sign, with reduced energy during the glide.
    if(whale_active() && (shedIn_-=dt)<=0){
        const auto& w=visit_;
        WhalePose q(w.age/w.duration,w.age,w.phase,w.lane,w.slope);
        float speed=cosf(q.phase-1.8f);
        for(int s=-1;s<=1;s+=2){
            P tip=q.project(q.fluke(10.25f,10.6f*s));
            if(tip.x< -12 || tip.x>262)continue;
            float strength=(.35f+.65f*fabsf(speed))*q.drive;
            eddies_[nextEddy_]={tip.x,tip.y,0,s*strength};
            nextEddy_=(nextEddy_+1)%eddyCount;
        }
        shedIn_+=.63f;
    }
    for(auto& e:eddies_){
        if(e.age>=wakeLife)continue;
        e.age+=dt;
        float falloff=expf(-.48f*e.age);
        e.x+=dt*(-6.5f*falloff+1.3f*sinf(.47f*t_+e.y*.012f));
        e.y+=dt*(4.6f*e.spin*falloff+.64f);
    }
    for(auto& f:snow_){
        float z=f.depth, p=f.seed;
        float vx=(.45f+z)*(1.4f*sinf(t_*.39f+.016f*f.y)+.86f*cosf(t_*.72f+p))+waterVx_*3*z;
        float vy=.45f+3.3f*z*z+.4f*sinf(.55f*t_+p+f.x*.04f)+waterVy_*3*z;
        float shine=0;
        for(int i=0;i<fish_n_;i++){
            const auto& a=fish_[i];
            float dx=f.x-px(a.x+a.span*.5f),dy=f.y-py(a.y);
            float d=sq(dx)+sq(dy);
            if(d>2304)continue;
            float glow=sq(1-d/2304);
            shine=fmaxf(shine,glow*.46f);
            if(a.species==SP_GLIDER){
                const auto& m=drift_[i];
                float cross=-dx*sinf(m.angle)+dy*cosf(m.angle);
                float push=glow*cross*.69f*cosf(m.cycle-1.5f*fabsf(cross)/27);
                vx+=glow*m.vx*.27f-push*sinf(m.angle);
                vy+=glow*m.vy*.27f+push*cosf(m.angle);
            }
        }
        for(const auto& e:eddies_){
            if(e.age>=wakeLife)continue;
            float dx=f.x-e.x,dy=f.y-e.y,r=30+e.age*3;
            float d=(sq(dx)+sq(dy))/sq(r);
            if(d>=1)continue;
            float envelope=sq(1-d)*sq(1-e.age/wakeLife);
            float spin=2.45f*e.spin*envelope;
            vx-=dy*spin+10*fabsf(e.spin)*envelope;
            vy+=dx*spin;
            shine=fmaxf(shine,1.2f*envelope*fabsf(e.spin));
        }
        float fwd=1-expf(-dt*(2.9f+z));
        f.vx=lerp(f.vx,vx,fwd);
        f.vy=lerp(f.vy,vy,fwd);
        f.light=lerp(f.light,shine,1-expf(-dt*2.25f));
        f.x+=dt*f.vx;
        f.y+=dt*f.vy;
        if(f.x>244)f.x-=248;
        if(f.x< -4)f.x+=248;
        if(f.y>244)f.y-=248;
        if(f.y< -4)f.y+=248;
    }
}

// The buried end of each rachis is fixed. Current bends the tip and the
// pinnules trail the shaft with a slight phase offset along their length.
static void seaPen(gfx::Canvas& c,P foot,float h,float lean,float time,float flow,float strength,int n,const Reef::Vane* shape){
    Pen stem{c,{124,132,246},strength},branch{c,{116,106,235},strength};
    Pen polyp{c,{179,171,255},strength};
    auto axis=[&](float u){
        float sway=.093f*rsin(.74f*time-1.5f*u)+.048f*rcos(1.22f*time-2.2f*u)+.012f*flow;
        return foot+P{h*(u*lean+.118f*rsin(u*3.35f)+sway*u*u),-h*u};
    };
    stem.line(44,.38f,.75f,axis,.13f);
    float wave=fmodf(.12f*time+1,1.7f)-.31f;
    for(int i=0;i<n;i++){
        for(int side=-1;side<=1;side+=2){
            auto leaf=*shape++; float v=leaf.v,u=leaf.u;
            P a=axis(u),d=axis(u+.01f)-a;
            P up=d*(1/fmaxf(.001f,sqrtf(d.x*d.x+d.y*d.y))),normal{-up.y,up.x};
            float pulse=expf(-sq((u-wave)/.085f));
            float w=leaf.w;
            float drift=.085f*rsin(time*1.08f-3.1f*u+side*.5f);
            auto vane=[&](float z){
                float lift=w*z*(.53f+.22f*v+.50f*(1-z)+drift*z);
                return a+normal*(w*side*z*(.78f-.05f*z))+up*lift;
            };
            float k=side<0?.69f:.54f;
            branch.line(9,.16f+.25f*pulse,k+.25f*pulse,vane,.17f);
            float tip=leaf.tip+.47f*pulse;
            polyp.point(vane(1),tip);
            if(i%3==0)polyp.point(vane(.69f),.22f+pulse*.31f);
        }
    }
}

void Tank::draw_current(gfx::Canvas& c){
    float t=t_;
    if(gardenLight_>0){
        float a=sq(gardenLight_)*(3-2*gardenLight_);
        // Sparse sediment dissolving into the lower-right corner.
        Pen dust{c,{74,137,189},a};
        const auto& reef=model<Reef>();
        for(auto& g:reef.dust)dust.point(g.p,g.k);
        seaPen(c,{201,235},34,-.54f,t+2.2f,waterVx_,.56f*a,9,reef.vane);
        seaPen(c,{218,234},59,-.22f,t,waterVx_,.68f*a,14,reef.vane+18);
    }
    Pen far{c,{106,159,221}},near{c,{146,197,239}};
    for(const auto& f:snow_){
        float d=f.depth;
        float a=(.135f+.45f*d*d)*(.72f+.28f*rcos(t*.74f+f.seed))+f.light*.75f;
        P head{f.x,f.y};
        (d>.7f?near:far).point(head,a);
        if(d>.56f){
            float turn=f.seed+.57f*t;
            P offset{.87f*rcos(turn)-.09f*f.vx,.76f*rsin(turn)-.09f*f.vy};
            near.point(head+offset,a*.47f*d);
        }
    }
    // Flecks caught in the fluke-tip vortices become visible only as they
    // turn toward the light. A finite envelope avoids tracing rings or jets.
    for(const auto& e:eddies_){
        if(e.age>=wakeLife)continue;
        float age=e.age, energy=fabsf(e.spin);
        float amp=sat(age*3.5f)*sq(1-age/wakeLife)*(.24f+1.03f*energy);
        float swirl=e.spin*5.6f*(1-expf(-age*.82f));
        for(int i=0;i<4;i++){
            float seed=2.4f*i+e.spin*19;
            float angle=seed+swirl;
            float radius=(3+i*2.2f+2.1f*rsin(5*seed))*(.7f+age*.53f);
            P pos{e.x+radius*rcos(angle)-age*(1+i*.75f),e.y+.89f*radius*rsin(angle)};
            float brightness=amp*(.68f+.33f*rcos(seed*2+age*1.2f));
            far.point(pos,brightness);
            if(i==1)near.point(pos+P{.77f*rsin(angle),-.77f*rcos(angle)},brightness*.41f);
        }
    }
}

void Tank::step_abyss(float dt){
    if(preview_<0 || preview_==sceneFor(SP_WHALE)){
        auto& w=visit_;
        if(w.age>=0 && (w.age+=dt)>=w.duration){
            w.age=-1; w.wait=1.5f;
        }else if(preview_>0 && w.age<0 && (w.wait-=dt)<=0)call_whale();
        if(preview_<0){
            if(shoalAge_>=0 && (shoalAge_+=dt)>=9)shoalAge_=-1;
            if(bloomAge_>=0 && (bloomAge_+=dt)>=8)bloomAge_=-1;
            if(automatic_){
                leftUs_-=int64_t(dt*1000000.f+.5f);
                if(leftUs_<=0){
                    leftUs_+=int64_t(interval_)*1000000;
                    trigger_event(true);
                }
            }
        }
    }
    waterVx_*=expf(-2.2f*dt);
    waterVy_*=expf(-2.6f*dt);
    if(preview_<0 || preview_==sceneFor(SP_WHALE))step_current(dt);
    for(int i=0;i<fish_n_;i++){
        Fish& f=fish_[i]; Drift& m=drift_[i];
        int sp=f.species;
        bool ray=sp==SP_GLIDER;
        const auto& spec=*lookup(sp);
        float x=px(f.x+.5f*f.span), y=py(f.y);
        float speed=hypotf(m.vx,m.vy);
        f.satiety=clampf(f.satiety-dt*(.00556f+.00018f*speed),0,100);
        f.petCool=fmaxf(0,f.petCool-dt); f.scare=fmaxf(0,f.scare-dt);
        f.fullT=fmaxf(0,f.fullT-dt); f.petT=fmaxf(0,f.petT-dt);
        m.cycle=fmodf(m.cycle+dt*(spec.cycle+.019f*speed+1.7f*f.scare),tau);
        float vx,vy,cap;
        if(preview_>=0){
            bool single=preview_>0;
            P anchor=exhibitCenter(single,i,sp);
            float u=t_*.74f+sp*.69f;
            float xAmp=single?11:6;
            float yAmp=single?11:4;
            vx=(anchor.x+xAmp*sinf(.71f*u)-x)*1.4f;
            vy=(anchor.y+yAmp*sinf(u)-y)*1.52f;
            if(sp==SP_JELLY||sp==SP_FIREWORK||sp==SP_PHANTOM||sp==SP_FLAPJACK){
                if(sp==SP_JELLY)vx=1.25f*(anchor.x+(single?24:13)*sinf(.68f*t_)-x);
                float jet=(squeeze(m.cycle+.07f)-.56f)*(single?34:18);
                vy-=jet*cosf(m.angle);
                vx+=jet*sinf(m.angle);
            }
            cap=24;
        }else if(ray){
            // Closed glides with a long descent and an upward bank.
            float u=.195f*t_-.6f+f.seed;
            float tx=114+67*sinf(u), ty=120-51*cosf(u+.97f)+14*sinf(2*u+2.07f);
            vx=13.065f*cosf(u)+(tx-x)*.73f;
            vy=9.945f*sinf(u+.97f)+5.46f*cosf(2*u+2.07f)+(ty-y)*.73f;
            cap=21;
        }else if(sp==SP_COMB){
            float u=t_*.204f+f.seed;
            float beat=sq(.5f+.5f*cosf(m.cycle))-.375f;
            float jet=3.f;
            vx=.75f*(120+66*cosf(u)-x)+jet*beat*sinf(m.angle);
            vy=.68f*(113+61*sinf(u*1.43f)-y)-jet*beat;
            cap=10;
        }else{
            float u=.21f*t_+f.seed;
            float tx=139+36*sinf(u)+9*sinf(2.18f*u);
            float ty=116-37*cosf(u*1.43f)-23*sinf(1.23f*u)+14*cosf(u*2.45f);
            if(sp==SP_PHANTOM)ty=94-45*cosf(u*1.25f);
            if(sp==SP_JELLY){
                tx=143+39*sinf(u)+12*sinf(2.18f*u);
                ty=119-36*cosf(u*1.43f)-12*sinf(1.23f*u)+17*cosf(u*2.45f);
            }
            float jet=(squeeze(m.cycle+.07f)-.56f)*(sp==SP_PHANTOM?15:23);
            vx=(tx-x)*.68f+jet*sinf(m.angle);
            if(sp==SP_JELLY)vx+=.17f*(39*cosf(u)+26*cosf(2.18f*u));
            vy=(ty-y)*.61f-jet*cosf(m.angle);
            cap=22;
        }
        bool target=false;
        float tx=0,ty=0;
        if(cursorInside_ && preview_!=0){
            tx=px(cursorX_); ty=py(cursorY_); target=true;
        }else if(pellet_n_ && f.fullT<=0 && f.satiety<99.8f){
            int choice=-1;
            float best=1e6f;
            for(int j=0;j<pellet_n_;j++){
                const Pellet& p=pellets_[j];
                float d=sq(px(p.x)-x)+sq(py(p.y)-y);
                if(d<best){best=d;choice=j;}
            }
            if(choice>=0){
                tx=px(pellets_[choice].x); ty=py(pellets_[choice].y);
                if(best<sq(ray?16:13)){eat(f,choice); f.fullT=1.15f;}
                else target=true;
            }
        }
        if(target){
            vx=(tx-x)*2.85f;vy=(ty-y)*2.85f;
            cap=ray?61:42;
        }
        for(int j=0;preview_!=0 && j<fish_n_;j++){
            if(i==j)continue;
            const Fish& other=fish_[j];
            float dx=x-px(other.x+other.span*.5f),dy=y-py(other.y);
            float dist=fmaxf(1,hypotf(dx,dy));
            float space=fmaxf(59,23+CELL_W*.36f*(f.span+other.span));
            float push=fmaxf(0,(target?26.f:space)-dist)*(target?2.1f:1.55f)/dist;
            vx+=dx*push;vy+=dy*push;
        }
        if(f.scare>0){
            cap=68;
            vx=ray?cosf(m.angle)*61:(x<120?28:-28);
            vy=ray?sinf(m.angle)*61.f:-47;
        }
        float scale=cap/fmaxf(cap,hypotf(vx,vy));
        float damp=1-expf(-dt*(target?5.f:3.6f));
        m.vx=lerp(m.vx,vx*scale,damp);m.vy=lerp(m.vy,vy*scale,damp);
        if(ray){
            float a=atan2f(m.vy,m.vx)-m.angle;
            float spin=limit(atan2f(sinf(a),cosf(a))*3.8f,-2.24f,2.24f);
            if(speed<2.f)spin=0;
            m.turn=lerp(m.turn,spin,damp);
            m.angle=fmodf(m.angle+spin*dt,tau);
            m.bank=lerp(m.bank,.59f+.15f*cosf(t_*.86f+f.seed)+.095f*m.turn,damp);
        }else if(sp!=SP_JELLY){
            float a=sp==SP_COMB?-.25f:sp==SP_FLAPJACK?.34f*sinf(.85f*t_):0.f;
            m.angle=lerp(m.angle,limit(a+.19f*sinf(t_*.88f+sp)+.016f*m.vx,-.84f,.97f),damp);
        }else{
            m.angle=lerp(m.angle,limit(.31f*cosf(t_*.58f+f.seed)+m.vx*.037f,-.68f,.68f),damp);
        }
        m.wake=lerp(m.wake,m.angle,1-expf(-dt*1.78f));
        float pad=preview_==0?16.f:target?22.f:32.f;
        float nx=x+dt*(m.vx+waterVx_*9),ny=y+dt*(m.vy+waterVy_*12);
        // Ease back into the safe area after feeding at an edge.
        nx+=limit(limit(nx,pad,240-pad)-nx,-10*dt,10*dt);
        ny+=limit(limit(ny,pad,240-pad)-ny,-10*dt,10*dt);
        float margin=preview_==0?15:preview_>0?55:19;
        f.x=col(limit(nx,margin,240-margin))-.5f*f.span;
        float bottom=preview_>0?180:210;
        if(sp==SP_JELLY && preview_>0)bottom=133;
        if(sp==SP_PHANTOM)bottom=preview_>0?111:preview_==0?168:185;
        f.y=row(limit(ny,preview_>0?54:18,bottom));
        f.dir=m.vx>0?1:-1;
    }
}

// Independent foreground strokes use saturating, nonnegative RGB565 addition.
// Their sum commutes with all other foreground strokes, but must be blended
// AFTER the whale's occlusion mask. The helper owns a separate pixel surface.
namespace {
struct Foreground {
    struct Task {int sp;P center;float angle,cycle,t,wake;int rays;};
    Task jobs[2];
    int count=0;
    uint32_t rows[30]{};
    gfx::Canvas layer{};
#ifdef ESP32
    TaskHandle_t worker=nullptr;
    SemaphoreHandle_t complete=nullptr;
    static void run(void* arg){
        auto& fg=*static_cast<Foreground*>(arg);
        for(;;){
            ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
            fg.paint();
            xSemaphoreGive(fg.complete);
        }
    }
#endif
    void init(){
#ifdef ESP32
        if(layer.px)return;
        layer.px=(uint16_t*)heap_caps_calloc(240*240,2,MALLOC_CAP_8BIT|MALLOC_CAP_SPIRAM);
        if(!layer.px)return;
        complete=xSemaphoreCreateBinary();
        if(!complete || xTaskCreatePinnedToCore(run,"jelly",5120,this,1,&worker,0)!=pdPASS){
            if(complete)vSemaphoreDelete(complete);
            heap_caps_free(layer.px);
            layer.px=nullptr;
            return;
        }
#else
        static uint16_t buffer[240*240];
        layer.px=buffer;
#endif
        layer.reset_clip();
        layer.touched=rows;
    }
    void paint(){
        for(int i=0;i<count;++i){
            const auto& a=jobs[i];
            if(a.sp==SP_PHANTOM)phantom(layer,a.center,a.angle,a.cycle,a.t,1,a.wake);
            else if(a.sp==SP_COMB)ctenophore(layer,Pose(a.center,1,a.angle),a.cycle,a.t);
            else if(a.sp==SP_FLAPJACK)flapjack(layer,a.center,a.angle,a.cycle,a.t,1);
            else firework(layer,a.center,a.angle,a.cycle,a.t,1,0,a.rays);
        }
    }
    void start(){
#ifdef ESP32
        xTaskNotifyGive(worker);
#else
        paint();
#endif
    }
    void merge(gfx::Canvas& c){
#ifdef ESP32
        uint32_t start=micros();
        xSemaphoreTake(complete,portMAX_DELAY);
        uint32_t end=micros();
        waitUs+=end-start;
#endif
        for(int y=0;y<30;++y){
            unsigned mask=rows[y];rows[y]=0;
            while(mask){
                int x=__builtin_ctz(mask);
                mask&=mask-1;
                int at=y*8*240+x*8;
                for(int j=0;j<8;j++,at+=240){
                    auto* from=layer.px+at;
                    auto* to=c.px+at;
                    for(int i=0;i<8;i++){
                        unsigned a=from[i];
                        if(!a)continue;
                        from[i]=0;
                        unsigned b=to[i];
                        if(!b){to[i]=a;continue;}
                        unsigned r=(a>>11)+(b>>11),g=((a>>5)&63)+((b>>5)&63),v=(a&31)+(b&31);
                        to[i]=uint16_t(((r>31?31:r)<<11)|((g>63?63:g)<<5)|(v>31?31:v));
                    }
                }
            }
        }
        count=0;
#ifdef ESP32
        mergeUs+=micros()-end;
#endif
    }
};
Foreground fg;
}

void Tank::draw_abyss(gfx::Canvas& c){
    unsigned offload=0;
    int partial=-1, split=0;
    if(preview_<0 && fish_n_>=3 && c.cx0==0 && c.cx1==240 && c.cy0==0 && c.cy1==240){
        // Screen traffic shares core 0. Reserve time for it during a whale pass.
        int budget=14;
        for(int sp:{SP_PHANTOM,SP_FIREWORK,SP_FLAPJACK,SP_COMB}){
            for(int i=0;i<fish_n_ && fg.count<2;i++){
                const Fish& f=fish_[i];
                if(f.species!=sp)continue;
                int cost=sp==SP_PHANTOM?8:sp==SP_FIREWORK?7:sp==SP_FLAPJACK?5:4;
                int rays=16;
                if(cost>budget){
                    if(!budget || sp!=SP_FIREWORK)continue;
                    rays=2*budget+2;
                    cost=budget;
                }
                if(!fg.layer.px)fg.init();
                if(!fg.layer.px)break;
                budget-=cost;
                const Drift& m=drift_[i];
                fg.jobs[fg.count++]={f.species,{px(f.x+.5f*f.span),py(f.y)},m.angle,m.cycle,t_,m.wake,rays};
                if(rays==16)offload|=1u<<i;
                else {partial=i;split=rays;}
            }
        }
        if(offload)fg.start();
    }
    gfx::fill(c,0);
    float t=t_;
    if(preview_<0 || preview_==sceneFor(SP_WHALE))draw_current(c);
    if(preview_<0)paint_encounters(c);
    if(whale_active()){
        const auto& w=visit_;
        whale(c,w.age/w.duration,w.age,w.phase,w.lane,w.slope,fish_n_);
        // Suppress the distant light locally before drawing foreground
        // animals. This preserves their silhouette through a crossing.
        for(int i=0;i<fish_n_;i++){
            const Fish& f=fish_[i];
            float x=px(f.x+.5f*f.span),y=py(f.y);
            float r=(f.species==SP_GLIDER?29.f:21.f)*(fish_n_>5?.82f:1);
            if(f.species==SP_JELLY)y+=5;
            int left=int(fmaxf(c.cx0,x-r)),right=int(fminf(c.cx1,x+r+1));
            int top=int(fmaxf(c.cy0,y-r)),bottom=int(fminf(c.cy1,y+r+1));
            for(int j=top;j<bottom;j++)for(int k=left;k<right;k++){
                auto& v=c.px[j*gfx::W+k];
                if(!v)continue;
                float d=(sq(k-x)+sq(j-y))/sq(r);
                if(d>=1)continue;
                float l=.16f+.84f*sat((d-.23f)*1.30f);
                v=uint16_t((int((v>>11)*l)<<11)|(int(((v>>5)&63)*l)<<5)|int((v&31)*l));
            }
        }
    }
    for(int i=0;i<pellet_n_;i++){
        const Pellet& p=pellets_[i]; Pen{c,gold}.point({px(p.x),py(p.y)},1.4f);
    }
    for(int i=0;i<fish_n_;i++){
        if(offload&(1u<<i))continue;
        const Fish& f=fish_[i];const Drift& m=drift_[i];
        P center{px(f.x+.5f*f.span),py(f.y)};
        const int sp=f.species;
        float size=preview_>0?lookup(sp)->scale:preview_==0?(sp==SP_PHANTOM?1.08f:sp==SP_JELLY?1.92f:sp==SP_FIREWORK?1.42f:1.64f):fish_n_>5?.82f:1.f;
        switch(sp){
            case SP_GLIDER:manta({c,ice},center,m.angle,m.bank,m.cycle,t,size*1.095f,m.turn);break;
            case SP_JELLY:medusa({c,violet},center,m.angle,m.cycle,t,size,m.wake);break;
            case SP_FIREWORK:firework(c,center,m.angle,m.cycle,t,size,i==partial?split:0);break;
            case SP_PHANTOM:phantom(c,center,m.angle,m.cycle,t,size,m.wake);break;
            case SP_FLAPJACK:flapjack(c,center,m.angle,m.cycle,t,size);break;
            case SP_COMB:ctenophore(c,Pose(center,size,m.angle),m.cycle,t);break;
        }
    }
    if(offload)fg.merge(c);
    for(int i=0;i<heart_n_;i++){
        const Heart& h=hearts_[i]; P p{px(h.x),py(h.y)-10};
        Pen{c,pink,1-h.age/h.life}.line(25,1,1,[&](float u){
            float a=u*tau;
            return p+P{4*sinf(a)*sq(sinf(a)),-3.25f*cosf(a)+1.25f*cosf(2*a)+.5f*cosf(3*a)};
        });
    }
}
#ifdef ESP32
// Local serial benchmark. No tank state, NVS, simulation or SPI in timed sections.
void profile_draw(gfx::Canvas& c){
    for(int k=0;k<7;k++){
        int sp=k==6?SP_WHALE:catalog[k].id;
        uint32_t total=0,peak=0;
        constexpr int frames=120;
        for(int i=-2;i<frames;i++){
            gfx::fill(c,0);
            float u=(i+2.f)/(frames+2);
            float t=u*12.0f, phase=fmodf(t*2.3f,tau);
            float tilt=.24f*cosf(t*.7f);
            P p{120,120};
            auto start=esp_timer_get_time();
            switch(sp){
                case SP_GLIDER:manta({c,ice},p,t,.59f+tilt,phase,t,1.095f,.3f);break;
                case SP_JELLY:medusa({c,violet},p,tilt,phase,t,1,.8f*tilt);break;
                case SP_FIREWORK:firework(c,p,tilt,phase,t,1);break;
                case SP_PHANTOM:phantom(c,p,tilt,phase,t,1,.8f*tilt);break;
                case SP_FLAPJACK:flapjack(c,p,tilt,phase,t,1);break;
                case SP_COMB:ctenophore(c,Pose(p,1,tilt),phase,t);break;
                case SP_WHALE:whale(c,.32f+u*.36f,5.44f+u*6.12f,2,110,4,2);break;
            }
            uint32_t took=esp_timer_get_time()-start;
            if(i>=0){total+=took;if(took>peak)peak=took;}
            if(i%6==0)vTaskDelay(1);
        }
        Serial.printf("[cost] sp=%d mean=%u peak=%u n=%d\n",sp,total/frames,peak,frames);
    }
}
#endif
} // namespace tank

// Same translation unit so the information pages can reuse the resident models.
#include "luminous_pages.inc"
