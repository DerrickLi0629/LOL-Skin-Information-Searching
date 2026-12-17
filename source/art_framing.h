#ifndef LOL_ART_FRAMING_H
#define LOL_ART_FRAMING_H
#include "zoom_pixels.h"

/* The point belongs to a skin, not to its JPEG. Several team portraits
   share pixels, sometimes mirrored, but show different featured heroes.
   The target is a position inside the destination. Margins are soft goals:
   trim a little more near an edge without turning a cover into a close-up. */
typedef struct {
    int x,y,side,bottom,minimumZoom,maximumZoom,emphasis;
} ArtFraming;

static const ArtFraming framePlain  ={50,50, 0, 0,1000,1000,  0};
static const ArtFraming frameCard   ={51,32,27,56,1000,1430,100};
static const ArtFraming frameCover  ={50,31,20,54,1000,1320, 40};
static const ArtFraming frameCompact={68,45,24,30,1090,1350,100};
static const ArtFraming frameSeries ={65,43,24,30,1050,1320, 90};
static const ArtFraming frameRow    ={50,43,32,38,1210,1560,100};
static const ArtFraming frameStrip  ={50,43,28,36,1110,1430,100};

static inline RECT artFrame(int iw,int ih,int width,int height,int fx,int fy,
                            ArtFraming layout,int zoom) {
    if(iw<1||ih<1||width<1||height<1) return (RECT){0};
    int sw=max(1,min(iw,MulDiv(ih,width,height)));
    int sh=max(1,min(ih,MulDiv(iw,height,width)));
    int x=MulDiv(iw,fx,100),y=MulDiv(ih,fy,100);
    int zx=MulDiv(sw,10*layout.side,max(1,min(x,iw-x)));
    int zy=MulDiv(sh,10*layout.bottom,max(1,ih-y));
    int base=clamp(max(zx,zy),layout.minimumZoom,layout.maximumZoom);
    int ratio=MulDiv(base,max(1000,zoom),1000);
    sw=max(1,MulDiv(sw,1000,ratio));
    sh=max(1,MulDiv(sh,1000,ratio));
    x=clamp(x-sw*layout.x/100,0,iw-sw);
    y=clamp(y-sh*layout.y/100,0,ih-sh);
    return boxAt(x,y,sw,sh);
}

typedef struct { RECT dest,sample; POINT subject; } SkinFrame;

static inline SkinFrame skinFrame(int iw,int ih,RECT dest,int index,ArtFraming layout,int zoom) {
    SplashPoint p=skinFocus(index);
    int preferred=1000+MulDiv((int)p.emphasis-100,layout.emphasis,10);
    layout.minimumZoom=max(preferred,layout.minimumZoom);
    layout.maximumZoom=max(layout.minimumZoom,layout.maximumZoom);
    int w=dest.right-dest.left,h=dest.bottom-dest.top;
    RECT sample=artFrame(iw,ih,w,h,p.x,p.y,layout,zoom);
    POINT subject={dest.left,dest.top};
    if(!IsRectEmpty(&sample)){
        subject.x+=MulDiv(MulDiv(iw,p.x,100)-sample.left,w,sample.right-sample.left);
        subject.y+=MulDiv(MulDiv(ih,p.y,100)-sample.top,h,sample.bottom-sample.top);
    }
    return (SkinFrame){dest,sample,subject};
}

/* A face close to the bottom edge cannot move up by panning alone. In
   that case lift the artwork, cropping exactly the same number of pixels
   off the top at its current scale. End the fade on a solid caption. */
static inline void reserveCaption(SkinFrame *frame,int captionTop) {
    int height=frame->dest.bottom-frame->dest.top;
    int sh=frame->sample.bottom-frame->sample.top;
    if(height<2||sh<2) return;
    int limit=max(frame->dest.top+height*31/100,captionTop-height*14/100);
    int allowance=max(0,frame->dest.bottom-captionTop-height*6/100);
    int shift=clamp(frame->subject.y-limit,0,allowance);
    if(shift){
        frame->sample.top+=min(sh-1,MulDiv(sh,shift,height));
        frame->dest.bottom-=shift;
        frame->subject.y-=shift;
    }
}

static inline BOOL stretchArtFrame(HDC dc,HBITMAP bitmap,RECT dest,RECT sample) {
    if(!bitmap||IsRectEmpty(&dest)||IsRectEmpty(&sample)) return FALSE;
    HDC source=CreateCompatibleDC(dc);
    if(!source) return FALSE;
    HGDIOBJ old=SelectObject(source,bitmap);
    if(!old){DeleteDC(source);return FALSE;}
    int mode=SetStretchBltMode(dc,HALFTONE);
    POINT previous={0};
    SetBrushOrgEx(dc,0,0,&previous);
    BOOL ok=StretchBlt(dc,dest.left,dest.top,dest.right-dest.left,dest.bottom-dest.top,
                       source,sample.left,sample.top,sample.right-sample.left,
                       sample.bottom-sample.top,SRCCOPY);
    SetBrushOrgEx(dc,previous.x,previous.y,NULL);
    SetStretchBltMode(dc,mode);
    SelectObject(source,old);DeleteDC(source);
    return ok;
}

/* Both WIC artwork and our immutable thumbnails are top-down 32-bit DIBs.
   The crop keeps the parent's row stride. No resources are shared between
   the UI and the decoder while either is writing its own destination. */
static inline BOOL sampleArtCrop(BITMAP out,HBITMAP bitmap,RECT crop) {
#if defined(__x86_64__) || defined(_M_X64)
    BITMAP input={0};
    if(!bitmap||IsRectEmpty(&crop)||crop.left<0||crop.top<0||
       GetObjectW(bitmap,sizeof(input),&input)!=sizeof(input)||
       !input.bmBits||input.bmBitsPixel!=32||crop.right>input.bmWidth||crop.bottom>input.bmHeight)
        return FALSE;
    input.bmBits=(BYTE*)input.bmBits+(size_t)crop.top*input.bmWidthBytes+crop.left*4;
    input.bmWidth=crop.right-crop.left;
    input.bmHeight=crop.bottom-crop.top;
    if(input.bmWidth>3*out.bmWidth||input.bmHeight>3*out.bmHeight) return reduceArtPixels(out,input);
    return filterArtPixels(out,input,boxAt(0,0,out.bmWidth,out.bmHeight));
#else
    (void)out;(void)bitmap;(void)crop;
    return FALSE;
#endif
}

typedef struct {
    int width,height;
    RECT sample;
    DWORD *pixels;
} ArtRaster;

static HBITMAP artSurface(HDC dc,int w,int h) {
    BITMAPINFO info={.bmiHeader={.biSize=sizeof(BITMAPINFOHEADER),.biWidth=w,.biHeight=-h,
        .biPlanes=1,.biBitCount=32,.biCompression=BI_RGB}};
    void *pixels=NULL;
    HBITMAP bitmap=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&pixels,NULL,0);
    return bitmap?bitmap:CreateCompatibleBitmap(dc,w,h);
}

/* Retain exactly what was last presented in the outgoing surface, so an
   interrupted dissolve can reverse without a third buffer or a screen grab. */
static BOOL paintDissolve(HDC dc,HDC layer,HBITMAP outgoing,HBITMAP incoming,
                          int w,int h,int *opacity,int next) {
    if(!outgoing||!incoming||next<*opacity||next>255) return FALSE;
    HDC mix=CreateCompatibleDC(dc);
    if(!mix) return FALSE;
    HGDIOBJ saved=SelectObject(mix,outgoing);
    BOOL painted=FALSE;
    if(saved){
        if(next>*opacity){
            int delta=MulDiv(255,next-*opacity,255-*opacity);
            BLENDFUNCTION blend={AC_SRC_OVER,0,(BYTE)delta,0};
            if(dissolveArt(outgoing,incoming,w,h,delta)||
               GdiAlphaBlend(mix,0,0,w,h,layer,0,0,w,h,blend)) *opacity=next;
        }
        if(*opacity==next) painted=BitBlt(dc,0,0,w,h,mix,0,0,SRCCOPY);
        SelectObject(mix,saved);
    }
    DeleteDC(mix);
    return painted;
}

static BOOL copyArtPixels(HDC dc,RECT dest,const void *pixels) {
    int w=dest.right-dest.left,h=dest.bottom-dest.top;
    BITMAPINFO info={.bmiHeader={.biSize=sizeof(BITMAPINFOHEADER),.biWidth=w,.biHeight=-h,
                                .biPlanes=1,.biBitCount=32,.biCompression=BI_RGB}};
    return SetDIBitsToDevice(dc,dest.left,dest.top,w,h,0,0,0,h,pixels,&info,DIB_RGB_COLORS)!=0;
}

static inline BOOL drawArtFrame(HDC dc,HBITMAP bitmap,RECT dest,RECT sample) {
    int w=dest.right-dest.left,h=dest.bottom-dest.top;
    if(!bitmap||w<1||h<1||IsRectEmpty(&sample)) return FALSE;
#if defined(__x86_64__) || defined(_M_X64)
    if((uint64_t)w*h<=1048576){
        BITMAP out={.bmWidth=w,.bmHeight=h,.bmWidthBytes=w*4,.bmBitsPixel=32,
                    .bmBits=malloc((size_t)w*h*4)};
        BOOL copied=out.bmBits&&sampleArtCrop(out,bitmap,sample)&&copyArtPixels(dc,dest,out.bmBits);
        free(out.bmBits);
        if(copied) return TRUE;
    }
#endif
    return stretchArtFrame(dc,bitmap,dest,sample);
}

/* Preserve full compositions in the decoder, navigator and explicitly
   art-directed banners. Only presentation thumbnails use skinCrop. */
static inline BOOL artCrop(HDC dc,HBITMAP bitmap,int iw,int ih,RECT dest,
                           int xPercent,int yPercent,int zoom) {
    RECT sample=artFrame(iw,ih,dest.right-dest.left,dest.bottom-dest.top,
                         xPercent,yPercent,framePlain,zoom);
    return drawArtFrame(dc,bitmap,dest,sample);
}

static inline BOOL skinCrop(HDC dc,HBITMAP bitmap,int iw,int ih,RECT dest,
                            int index,ArtFraming layout,int zoom) {
    SkinFrame frame=skinFrame(iw,ih,dest,index,layout,zoom);
    return drawArtFrame(dc,bitmap,frame.dest,frame.sample);
}
#endif
