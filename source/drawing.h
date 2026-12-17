#ifndef LOL_DRAWING_H
#define LOL_DRAWING_H

/* Shared by owner-drawn controls. Coordinates are physical pixels. */
static inline RECT boxAt(int x,int y,int width,int height) {
    return (RECT){x,y,x+width,y+height};
}

#include "paint_layer.h"

/* Present the artwork, caption and focus cue in a single transfer. */
static void presentButton(const DRAWITEMSTRUCT *item,void (*paint)(const DRAWITEMSTRUCT *)) {
    if(IsRectEmpty(&item->rcItem)) return;
    PaintLayer frame=beginLayer(item->hDC,item->rcItem);
    DRAWITEMSTRUCT copy=*item;
    copy.hDC=frame.dc;
    SetBkMode(frame.dc,TRANSPARENT);
    paint(&copy);
    endLayer(frame);
}

static inline int labelWidth(HDC dc,HFONT face,const wchar_t *text) {
    SIZE result={0};
    HGDIOBJ saved=SelectObject(dc,face);
    GetTextExtentPoint32W(dc,text,(int)wcslen(text),&result);
    SelectObject(dc,saved);
    return result.cx;
}

static inline void labelLine(HDC dc,RECT box,HFONT face,COLORREF color,
                             const wchar_t *text,UINT align) {
    if(!text||box.right<=box.left||box.bottom<=box.top) return;
    HGDIOBJ old=SelectObject(dc,face);
    COLORREF oldInk=SetTextColor(dc,color);
    int oldMode=SetBkMode(dc,TRANSPARENT);
    DrawTextW(dc,text,-1,&box,DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|DT_NOPREFIX|align);
    SetTextColor(dc,oldInk);SetBkMode(dc,oldMode);
    SelectObject(dc,old);
}

static inline void gradient(HDC dc,RECT r,COLORREF start,COLORREF end,BOOL vertical) {
    if(r.right<=r.left||r.bottom<=r.top) return;
    TRIVERTEX v[2]={{r.left,r.top,GetRValue(start)*257,GetGValue(start)*257,GetBValue(start)*257,0},
                    {r.right,r.bottom,GetRValue(end)*257,GetGValue(end)*257,GetBValue(end)*257,0}};
    GRADIENT_RECT shape={0,1};
    if(!GdiGradientFill(dc,v,2,&shape,1,vertical?GRADIENT_FILL_RECT_V:GRADIENT_FILL_RECT_H))
        fillColor(dc,r,start);
}

static inline int clipRounded(HDC dc,RECT r,int diameter) {
    int saved=SaveDC(dc);
    if(!saved) return 0;
    if(diameter<=0) IntersectClipRect(dc,r.left,r.top,r.right,r.bottom);
    else {
        BeginPath(dc);
        RoundRect(dc,r.left,r.top,r.right,r.bottom,px(diameter),px(diameter));
        EndPath(dc);
        SelectClipPath(dc,RGN_AND);
    }
    return saved;
}

static inline void gradientPanel(HDC dc,RECT r,COLORREF a,COLORREF b,int diameter) {
    int saved=clipRounded(dc,r,diameter);
    if(!saved) {rounded(dc,r,a,a,diameter);return;}
    gradient(dc,r,a,b,FALSE);
    RestoreDC(dc,saved);
}

static inline void outline(HDC dc,RECT r,COLORREF color,int diameter,int thickness) {
    HPEN pen=CreatePen(PS_SOLID,max(1,thickness),color);
    if(!pen) return;
    HGDIOBJ op=SelectObject(dc,pen),ob=SelectObject(dc,GetStockObject(NULL_BRUSH));
    RoundRect(dc,r.left,r.top,r.right,r.bottom,px(diameter),px(diameter));
    SelectObject(dc,ob);SelectObject(dc,op);
    DeleteObject(pen);
}

static inline void lozenge(HDC dc,RECT r,COLORREF ink) {
    POINT points[]={{(r.left+r.right)/2,r.top},{r.right,(r.top+r.bottom)/2},
                    {(r.left+r.right)/2,r.bottom},{r.left,(r.top+r.bottom)/2}};
    HGDIOBJ oldPen=SelectObject(dc,GetStockObject(NULL_PEN));
    HGDIOBJ oldBrush=SelectObject(dc,GetStockObject(DC_BRUSH));
    COLORREF old=SetDCBrushColor(dc,ink);
    Polygon(dc,points,4);
    SetDCBrushColor(dc,old);
    SelectObject(dc,oldPen);SelectObject(dc,oldBrush);
}

/* The UI thread repeatedly shades cards with the same few ramps. Store a
   row or column per ramp in two small 32-bit surfaces (16 KiB in total).
   A frame with many covers can now reuse the same source DC and pixels. */
enum { RAMP_STEPS=128, RAMP_COUNT=16 };
typedef struct { COLORREF color; int from,to; } ShadeKey;
typedef struct {
    HDC dc;
    HBITMAP bitmap;
    HGDIOBJ old;
    DWORD *pixels;
    int count,next;
    ShadeKey keys[RAMP_COUNT];
} ShadeRamps;
static ShadeRamps shadeRamps[2];

static void releaseShades(void) {
    for(unsigned i=0;i<ARRAYSIZE(shadeRamps);i++){
        ShadeRamps *r=shadeRamps+i;
        if(r->old) SelectObject(r->dc,r->old);
        if(r->bitmap) DeleteObject(r->bitmap);
        if(r->dc) DeleteDC(r->dc);
        *r=(ShadeRamps){0};
    }
}

static BOOL createRamps(ShadeRamps *ramps,HDC target,BOOL vertical) {
    BITMAPINFO info={.bmiHeader={.biSize=sizeof(BITMAPINFOHEADER),
        .biWidth=vertical?RAMP_COUNT:RAMP_STEPS,.biHeight=vertical?-RAMP_STEPS:-RAMP_COUNT,
        .biPlanes=1,.biBitCount=32,.biCompression=BI_RGB}};
    ramps->dc=CreateCompatibleDC(target);
    if(ramps->dc) ramps->bitmap=CreateDIBSection(target,&info,DIB_RGB_COLORS,(void**)&ramps->pixels,NULL,0);
    if(ramps->bitmap) ramps->old=SelectObject(ramps->dc,ramps->bitmap);
    if(ramps->old) return TRUE;
    releaseShades();
    return FALSE;
}

static inline void shadeOverlay(HDC dc,RECT r,COLORREF color,int from,int to,BOOL vertical) {
    int w=r.right-r.left,h=r.bottom-r.top;
    if(w<=0||h<=0) return;
    ShadeRamps *ramps=&shadeRamps[vertical!=FALSE];
    if(!ramps->dc&&!createRamps(ramps,dc,vertical)) return;
    int slot=0;
    for(;slot<ramps->count;slot++){
        ShadeKey key=ramps->keys[slot];
        if(key.color==color&&key.from==from&&key.to==to) break;
    }
    if(slot==ramps->count){
        if(slot<RAMP_COUNT) ramps->count++;
        else {
            /* Do not overwrite pixels referenced by a queued GDI call. */
            GdiFlush();
            slot=ramps->next;
            ramps->next=(slot+1)%RAMP_COUNT;
        }
        ramps->keys[slot]=(ShadeKey){color,from,to};
        for(int i=0;i<RAMP_STEPS;i++){
            unsigned a=(unsigned)clamp(from+(to-from)*i/(RAMP_STEPS-1),0,255);
            DWORD premultiplied=(a<<24)|((GetRValue(color)*a/255)<<16)|
                                ((GetGValue(color)*a/255)<<8)|(GetBValue(color)*a/255);
            ramps->pixels[vertical?i*RAMP_COUNT+slot:slot*RAMP_STEPS+i]=premultiplied;
        }
    }
    GdiAlphaBlend(dc,r.left,r.top,w,h,ramps->dc,vertical?slot:0,vertical?0:slot,
                  vertical?1:RAMP_STEPS,vertical?RAMP_STEPS:1,
                  (BLENDFUNCTION){AC_SRC_OVER,0,255,AC_SRC_ALPHA});
}

#include "art_framing.h"
#endif
