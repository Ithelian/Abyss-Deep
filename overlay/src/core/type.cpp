#include "type.h"
#include "font_gen.h"
#include <cstring>
#include <cmath>

namespace type {
namespace {
// UI labels are pre-shaped at their final size. Identical 4x4 tiles share
// coverage in flash. No dynamic allocation, font engine or blur on the S3.
struct Label {
    uint32_t hash, offset;
    int16_t tracking;
    uint8_t pt, w, h, halo;
    const char* text;
};
#include "ui_tiles.inc"
const Label* find(const char* s,float pt,float tracking){
    if(!s)return nullptr;
    uint32_t h=2166136261u;
    for(auto p=(const unsigned char*)s;*p;++p)h=(h^*p)*16777619u;
    constexpr int count=sizeof(labels)/sizeof(*labels);
    int lo=0,hi=count;
    while(lo<hi){
        int i=(lo+hi)/2;
        if(labels[i].hash<h)lo=i+1;
        else hi=i;
    }
    for(;lo<count && labels[lo].hash==h;++lo){
        auto &l=labels[lo];
        if(l.pt==pt && l.tracking==lroundf(100*tracking) && !strcmp(s,l.text))return &l;
    }
    return nullptr;
}
void paint(gfx::Canvas& c,int x,int y,const Label& m,uint16_t color,float glow){
    int nx=(m.w+3)/4,ny=(m.h+3)/4;
    const auto* ink=indices+m.offset;
    const auto* halo=ink+nx*ny;
    for(int j=0;j<ny;j++)for(int i=0;i<nx;i++){
        int k=j*nx+i;
        int a=ink[k],b=(m.halo && glow)?halo[k]:0;
        if(!(a|b))continue;
        const auto *aa=coverage[a],*bb=coverage[b];
        for(int q=0;q<16;q++){
            int xx=x+i*4+q%4,yy=y+j*4+q/4;
            if(b && bb[q])gfx::add_px(c,xx,yy,color,int(glow*bb[q]));
            if(aa[q])gfx::blend_px(c,xx,yy,color,aa[q]);
        }
    }
}
}
int width(const char* s,float pt,float tracking,int){
    auto m=find(s,pt,tracking);
    return m?m->w-10:gfx::text_width(FONT_UI,s?s:"",1);
}
void draw(gfx::Canvas& c,float cx,float cy,const char* s,float pt,uint32_t col,float tracking,int,int,float glow){
    if(!s || !*s)return;
    const auto color=gfx::rgb(col);
    if(auto m=find(s,pt,tracking)){
        paint(c,lroundf(cx-m->w*.5f),lroundf(cy-m->h*.5f),*m,color,glow);
        return;
    }
    // The access point suffix depends on the board. Compose it from hex digits.
    if(pt==15 && strlen(s)==14 && !strncmp(s,"CyberTank-",10)){
        draw(c,cx-22,cy,"CyberTank-",15,col);
        for(int i=0;i<4;i++){
            char ch[]={s[10+i],0};
            draw(c,cx+24+11*i,cy-1,ch,15,col);
        }
        return;
    }
    gfx::text_centered(c,FONT_UI,int(cx),int(cy)-FONT_UI.line_h/2,s,color,255,0);
}
}
