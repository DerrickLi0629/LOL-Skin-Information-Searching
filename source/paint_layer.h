#ifndef LOL_PAINT_LAYER_H
#define LOL_PAINT_LAYER_H

/* The UI thread presents one owner-drawn control at a time. Reuse its
   backing store, not its contents. The caller paints the entire dirty
   rectangle, and SaveDC protects all fonts, brushes and coordinate state.
   On reentry or allocation failure draw directly into the supplied DC. */
typedef struct {
    HDC dc,target;
    RECT dirty;
    int state;
} PaintLayer;

static HDC startSurface(HWND h,PAINTSTRUCT *ps,HDC printTarget) {
    if(!printTarget) return BeginPaint(h,ps);
    *ps=(PAINTSTRUCT){.hdc=printTarget};
    GetClientRect(h,&ps->rcPaint);
    return printTarget;
}

static void stopSurface(HWND h,PAINTSTRUCT *ps,HDC printTarget) {
    if(!printTarget) EndPaint(h,ps);
}

enum { LAYER_PIXELS=8*1024*1024 };
static struct {
    HDC dc;
    HBITMAP image;
    HGDIOBJ prior;
    int w,h;
    BOOL active,retire;
} paintStore;

static void clearPaintStore(void) {
    if(paintStore.active){paintStore.retire=TRUE;return;}
    if(paintStore.prior) SelectObject(paintStore.dc,paintStore.prior);
    if(paintStore.image) DeleteObject(paintStore.image);
    if(paintStore.dc) DeleteDC(paintStore.dc);
    memset(&paintStore,0,sizeof(paintStore));
}

static BOOL prepareLayer(HDC target,int w,int h) {
    if(paintStore.active||w<=0||h<=0) return FALSE;
    if(paintStore.prior&&w<=paintStore.w&&h<=paintStore.h) return TRUE;
    int width=(max(paintStore.w,w)+127)/128*128;
    int height=(max(paintStore.h,h)+63)/64*64;
    if((uint64_t)width*height>LAYER_PIXELS){width=w;height=h;}
    clearPaintStore();
    HDC dc=paintStore.dc=CreateCompatibleDC(target);
    if(dc) paintStore.image=CreateCompatibleBitmap(target,width,height);
    if(paintStore.image) paintStore.prior=SelectObject(dc,paintStore.image);
    if(!paintStore.prior){clearPaintStore();return FALSE;}
    paintStore.w=width;paintStore.h=height;
    paintStore.retire=(uint64_t)width*height>LAYER_PIXELS;
    return TRUE;
}

static PaintLayer beginLayer(HDC target,RECT dirty) {
    PaintLayer p={.dc=target,.target=target,.dirty=dirty};
    if(prepareLayer(target,dirty.right-dirty.left,dirty.bottom-dirty.top)){
        p.state=SaveDC(paintStore.dc);
        if(p.state){
            paintStore.active=TRUE;
            p.dc=paintStore.dc;
            SetWindowOrgEx(p.dc,dirty.left,dirty.top,NULL);
        } else clearPaintStore();
    }
    if(p.dc==p.target) p.state=SaveDC(target);
    if(p.state) IntersectClipRect(p.dc,dirty.left,dirty.top,dirty.right,dirty.bottom);
    return p;
}

static void endLayer(PaintLayer p) {
    if(p.state) RestoreDC(p.dc,p.state);
    if(p.dc!=p.target){
        RECT r=p.dirty;
        BitBlt(p.target,r.left,r.top,r.right-r.left,r.bottom-r.top,p.dc,0,0,SRCCOPY);
        paintStore.active=FALSE;
        if(paintStore.retire) clearPaintStore();
    }
}
#endif
