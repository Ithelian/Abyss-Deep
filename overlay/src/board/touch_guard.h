#pragma once
#include <stdint.h>

// CST816 can pulse INT several times for a single contact. A short gap is
// still the same press. A lock discards the contact until a clean release.
struct TouchGuard {
    static bool locked(int transform, bool manual){return transform!=0 || manual;}
    enum Result { Block, Hold, Sample };
    uint32_t lastDown=0, lastFeed=0;
    bool waitRelease=false, fed=false;
    Result check(uint32_t now,bool lock,bool pressed,bool down){
        if(lock){waitRelease=true;lastDown=now;return Block;}
        if(waitRelease){
            if(pressed)lastDown=now;
            if(now-lastDown<240)return Block;
            waitRelease=false;
        }
        if(pressed)lastDown=now;
        if(!pressed && down && now-lastDown<54)return Hold;
        return Sample;
    }
    bool allowFeed(uint32_t now,uint32_t firstRelease,uint32_t secondDown){
        if(secondDown-firstRelease<40 || (fed && now-lastFeed<1800))return false;
        lastFeed=now;fed=true;return true;
    }
};
