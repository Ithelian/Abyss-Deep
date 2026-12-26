#import <Cocoa/Cocoa.h>
#include <string>
#include <algorithm>
#include <ctime>
#include "core/pages.h"
#include "config.h"

static double now() { return NSProcessInfo.processInfo.systemUptime; }
struct Engine {
    tank::Tank abyss{}, gallery{};
    int scene=-1;
    void inspect(int index){
        tankView().clear_cursor();
        page=pages::PAGE_TANK;
        info.status_fish=0;
        scene=index;
        if(index>=0)gallery.begin_abyss(index);
    }
    tank::Tank& tankView(){return scene<0?abyss:gallery;}
    pages::SystemInfo info{};
    pages::PageId page=pages::PAGE_TANK;
    uint16_t pixels[240*240]{}, out[240*240]{};
    int flip=cfg::kDefaultTransform;
    double t=0;
    int skySample=0, powerSample=0;
    void previewSky(int i){
        struct Sky {int code; bool day; const char* text; float temp,feels; int humidity; float wind;};
        static const Sky samples[]={
            {2,false,"多云",7,5,56,13}, {0,true,"晴",23,24,38,7}, {0,false,"晴",14,13,42,8},
            {1,true,"少云",19,17,54,16}, {3,true,"阴",11,10,60,11}, {65,false,"大雨",8,6,86,23},
            {71,false,"小雪",-3,-6,78,16}, {95,false,"雷雨",17,14,87,32}, {45,true,"雾",6,5,92,4}
        };
        skySample=i%(sizeof(samples)/sizeof(samples[0]));
        auto a=samples[skySample];
        info.wx_ok=true;info.wx_temp=a.temp;info.wx_feels=a.feels;info.wx_code=a.code;
        info.wx_is_day=a.day;info.wx_humidity=a.humidity;info.wx_wind=a.wind;
        info.wx_text=a.text;info.city="北京";info.wx_age_min=3;
    }
    void previewPower(int i){
        struct Power {int percent;float volts;bool charging;};
        static const Power samples[]={{65,3.92f,false},{50,3.81f,true},{100,4.2f,false},
                                      {27,3.68f,false},{10,3.52f,false},{-1,0,false}};
        powerSample=i%(sizeof(samples)/sizeof(samples[0]));
        auto a=samples[powerSample];
        info.bat_present=a.percent>=0;info.charging=a.charging;
        info.bat_pct=a.percent;info.bat_v=a.volts;
    }
    Engine(){
        abyss.begin_abyss(); abyss.seed_events(arc4random());
        info.time_ok=true;
        previewSky(0);previewPower(0);
        info.net_mode=1; info.net_connected=true; info.rssi=-58;
        info.ip="192.168.1.23"; info.volume=cfg::kDefaultVolume;
    }
    void go(int p){
        p=(p+pages::PAGE_COUNT)%pages::PAGE_COUNT;
        if(p==page)return;
        page=pages::PageId(p);
        tankView().clear_cursor();
    }
    void command(int k){
        if(k>='1' && k<='5'){go(k-'1'); return;}
        switch(k){
            case ' ':
                if(page==pages::PAGE_WEATHER)previewSky(skySample+1);
                if(page==pages::PAGE_BATTERY)previewPower(powerSample+1);
                if(page==pages::PAGE_STATUS)info.status_fish=(info.status_fish+1)%std::max(1,tankView().fish_count());
                break;
            case 'p':go(page-1);break;
            case 'n':go(page+1);break;
            case 'b': inspect(-1);abyss.trigger_event();break;
            case 27:if(scene>0)inspect(0);break;
            case 'g': inspect(scene<0?0:-1); break;
            case '[': inspect(scene<=0?tank::INSPECTIONS:scene-1); break;
            case ']': inspect(scene==tank::INSPECTIONS?0:scene+1); break;
            case 'f':if(scene==0||scene==1)break;go(0);tankView().feed_handful();break;
            case '0':
                inspect(-1); abyss.begin_abyss(); info.status_fish=0; flip=0;
                break;
            case 'a':
                if(scene==0)break;
                if(scene==1){command('b');break;}
                if(scene>0){
                    if(abyss.add_fish(tank::newSpecies[scene-1]))inspect(-1);
                }else{go(0);tankView().add_fish();}
                break;
            case 'r':if(scene<0){go(0);tankView().remove_fish();}break;
            case 'e':if(scene<0){go(0);tankView().rescape();}break;
            case 'q':go(0);tankView().clear_water();break;
            case 'w':if(scene!=0 && scene!=1){go(0);tankView().stir();}break;
            case 'x':flip=(flip+1)%4;break;
        }
    }
    void frame(double dt){
        timespec stamp{};
        clock_gettime(CLOCK_REALTIME,&stamp);
        info.subsecond=stamp.tv_nsec*1.e-9f;
        time_t ts=stamp.tv_sec; struct tm local{};
        localtime_r(&ts,&local);
        info.year=1900+local.tm_year; info.mon=local.tm_mon+1; info.day=local.tm_mday;
        info.wday=local.tm_wday; info.hour=local.tm_hour; info.min=local.tm_min; info.sec=local.tm_sec;
        info.status_fish%=std::max(1,tankView().fish_count());
        t+=dt; tankView().step(dt);
        gfx::Canvas c{pixels}; c.reset_clip();
        pages::render_page(c,page,tankView(),info,t);
        gfx::transform_frame(pixels,out,flip); tankView().consume_events();
    }
    void writeRGBA(unsigned char* dest){
        for(uint16_t p:out){
            *dest++=(p>>11)*255/31; *dest++=((p>>5)&63)*255/63;
            *dest++=(p&31)*255/31; *dest++=255;
        }
    }
};
static Engine game;

@interface ScreenView : NSView {
    NSBitmapImageRep *bitmap;
    int x,y,x0,y0,px,py;
    double start,last,pending;
    NSInteger lastPage,lastScene;
    BOOL lastGarden;
    BOOL down,moved,volume,arrow;
}
@property NSSegmentedControl *pagesBar;
@property NSTextField *hint;
@property NSPopUpButton *picker;
@property NSButton *prevFish;
@property NSButton *nextFish;
@property NSButton *home;
@property NSButton *plusFish;
@property NSButton *feed;
@property NSButton *stir;
@property NSButton *reef;
@property NSButton *minusFish;
@end
@implementation ScreenView
- (instancetype)initWithFrame:(NSRect)rect {
    if((self=[super initWithFrame:rect])){
        bitmap=[[NSBitmapImageRep alloc] initWithBitmapDataPlanes:NULL pixelsWide:240 pixelsHigh:240
          bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace
          bytesPerRow:960 bitsPerPixel:32];
        last=now();
    }
    return self;
}
- (BOOL)acceptsFirstResponder{return YES;}
- (BOOL)acceptsFirstMouse:(NSEvent*)e{return YES;}
- (void)drawRect:(NSRect)rect {
    NSGraphicsContext.currentContext.imageInterpolation=NSImageInterpolationNone;
    [bitmap drawInRect:self.bounds];
}
- (void)tick:(NSTimer*)timer {
    if(game.flip){down=NO;pending=0;game.tankView().clear_cursor();}
    double stamp=now();
    if(down && game.scene!=0 && game.page==0 && (moved || stamp-start>.11))
        game.tankView().cursor_px(x,y,true,moved);
    if(pending && !down && stamp-pending>cfg::kDoubleTapMs*.001){
        if(game.page==0)game.tankView().click_at_px(px,py);
        pending=0;
    }
    game.frame(std::min(.1,stamp-last)); last=stamp;
    game.writeRGBA(bitmap.bitmapData);
    if(lastPage!=game.page || !self.hint.stringValue.length || lastScene!=game.scene || lastGarden!=game.abyss.garden()){
        lastPage=game.page;
        lastGarden=game.abyss.garden();
        lastScene=game.scene;
        [self.picker selectItemAtIndex:game.scene+1];
        self.home.title=lastScene<0 ? @"图鉴 G" : @"回缸 G";
        self.plusFish.title=lastScene==1 ? @"随机 A" : lastScene>0 ? @"放入 A" : @"加鱼 A";
        self.reef.enabled=lastScene<0;
        self.reef.title=lastGarden ? @"深海 E" : @"花园 E";
        self.stir.enabled=self.feed.enabled=lastScene!=0 && lastScene!=1;
        self.window.title=lastGarden ? @"幽光深海   ·   深海花园" : @"幽光深海   ·   无尽深海";
        if(lastScene>=0)self.window.title=[@"幽光深海   ·   " stringByAppendingString:self.picker.titleOfSelectedItem];
        self.pagesBar.selectedSegment=game.page;
        self.hint.stringValue=@[lastScene==0 ? @"点选放大  ·  下拉菜单有更多生物  ·  G 回缸" :
          lastScene==1 ? @"星尘鲸单向巡游  ·  A 手动触发随机事件  ·  Esc 返回图鉴" :
          lastScene>0 ? (game.abyss.fish_count()>=tank::Tank::MAX_FISH ? @"鱼缸已满  ·  G 回缸后可减鱼" : @"Esc 返回图鉴  ·  A 放入鱼缸  ·  G 回到鱼缸") :
          lastGarden ? @"E 无尽深海  ·  B 随机事件  ·  双击投喂  ·  长按互动  ·  0 重置" : @"E 深海花园  ·  B 随机事件  ·  双击投喂  ·  长按互动  ·  0 重置",
          @"点击两侧或按空格切换生物  ·  点击底部回缸",
          @"空格切换天气示例  ·  单击返回鱼缸",
          @"使用 Mac 本地时间  ·  单击返回鱼缸",
          @"空格切换电量示例  ·  拖动调音量  ·  预览无声"][game.page];
    }
    self.plusFish.enabled=game.scene==1 || (game.scene!=0 && (game.scene>0?game.abyss:game.tankView()).fish_count()<tank::Tank::MAX_FISH);
    self.minusFish.enabled=game.scene<0 && game.tankView().fish_count()>1;
    self.needsDisplay=YES;
}
- (void)point:(NSEvent*)e {
    NSPoint pt=[self convertPoint:e.locationInWindow fromView:nil];
    x=std::clamp(int(pt.x*240/self.bounds.size.width),0,239);
    y=239-std::clamp(int(pt.y*240/self.bounds.size.height),0,239);
    gfx::transform_point(x,y,game.flip);
}
- (void)mouseDown:(NSEvent*)e {
    if(game.flip){pending=0;down=NO;return;}
    [self.window makeFirstResponder:self]; [self point:e];
    x0=x; y0=y; down=YES; moved=NO; start=now();
    volume=game.page==4 && pages::battery_volume_hit(x,y);
    if(volume)game.info.volume=pages::battery_volume_from_px(x);
    int dir=game.page==1?pages::status_btn_hit(x,y):0;
    arrow=dir!=0;

}
- (void)mouseDragged:(NSEvent*)e {
    if(game.flip){pending=0;down=NO;return;}
    [self point:e];
    if((x-x0)*(x-x0)+(y-y0)*(y-y0)>144)moved=YES;
    if(volume)game.info.volume=pages::battery_volume_from_px(x);
}
- (void)mouseUp:(NSEvent*)e {
    if(game.flip){pending=0;down=NO;return;}
    [self mouseDragged:e]; down=NO; game.tankView().clear_cursor();
    if(volume)return;
    double stamp=now(),duration=stamp-start;
    if(duration<=.6 && abs(x-x0)>=36 && abs(x-x0)>abs(y-y0)){
        game.go(game.page+(x<x0?1:-1)); pending=0; return;
    }
    if(moved || duration>cfg::kTapMaxMs*.001)return;
    if(arrow && game.page==pages::PAGE_STATUS){
        int dir=pages::status_btn_hit(x0,y0);
        int n=std::max(1,game.tankView().fish_count());
        game.info.status_fish=(game.info.status_fish+n+dir)%n;
        return;
    }
    if(game.page){game.go(0);pending=0;return;}
    if(game.scene==1)return;
    if(game.scene==0){pending=0;game.inspect(tank::gridScene[x/120+2*(y/120)]);return;}
    if(pending && stamp-pending<=cfg::kDoubleTapMs*.001 &&
       (x-px)*(x-px)+(y-py)*(y-py)<=cfg::kDoubleTapDistPx*cfg::kDoubleTapDistPx){
        game.tankView().feed_at_px(x,y);pending=0;
    } else {px=x;py=y;pending=stamp;}
}
- (void)choose:(NSPopUpButton*)sender {
    pending=0;game.inspect(int(sender.indexOfSelectedItem)-1);
    [self.window makeFirstResponder:self];
}
- (void)selectPage:(NSSegmentedControl*)sender {
    pending=0;game.go((int)sender.selectedSegment);[self.window makeFirstResponder:self];
}
- (void)action:(NSButton*)sender {
    pending=0;game.command((int)sender.tag);[self.window makeFirstResponder:self];
}
- (void)keyDown:(NSEvent*)e {
    if(e.isARepeat)return;
    if(!e.charactersIgnoringModifiers.length)return; int k=[e.charactersIgnoringModifiers.lowercaseString characterAtIndex:0];
    if(e.keyCode==33)k='[';if(e.keyCode==30)k=']';
    if(e.keyCode==123)k='p';if(e.keyCode==124)k='n';
    pending=0;game.command(k);
}
@end
@interface AppDelegate : NSObject<NSApplicationDelegate>
@property NSWindow *window;
@end
@implementation AppDelegate
- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication*)sender{return YES;}
- (void)applicationDidFinishLaunching:(NSNotification*)note {
    NSMenu *bar=[NSMenu new], *menu=[NSMenu new];
    NSMenuItem *first=[bar addItemWithTitle:@"" action:nil keyEquivalent:@""];
    first.submenu=menu;
    [menu addItemWithTitle:@"隐藏赛博鱼缸" action:@selector(hide:) keyEquivalent:@"h"];
    [menu addItemWithTitle:@"关闭窗口" action:@selector(performClose:) keyEquivalent:@"w"];
    [menu addItemWithTitle:@"退出赛博鱼缸" action:@selector(terminate:) keyEquivalent:@"q"];
    NSApp.mainMenu=bar;
    CGFloat side=NSScreen.mainScreen.visibleFrame.size.height>690?480:360;
    CGFloat width=512, left=(width-side)/2;
    self.window=[[NSWindow alloc]initWithContentRect:NSMakeRect(0,0,width,side+164)
        styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskMiniaturizable
        backing:NSBackingStoreBuffered defer:NO];
    self.window.releasedWhenClosed=NO;
    self.window.title=@"赛博鱼缸   ·   幽光深海";
    self.window.appearance=[NSAppearance appearanceNamed:NSAppearanceNameDarkAqua];
    self.window.backgroundColor=[NSColor colorWithSRGBRed:.025 green:.089 blue:.112 alpha:1];
    NSView *root=self.window.contentView;
    ScreenView *view=[[ScreenView alloc]initWithFrame:NSMakeRect(left,148,side,side)];
    [root addSubview:view];
    view.picker=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(59,108,225,31) pullsDown:NO];
    [view.picker addItemWithTitle:@"我的幽光鱼缸"];
    [view.picker addItemWithTitle:@"浮游图鉴 · 四种"];
    for(int i=0;i<tank::INSPECTIONS;i++){
        NSString *name=[NSString stringWithUTF8String:tank::abyss_label(tank::newSpecies[i])];
        [view.picker addItemWithTitle:[NSString stringWithFormat:@"%02d   %@",i+1,name]];
    }
    view.picker.target=view;view.picker.action=@selector(choose:);
    [root addSubview:view.picker];
    auto makeControl=[&](NSString* label,int key,int x,int w){
        NSButton *b=[NSButton buttonWithTitle:label target:view action:@selector(action:)];
        b.bezelStyle=NSBezelStylePush;b.tag=key;b.frame=NSMakeRect(x,108,w,31);
        [root addSubview:b];return b;
    };
    view.prevFish=makeControl(@"‹",'[',11,49);
    view.nextFish=makeControl(@"›",']',284,49);
    view.home=makeControl(@"回缸 G",'g',333,85);
    makeControl(@"随机 B",'b',418,85);
    view.pagesBar=[NSSegmentedControl segmentedControlWithLabels:@[@"鱼缸",@"状态",@"天气",@"时间",@"电量"]
      trackingMode:NSSegmentSwitchTrackingSelectOne target:view action:@selector(selectPage:)];
    view.pagesBar.frame=NSMakeRect(13,72,486,30);
    view.pagesBar.segmentDistribution=NSSegmentDistributionFillEqually;
    [root addSubview:view.pagesBar];
    NSArray *labels=@[@"投喂 F",@"重置 0",@"加鱼 A",@"减鱼 R",@"搅水 W",@"换景 E"];
    const char *commands="f0arwe";
    for(int i=0;i<6;i++){
        NSButton *b=[NSButton buttonWithTitle:labels[i] target:view action:@selector(action:)];
        b.tag=commands[i]; b.frame=NSMakeRect(11+81*i,36,85,32);
        b.font=[NSFont systemFontOfSize:13]; b.bezelStyle=NSBezelStylePush;
        [root addSubview:b];
        if(i==0)view.feed=b;if(i==4)view.stir=b;if(i==5)view.reef=b;
        if(i==2)view.plusFish=b; if(i==3)view.minusFish=b;
    }
    view.hint=[NSTextField labelWithString:@""];
    view.hint.textColor=[NSColor colorWithSRGBRed:.6 green:.82 blue:.81 alpha:1];
    view.hint.alignment=NSTextAlignmentCenter;
    view.hint.frame=NSMakeRect(0,10,width,20);[root addSubview:view.hint];
    [view tick:nil];
    NSTimer *timer=[NSTimer timerWithTimeInterval:1./cfg::kFps target:view selector:@selector(tick:) userInfo:nil repeats:YES];
    [NSRunLoop.mainRunLoop addTimer:timer forMode:NSRunLoopCommonModes];
    [self.window center];[self.window makeKeyAndOrderFront:nil];[self.window makeFirstResponder:view];
    [NSApp activate];
}
@end
int main(int argc,char **argv){
    @autoreleasepool {
        if(argc==2 && !strcmp(argv[1],"--reel")){
            // Fixed example time for the animated four-page contact sheet.
            unsigned char rgba[240*240*4];
            for(int i=0;i<120;i++){
                float t=.05f*i;
                game.abyss.step(.05f);
                game.info.year=2026; game.info.mon=12;game.info.day=24;game.info.wday=4;
                game.info.hour=21; game.info.min=37; game.info.sec=8+int(t); game.info.subsecond=t-int(t);
                if(i==60){game.info.status_fish=1;game.previewSky(5);game.previewPower(1);}
                for(int j=1;j<=4;j++){
                    gfx::Canvas c{game.out};c.reset_clip();
                    pages::render_page(c,pages::PageId(j),game.abyss,game.info,t+1.6f);
                    game.writeRGBA(rgba);
                    if(fwrite(rgba,1,sizeof(rgba),stdout)!=sizeof(rgba))return 1;
                }
            }
            return 0;
        }
        if(argc==2 && !strcmp(argv[1],"--samples")){
            auto save=[](const std::string& name,int page,float t){
                game.go(page);
                game.frame(1.f/30);
                game.info.hour=21;game.info.min=37;game.info.sec=9;game.info.subsecond=.4f;
                game.info.year=2026;game.info.mon=12;game.info.day=24;game.info.wday=4;
                gfx::Canvas c{game.out}; c.reset_clip();
                pages::render_page(c,game.page,game.tankView(),game.info,t);
                unsigned char buf[240*240*4];game.writeRGBA(buf);
                FILE *f=fopen((name+".rgba").c_str(),"wb");assert(f);
                fwrite(buf,1,sizeof(buf),f);fclose(f);
            };
            for(int i=1;i<5;i++)save("page"+std::to_string(i),i,1.6f);
            for(int i=0;i<tank::INSPECTIONS;i++){
                game.inspect(i+1);
                save("animal"+std::to_string(i),1,2.7f);
            }
            int j=0;
            for(int k:{0,1,3,45,65,71,95}){
                game.info.wx_code=k;game.info.wx_is_day=j<2;
                game.info.wx_text=k==0?"晴":k==1?"多云":k==3?"阴":k==45?"雾":k==65?"大雨":k==71?"小雪":"雷雨";
                save("sky"+std::to_string(j++),2,2.65f);
            }
            j=0;
            for(int b:{10,25,50,80,100}){
                game.info.bat_pct=b;game.info.charging=b==80;
                save("power"+std::to_string(j++),4,1.2f);
            }
            return 0;
        }
        if(argc==2 && !strcmp(argv[1],"--test")){
            // Check the first frame after every page change, including rapid reversal.
            {
                Engine preview;
                tank::Tank uninterrupted;
                uninterrupted.begin_abyss();
                uint16_t expected[240*240]{};
                gfx::Canvas direct{expected}; direct.reset_clip();
                for(int from=0;from<pages::PAGE_COUNT;from++){
                    for(int to=0;to<pages::PAGE_COUNT;to++){
                        if(from==to)continue;
                        preview.go(from);
                        preview.frame(1./30);
                        uninterrupted.step(1.f/30);
                        preview.command('1'+to);
                        preview.frame(1./30);
                        uninterrupted.step(1.f/30);
                        pages::render_page(direct,pages::PageId(to),uninterrupted,preview.info,preview.t);
                        assert(preview.page==to && !memcmp(preview.pixels,expected,sizeof(expected)));
                    }
                }
                preview.go(0); preview.command('p'); assert(preview.page==pages::PAGE_BATTERY);
                preview.command('n'); assert(preview.page==pages::PAGE_TANK);
                preview.command('w'); assert(preview.tankView().consume_events().stir==1);
                puts("All 20 page changes show the full destination on frame one. Manual stir verified.");
            }
            {
                Engine e;
                e.go(pages::PAGE_STATUS);
                e.command(' ');assert(e.info.status_fish==1);
                assert(pages::status_btn_hit(22,92)==-1 && pages::status_btn_hit(220,92)==1);
                assert(!pages::status_btn_hit(80,201));
                e.go(pages::PAGE_WEATHER);
                for(int i=0;i<9;i++){e.command(' '); e.frame(.033);}
                assert(e.skySample==0);
                e.go(pages::PAGE_BATTERY);
                for(int i=0;i<6;i++){e.command(' '); e.frame(.033);}
                assert(!e.powerSample);
                assert(pages::battery_volume_hit(120,215)&&!pages::battery_volume_hit(120,180));
                assert(pages::battery_volume_from_px(99)==0 && pages::battery_volume_from_px(211)==100);
                assert(pages::battery_volume_from_px(155)==50);
            }
            unsigned char buf[240*240*4];
            assert(game.tankView().fish_count()==2);
            assert(game.tankView().fish_species(0)==tank::SP_GLIDER);
            assert(game.tankView().fish_species(1)==tank::SP_JELLY);
            game.tankView().feed_at_px(78,85);
            for(int i=0;i<90;i++)game.frame(1./30);
            assert(game.tankView().sat_avg()>72);
            game.command('a');assert(game.tankView().fish_count()==3);
            game.command('r');assert(game.tankView().fish_count()==2);
            assert(!strcmp(game.tankView().fish_name(0),"幽蓝蝠鲼"));
            for(int i=0;i<60;i++)game.frame(1./30);
            auto dump=[&](const char *name){
                game.writeRGBA(buf); FILE *f=fopen(name,"wb");assert(f);
                fwrite(buf,1,sizeof(buf),f);fclose(f);
            };
            // A clean tank frame must match the unadorned simulation, even during inputs.
            auto checkTank=[&](){
                uint16_t bare[240*240]{};
                gfx::Canvas canvas{bare}; canvas.reset_clip();
                game.tankView().render(canvas);
                assert(game.page==pages::PAGE_TANK && !memcmp(game.pixels,bare,sizeof(bare)));
            };
            auto statusFrame=[&](const char *name){
                game.command('2');
                game.frame(1./30);
                dump(name);
                game.command('1'); game.frame(1./30); checkTank();
            };
            dump("abyss.rgba"); checkTank();
            statusFrame("abyss-status.rgba");
            for(int k:std::string("aaaarrrr23451weqx0")){
                game.command(k);for(int i=0;i<60;i++)game.frame(1./30);
            }
            assert(game.flip==0 && game.tankView().fish_count()==2);
            for(int k:std::string("fareqw1fareqw1")){
                game.command(k);
                for(int i=0;i<12;i++){game.frame(1./30);checkTank();}
            }
            game.command('0');game.command('g');
            assert(game.scene==0 && game.tankView().fish_count()==tank::GRID_COUNT);
            for(int j=0;j<tank::GRID_COUNT;j++)
                assert(game.tankView().fish_species(j)==tank::newSpecies[tank::gridScene[j]-1]);
            game.frame(.033);checkTank();dump("gallery.rgba");
            game.inspect(tank::sceneFor(tank::SP_JELLY));game.command(27);assert(game.scene==0);
            for(int i=1;i<=tank::INSPECTIONS;i++){
                if(game.abyss.fish_count()==tank::Tank::MAX_FISH)game.command('0');
                game.inspect(i);
                if(i==tank::sceneFor(tank::SP_WHALE)){
                    assert(game.tankView().fish_count()==0 && game.tankView().whale_active());
                }else{
                    assert(game.tankView().fish_count()==1);
                    assert(game.tankView().fish_species(0)==tank::newSpecies[i-1]);
                }
                for(int j=0;j<180;j++)game.frame(1./30);
                checkTank();
                std::string file="species"+std::to_string(i)+".rgba";
                statusFrame(file.c_str());
                int count=game.abyss.fish_count()+(i!=1);
                game.command('a');
                assert(game.scene==-1 && game.abyss.fish_count()==count);
                if(i==1)assert(game.abyss.event_serial()==1);
                else assert(game.abyss.fish_species(count-1)==tank::newSpecies[i-1]);
            }
            game.command('0');
            for(int i=0;i<7;i++)game.command('a');
            assert(game.abyss.fish_count()==5);
            const int residents[]={tank::SP_GLIDER,tank::SP_JELLY,tank::SP_COMB,
                                   tank::SP_FIREWORK,tank::SP_PHANTOM};
            for(int i=0;i<5;i++)assert(game.abyss.fish_species(i)==residents[i]);
            assert(!game.abyss.add_fish());
            puts("Five resident slots. Capacity and gallery verified.");
            assert(!game.abyss.garden());
            game.command('e');assert(game.abyss.garden());
            assert(game.abyss.call_whale());
            game.command('e');assert(!game.abyss.garden() && game.abyss.whale_active());
            game.command('e');assert(game.abyss.garden() && game.abyss.whale_active());
            assert(!game.abyss.call_whale());
            for(int i=0;i<19*30;i++){
                if(i==120)game.command('b');
                game.abyss.step(1.f/30);
            }
            assert(!game.abyss.whale_active() && game.abyss.fish_count()==5);
            tank::Tank fresh;fresh.begin_abyss();
            assert(!fresh.add_fish(14));
            assert(!fresh.add_fish(tank::SP_WHALE));
            fresh.configure_events(false,3);
            for(int i=0;i<6000;i++)fresh.step(.05f);
            assert(!fresh.whale_active() && fresh.event_serial()==0);
            fresh.configure_events(true,3);
            for(int i=0;i<59;i++)fresh.step(.05f);
            assert(fresh.event_serial()==0);fresh.step(.05f);
            assert(fresh.event_serial()==1);
            puts("Event timer, disable, manual and whale passage verified.");
            game.command('g');game.command(']');assert(game.scene==1);
            game.command('[');assert(game.scene==0);
            game.command('g');assert(game.abyss.fish_count()==5);
            game.command('f');
            for(int i=0;i<480;i++)game.frame(1./30);
            checkTank();dump("residents.rgba");
            game.command('0');
            assert(!game.abyss.garden() && !game.abyss.whale_active());
            game.command('e');
            for(int i=0;i<90;i++){game.frame(1./30);checkTank();}
            dump("garden.rgba");
            game.command('e');assert(!game.abyss.garden());
            puts("Bare tank pixels match for the deep tank, controls and return from status. All tests passed.");return 0;
        }
        if(argc==1)game.go(pages::PAGE_STATUS);
        if(argc==2 && !strcmp(argv[1],"--whale"))game.inspect(1);
        if(argc==2 && !strcmp(argv[1],"--gallery"))game.inspect(0);
        NSApplication *app=[NSApplication sharedApplication];
        [app setActivationPolicy:NSApplicationActivationPolicyRegular];
        __strong AppDelegate *delegate=[AppDelegate new];app.delegate=delegate;
        [app run];(void)delegate.window;
    }return 0;
}
