#include "loops.h"
#include "gif_choice.h"
#include "gif_player.h"
#include "display_output.h"
#include "gif_asset.h"
#include <AnimatedGIF.h>
#include <new>
#include "theme.h"
#include <cstring>

namespace {
constexpr size_t builtinCount=Loops::count+sizeof(playlist)/sizeof(playlist[0]);
GifAsset uploaded={nullptr,0};
size_t currentClip=0;
int loopFrame=0;
int tileY=ClockGif::top;
AnimatedGIF *decoder = nullptr;
uint8_t *canvas = nullptr;
int w, h, outW, outH, left, top;
uint8_t bg;
constexpr int stride=320;
void clearTile() {
    for(int y=0;y<ClockGif::height;y++)
        memset(canvas+(tileY+y)*stride,bg,ClockGif::width);
}
// Map half-open source intervals to the same sample grid for every delta frame.
int edge(int src,int size,int output) { return (src*output+size-1)/size; }
uint32_t deadline;
bool rewindNext, firstLine, badFrame;
struct Frame {
    int x, y, width, height, disposal;
    uint8_t *backup;
} previous{};

void dispose() {
    for (int i=0; i<previous.height; ++i) {
        auto dst = canvas + (previous.y+i)*stride + previous.x;
        if (previous.disposal == 2) memset(dst, bg, previous.width);
        if (previous.backup) memcpy(dst, previous.backup+i*previous.width, previous.width);
    }
    free(previous.backup);
    previous = {};
}

void drawLineGif(GIFDRAW *d) {
    if (badFrame) return;
    if (d->iX<0 || d->iY<0 || d->iWidth<=0 || d->iHeight<=0 ||
        d->iWidth>w-d->iX || d->iHeight>h-d->iY || d->y<0 || d->y>=d->iHeight) {
        badFrame=true;
        return;
    }
    int x0=edge(d->iX,w,outW), x1=edge(d->iX+d->iWidth,w,outW);
    if (firstLine) {
        firstLine=false;
        int y0=edge(d->iY,h,outH), y1=edge(d->iY+d->iHeight,h,outH);
        previous={left+x0,top+y0,x1-x0,y1-y0,d->ucDisposalMethod,nullptr};
        if (!previous.width || !previous.height) { previous={}; return; }
        if (previous.disposal==3) {
            previous.backup=static_cast<uint8_t*>(malloc(previous.width*previous.height));
            if (!previous.backup) { badFrame=true; return; }
            for (int i=0;i<previous.height;++i)
                memcpy(previous.backup+i*previous.width,
                       canvas+(previous.y+i)*stride+previous.x,previous.width);
        }
    }
    int sy=d->iY+d->y;
    int row=edge(sy,h,outH);
    if(row>=outH || row*h/outH!=sy) return;
    auto dst=canvas+(top+row)*stride+left;
    for(int x=x0;x<x1;++x) {
        uint8_t index=d->pPixels[x*w/outW-d->iX];
        if (!d->ucHasTransparency || index!=d->ucTransparent)
            dst[x]=panel.color16to8(d->pPalette[index]);
    }
}
}

void stopGif() {
    free(previous.backup);
    previous={};
    if (decoder) decoder->close();
    delete decoder;
    decoder=nullptr;
    canvas=nullptr;
}

void setUploadedGif(const uint8_t *bytes,size_t length) {
    stopGif();
    uploaded={bytes,static_cast<int>(length)};
    currentClip=bytes?builtinCount:0;
}

void restoreGifChoice(){
    currentClip=GifChoice::restore(builtinCount,uploaded.bytes!=nullptr);
}

void saveGifChoice(){
    GifChoice::save(currentClip,builtinCount);
}

void nextGif() {
    stopGif();
    currentClip=(currentClip+1) % (builtinCount+(uploaded.bytes?1:0));
    saveGifChoice();
}

bool startGif(bool centered) {
    tileY=centered?centeredTop:ClockGif::top;
    stopGif();
    if(currentClip<Loops::count) {
        canvas=static_cast<uint8_t*>(tft.getPointer());
        loopFrame=0;
        deadline=millis();
        return canvas!=nullptr;
    }
    const auto &asset=currentClip==builtinCount?uploaded:playlist[currentClip-Loops::count];
    decoder=new(std::nothrow) AnimatedGIF();
    if (!decoder) return false;
    decoder->begin(GIF_PALETTE_RGB565_LE);
    if (!decoder->openFLASH(const_cast<uint8_t*>(asset.bytes),asset.size,drawLineGif)) {
        stopGif();
        return false;
    }
    w=decoder->getCanvasWidth();
    h=decoder->getCanvasHeight();
    // Composite only inside the active tile of the shared clock sprite.
    canvas=static_cast<uint8_t*>(tft.getPointer());
    if (!canvas || w<1 || w>320 || h<1 || h>240) { stopGif(); return false; }
    outW=w; outH=h;
    if(w>ClockGif::width || h>ClockGif::height) {
        if(w*ClockGif::height >= h*ClockGif::width) {
            outW=ClockGif::width;
            outH=(h*outW+w/2)/w;
        } else {
            outH=ClockGif::height;
            outW=(w*outH+h/2)/h;
        }
    }
    if(outW<1) outW=1;
    if(outH<1) outH=1;
    left=(ClockGif::width-outW)/2;
    top=tileY+(ClockGif::height-outH)/2;
    bg=panel.color16to8(getBgColor());
    clearTile();
    deadline=millis();
    rewindNext=false;
    return true;
}

bool tickGif(unsigned long now, bool &changed) {
    changed=false;
    if (static_cast<int32_t>(now-deadline)<0) return true;
    if(currentClip<Loops::count) {
        if(!canvas) return false;
        Loops::render(canvas+tileY*stride,stride,currentClip,loopFrame);
        loopFrame=(loopFrame+1)%32;
        deadline=now+80;
        changed=true;
        return true;
    }
    if(!decoder) return false;
    dispose();
    if (rewindNext) {
        decoder->reset();
        clearTile();
    }
    firstLine=true;
    badFrame=false;
    int ms=0;
    int result=decoder->playFrame(false,&ms);
    if (badFrame || result<0 || firstLine) return false;
    changed=true;
    rewindNext=result==0;
    deadline=now+(ms<20 ? 20 : ms);
    return true;
}

void presentGif() {
    panel.startWrite();
    panel.setAddrWindow(0,tileY,ClockGif::width,ClockGif::height);
    for(int y=tileY;y<tileY+ClockGif::height;++y)
        stream332(canvas+y*stride,ClockGif::width);
    panel.endWrite();
}
