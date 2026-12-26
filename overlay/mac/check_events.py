"""Replay input samples through the board gesture handler. No USB or Wi-Fi used."""
from pathlib import Path
from tempfile import TemporaryDirectory
import subprocess
root=Path(__file__).resolve().parent.parent
code=(root/'src/main.cpp').read_text()
assert 'if (!touch_locked() && !s_touch.down)' in code
shim=r'''
#include "board/touch_guard.h"
#include "config.h"
#include "core/tank.h"
#include <cmath>
#include <cassert>
#include <cstdio>
struct { bool lockTouch=false;int volume=15; }s_cfg;
struct { int status_fish=0; }s_info;
int s_transform=0,s_page=0,s_scene=-1,feeds=0,events=0,changes=0,reads=0;
bool press=false;int y=120;
struct Spy{
  void clear_cursor(){}void cursor_px(int,int,bool,bool){}
  int fish_count(){return 3;}
  void click_at_px(int,int){}
  void feed_at_px(int,int){feeds++;}
}s_tank;
namespace pages {
 enum{PAGE_TANK=0,PAGE_STATUS=1,PAGE_BATTERY=4};
 bool battery_volume_hit(int,int){return false;}
 int battery_volume_from_px(int){return 20;}
 int status_btn_hit(int,int){return 0;}
}
namespace gfx {void transform_point(int&,int&,int){}}
void volume_apply(int,bool,bool){}void sfx_chime(bool){}void show_toast(const char*){}
void inspect(int){}void change_scene(){changes++;}void draw_event(){events++;}
void goto_page(int,int){changes++;}
bool touch_poll(int16_t *x,int16_t *v){*x=115;*v=y;reads++;return press;}
'''
shim+=code[code.index('constexpr uint32_t kTapMaxMs'):code.index('uint16_t *s_fb')]
shim+=code[code.index('struct TouchState'):code.index('void handle_buttons(')]
shim+=r'''
int main(){
 uint32_t ms=0;auto tick=[&](bool hit){press=hit;ms+=33;handle_touch(ms);};
 auto gap=[&](int n){while(n--)tick(false);};
 auto tap=[&](){tick(true);tick(true);gap(4);};
 for(int mode=0;mode<4;mode++){
  s_transform=mode;s_cfg.lockTouch=!mode;
  for(int i=0;i<2000;i++){
    s_touch_latch.have=true;
    tick(i<300 || i%6<2 || i%11==0);
    assert(!s_touch.down&&!s_touch.pend&&!s_touch_latch.have);
  }
 }
 assert(feeds==0&&reads==0&&changes==0&&events==0);
 s_transform=0;s_cfg.lockTouch=false;
 for(int i=0;i<200;i++)tick(i%2==0);
 gap(12);assert(!feeds);
 tap();tap();assert(feeds==1);
 tap();tap();assert(feeds==1);
 gap(80);tap();s_transform=2;tick(true);s_transform=0;gap(12);tap();assert(feeds==1);
 gap(16);y=40;tick(true);y=140;tick(true);gap(4);assert(events==1);
 puts("8000 locked frames, release, contact jitter, normal double tap, cooldown, lock transition, down swipe OK");
}
'''
events=r'''
#include "core/tank.h"
#include <cassert>
#include <cstdio>
int main(){
 using T=tank::Tank;
 T t;t.begin_abyss();t.seed_events(0x4ac49f8u);
 while(t.fish_count()<5)assert(t.add_fish());
 auto advance=[&](int steps){for(int k=0;k<steps;++k)t.step(.05f);};
 assert(t.event_seconds()==120&&t.automatic_events());
 advance(2399);assert(!t.event_serial());advance(1);assert(t.event_serial()==1);
 t.configure_events(false,2);advance(10000);assert(t.event_serial()==1&&!t.whale_active());
 assert(!t.trigger_event(true));
 int kinds=0;
 for(int j=0;j<20;j++){
  auto x=t.trigger_event();kinds|=1<<x;
  assert(x!=T::None && t.fish_count()==5);
  advance(400);assert(!t.whale_active()&&t.event_serial()==2+j);
 }
 assert(kinds==14);
 t.configure_events(true,3);advance(30);auto before=t.event_serial();
 t.trigger_event();advance(29);assert(t.event_serial()==before+1);
 advance(1);assert(t.event_serial()==before+2);advance(180);assert(t.event_serial()==before+5);
 t.configure_events(true,0);t.configure_events(true,86401);assert(t.event_seconds()==3);
 t.configure_events(true,86400);advance(20);assert(t.remaining_seconds()==86399);
 t.configure_events(false,1);advance(400);assert(t.remaining_seconds()==0);
 t.configure_events(true,1);before=t.event_serial();
 uint16_t pixels[240*240];gfx::Canvas c{pixels};c.reset_clip();
 int seen=0;
 for(int i=1;i<=120;i++){
  advance(20);assert(t.event_serial()==before+i);seen|=1<<t.last_event();t.render(c);
 }
 assert(seen==14&&t.fish_count()==5);
 puts("Auto off, manual random pool, default, cadence, bounds, 120 events at 1 s with 5 residents OK");
}
'''
with TemporaryDirectory() as temp:
 d=Path(temp)
 for f,data in [('touch',shim),('timing',events)]:
  (d/(f+'.cpp')).write_text(data)
  args=['clang++','-std=gnu++17','-O1','-fsanitize=address,undefined','-Iinclude','-Isrc',d/(f+'.cpp')]
  if f=='timing':
   subprocess.run(['clang','-O2','-Isrc/core','-c','src/core/font_gen.c','-o',d/'font.o'],cwd=root,check=True)
   args+=['src/core/'+p+'.cpp' for p in ['abyss','gfx','pages','type','tank']]+[d/'font.o']
  subprocess.run(args+['-o',d/f],cwd=root,check=True)
  subprocess.run([d/f],cwd=root,check=True)
