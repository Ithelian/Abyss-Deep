#pragma once
#include <stdint.h>
#include <string.h>

// A black-background frame only needs the union of the previous and
// current occupied tiles. Exact nonzero tests, no hashes or pixel thresholds.
struct TileTransfer {
    static constexpr int W=240,H=240,T=4,Cols=W/T,Rows=H/T;
    uint64_t previous[Rows]{};
    alignas(4) uint16_t strip[W*T];
    bool first=true;
    unsigned lastPixels=0;
    template<typename Send>
    void push(const uint16_t* pixels, Send send){
        uint64_t dirty[Rows];
        int tiles=0;
        // Four by four keeps the expensive black margins around tiny specks small.
        // Scan 30 bits at a time to use the S3's native 32-bit registers.
        for(int y=0;y<Rows;y++){
            uint64_t occupied=0;
            for(int half=0;half<2;half++){
                uint32_t bits=0;
                auto* p=pixels+y*T*W+half*120;
                for(int x=0;x<30;x++,p+=T){
                    uint32_t any=0;
                    #pragma GCC unroll 4
                    for(int row=0;row<4;row++){
                        uint32_t words[2];
#ifdef ESP32
                        __builtin_memcpy(words,__builtin_assume_aligned(p+W*row,4),8);
#else
                        __builtin_memcpy(words,p+W*row,8);
#endif
                        any|=words[0]|words[1];
                    }
                    if(any)bits|=1u<<x;
                }
                occupied|=uint64_t(bits)<<(half*30);
            }
            uint64_t mask=occupied|previous[y];
            // A four-pixel gap costs less than another address window.
            mask|=(mask<<1)&(mask>>1);
            dirty[y]=mask;
            tiles+=__builtin_popcountll(mask);
            previous[y]=occupied;
        }
        if(first || tiles>Rows*Cols*2/3){
            send(0,0,W,H,pixels);
            first=false;
            lastPixels=W*H;
            return;
        }
        lastPixels=0;
        for(int y=0;y<Rows;y++){
            uint64_t d=dirty[y];
            while(d){
                int start=__builtin_ctzll(d);
                int end=start+__builtin_ctzll(~(d>>start));
                d&=~uint64_t(0)<<end;
                int w=(end-start)*T;
                const uint16_t *src=pixels+(y*W+start)*T;
                if(w!=W){
                    for(int row=0;row<T;row++)memcpy(strip+row*w,src+row*W,w*sizeof(uint16_t));
                    src=strip;
                }
                send(start*T,y*T,w,T,src);
                lastPixels+=w*T;
            }
        }
    }
};

// Runs on a row are separated by at least one blank tile. Thus the upper
// bound is twenty windows per row, or one full-screen window for the fallback.
// A packet owns every byte the SPI writer will read, including black pixels.
struct ScreenPacket {
    struct Window {uint8_t x,y,w,h;};
    static constexpr int MaxWindows=TileTransfer::Rows*((TileTransfer::Cols+2)/3);
    Window window[MaxWindows];
    unsigned count;
    alignas(4) uint16_t data[TileTransfer::W*TileTransfer::H];
    void capture(TileTransfer& tiles,const uint16_t* frame){
        count=0;
        auto* dst=data;
        tiles.push(frame,[&](int x,int y,int w,int h,const uint16_t* pixels){
            window[count++]={uint8_t(x),uint8_t(y),uint8_t(w),uint8_t(h)};
            memcpy(dst,pixels,w*h*sizeof(uint16_t));
            dst+=w*h;
        });
    }
    template<class Send> void transmit(Send send) const {
        const uint16_t* src=data;
        for(unsigned i=0;i<count;i++){
            auto r=window[i];
            send(r.x,r.y,r.w,r.h,src);
            src+=r.w*r.h;
        }
    }
};
