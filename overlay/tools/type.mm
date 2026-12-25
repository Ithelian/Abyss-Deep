// Antialiased masks are cached only for this Mac preview. No font files are bundled.
#import <Cocoa/Cocoa.h>
#import <CoreText/CoreText.h>
#include "type.h"
#include <vector>
#include <string>
#include <algorithm>
#include <deque>
namespace type {
struct Mask {
    std::string text;
    float size,gap;
    int weight,w,h;
    std::vector<uint8_t> ink,halo;
    Mask(const char* msg,float pt,float tracking,int bold):text(msg),size(pt),gap(tracking),weight(bold) {
      @autoreleasepool {
        NSFontWeight wgt=bold<0?NSFontWeightLight:bold>0?NSFontWeightMedium:NSFontWeightRegular;
        NSFont *font=pt>=26?[NSFont monospacedDigitSystemFontOfSize:pt weight:wgt]:[NSFont systemFontOfSize:pt weight:wgt];
        NSDictionary *attr=@{NSFontAttributeName:font, NSKernAttributeName:@(tracking),
                              NSForegroundColorAttributeName:NSColor.whiteColor};
        NSAttributedString *str=[[NSAttributedString alloc] initWithString:@(msg) attributes:attr];
        CTLineRef line=CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)str);
        auto box=CTLineGetBoundsWithOptions(line,kCTLineBoundsUseGlyphPathBounds);
        w=std::max(1,(int)ceil(box.size.width))+10;h=std::max(1,(int)ceil(box.size.height))+10;
        ink.resize(w*h);
        CGColorSpaceRef gray=CGColorSpaceCreateDeviceGray();
        CGContextRef ctx=CGBitmapContextCreate(ink.data(),w,h,8,w,gray,kCGImageAlphaNone);
        CGColorSpaceRelease(gray);
        CGContextSetShouldSmoothFonts(ctx,false);
        CGContextSetShouldAntialias(ctx,true);
        CGContextSetTextPosition(ctx,5-box.origin.x,5-box.origin.y);
        CTLineDraw(line,ctx);
        CGContextRelease(ctx);
        CFRelease(line);
        halo.resize(w*h);
        for(int y=0;y<h;++y)for(int x=0;x<w;++x){
            int sum=0;
            for(int j=std::max(0,y-3);j<=std::min(h-1,y+3);++j)
              for(int i=std::max(0,x-3);i<=std::min(w-1,x+3);++i)
                sum+=ink[j*w+i]*(4-abs(j-y))*(4-abs(i-x));
            halo[y*w+x]=sum>>8;
        }
      }
    }
};
static const Mask& get(const char* s,float size,float tracking,int weight){
    static std::deque<Mask> cache;
    for(auto& m:cache)if(m.size==size && m.gap==tracking && m.weight==weight && m.text==s)return m;
    if(cache.size()>=96)cache.pop_front();
    return cache.emplace_back(s,size,tracking,weight);
}
int width(const char* s,float size,float tracking,int weight){return get(s,size,tracking,weight).w-10;}
void draw(gfx::Canvas& c,float cx,float cy,const char* s,float size,uint32_t col,float tracking,int weight,int maxW,float glow){
    if(!s || !*s)return;
    while(size>9 && width(s,size,tracking,weight)>maxW)size-=.5f;
    const auto& m=get(s,size,tracking,weight);
    int x=lround(cx-m.w*.5f),y=lround(cy-m.h*.5f);
    auto color=gfx::rgb(col);
    for(int j=0;j<m.h;j++)for(int i=0;i<m.w;i++){
        int k=j*m.w+i;
        if(glow && m.halo[k])gfx::add_px(c,x+i,y+j,color,int(glow*m.halo[k]));
        if(m.ink[k])gfx::blend_px(c,x+i,y+j,color,m.ink[k]);
    }
}
}
