#include "core/pages.h"
#include "core/type.h"
#include <cstdio>
#include <cassert>
#include <cstdlib>
#include <cstring>
int main(){
    static uint16_t screen[240*240];
    gfx::Canvas c{screen};c.reset_clip();
    static tank::Tank t;
    t.begin_abyss();
    pages::SystemInfo s;
    s.ap_name="CyberTank-FA09";s.net_mode=0;
    auto render=[&](int page,int i){
        pages::render_page(c,pages::PageId(page),t,s,1.5f+i*.71f);
        if(i==0){
            char path[32];snprintf(path,sizeof path,"fallback%d.rgb",page);
            FILE *file=fopen(path,"wb");assert(file);
            for(auto px:screen){
                fputc((px>>8)&248,file);fputc((px>>3)&252,file);fputc((px<<3)&248,file);
            }
            fclose(file);
        }
    };
    for(int i=1;i<=4;i++)render(i,0);
    s.city="乌鲁木齐";s.wx_text="多云";s.wx_ok=true;
    s.time_ok=true;s.bat_present=true;
    for(int i=1;i<=201;i++){
        s.wx_is_day=i%2;s.wx_code=i%100;s.wx_temp=i%125-60;s.wx_feels=s.wx_temp-1;s.wx_humidity=i%101;s.wx_wind=i;s.wx_age_min=i;
        s.year=2025+i%20;s.mon=i%12+1;s.day=i%28+1;s.wday=i%7;s.hour=i%24;s.min=(i*7)%60;s.sec=(i*13)%60;s.subsecond=i*.001f;
        s.bat_pct=i%101;s.bat_v=3.1f+i*.006f;s.charging=i%2;s.volume=i%101;s.net_connected=i%2;s.net_mode=i%2;s.rssi=-(i%111);
        t.step(.033f);
        for(int p=1;p<=4;p++)render(p,i);
    }
    puts("808 page renders verified.");
}
