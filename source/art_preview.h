#ifndef LOL_ART_PREVIEW_H
#define LOL_ART_PREVIEW_H
#include "zoom_pixels.h"
#include "art_geometry.h"

/* This child page uses its own list of skin IDs. It must never change the
   selection or scroll position on the page the reader came from. */
enum { ART_THUMB=360,STRIP_COUNT=9, ART_PREV=351, ART_NEXT=352, ART_MINUS=353, ART_FIT=354, ART_PLUS=355,
       ART_PURE=356,ART_INFO=357,ART_TIMER=1, ART_SCALE_TIMER=2, ART_TOOLS_TIMER=3,ART_HINT_TIMER=4,
       ART_INFO_TIMER=9,ART_INFO_HEIGHT=84,ART_MS=185 };
typedef struct {
    int rows[SKIN_COUNT],count,index;
    const Splash *art;
    HBITMAP original,fitted,previous;
    ArtLight light;
    uint64_t started;
    int opacity,zoom,panX,panY,wheel;
    Motion scaleTrack,xTrack,yTrack;
    RECT lastArea,pinImage,resizeImage;
    POINT pin,resizeCenter;
    uint64_t pinTime;
    BOOL dragging,dragMoved,frameDirty,scaling,pinned;
    Motion toolsTrack,infoTrack;
    int hidden,info;
    BOOL pureHint,fromRelated;
    uint64_t hintStart;
    POINT dragOrigin,panOrigin;
} ArtPreview;

static ArtPreview artView;
static void refreshArtControls(HWND page);
static void changeArtTitle(HWND page);

/* Keep the filmstrip stationary while the optional reference row unfolds.
   Pure mode moves both out of sight, preserving the reader's choice. */
static int artRailTop(RECT client) {
    return client.bottom-mixPosition(px(artView.count>1?74:54),0,artView.hidden);
}

static RECT artArea(HWND page) {
    RECT body;GetClientRect(page,&body);
    body.top=mixPosition(px(64),0,artView.hidden);
    int height=mixPosition(0,px(ART_INFO_HEIGHT),artView.info);
    body.bottom=max(body.top,artRailTop(body)-mixPosition(height,0,artView.hidden));
    return body;
}

static RECT placedArt(RECT area,const ArtPreview *v) {
    RECT image=artAtScale(area,v->art->width,v->art->height,v->zoom);
    OffsetRect(&image,v->panX,v->panY);
    return image;
}

static void finishArtFade(HWND dialog,ArtPreview *view) {
    if(view->previous){
        KillTimer(dialog,ART_TIMER);
        DeleteObject(view->previous);
        view->previous=NULL;
    }
}

static void dropArtSurface(ArtPreview *view) {
    if(view->fitted){DeleteObject(view->fitted);view->fitted=NULL;}
}

static void clearArtMap(HWND page);

static void resetArtViewport(HWND page,ArtPreview *view) {
    clearArtMap(page);
    KillTimer(page,ART_SCALE_TIMER);
    if(GetCapture()==page) ReleaseCapture();
    view->dragging=view->scaling=view->pinned=FALSE;
    view->lastArea=artArea(page);
    SetRectEmpty(&view->resizeImage);
    view->wheel=0;
    view->zoom=FIT_SCALE;
    view->panX=view->panY=0;
    view->scaleTrack=(Motion){.to=FIT_SCALE};
    view->xTrack=view->yTrack=(Motion){0};
    refreshArtControls(page);
}

static void freeArtPreview(HWND page) {
    finishArtFade(page,&artView);
    dropArtSurface(&artView);
    if(artView.original) DeleteObject(artView.original);
    artView=(ArtPreview){0};
}

static void panLimits(RECT area,int zoom,int *x,int *y) {
    RECT centered=artAtScale(area,artView.art->width,artView.art->height,zoom);
    constrainArt(area,centered,x,y);
}

#include "art_inset.h"
#include "art_map.h"
#include "art_strip.h"

static void tickArtScale(HWND page,BOOL finish) {
    ArtPreview *v=&artView;
    if(!v->scaling) return;
    RECT area=artArea(page);
    uint64_t now=motionNow();
    BOOL done=finish||!animateControls||motionDone(&v->scaleTrack,now);
    int zoom=done?v->scaleTrack.to:motionValue(&v->scaleTrack,now);
    RECT base=artAtScale(area,v->art->width,v->art->height,zoom);
    int x,y;
    if(v->pinned){
        POINT pan=alignArt(v->pinImage,base,v->pin,v->pin);
        x=pan.x;y=pan.y;
    } else {
        x=done?v->xTrack.to:motionValue(&v->xTrack,now);
        y=done?v->yTrack.to:motionValue(&v->yTrack,now);
    }
    constrainArt(area,base,&x,&y);
    if(done){
        KillTimer(page,ART_SCALE_TIMER);
        v->scaling=FALSE;
        v->xTrack.to=x;v->yTrack.to=y;
        if(zoom==FIT_SCALE) v->pinned=FALSE;
    }
    if(v->zoom==zoom&&v->panX==x&&v->panY==y) return;
    v->zoom=zoom;v->panX=x;v->panY=y;
    showArtMap(page);
    v->frameDirty=TRUE;
    InvalidateRect(page,&area,FALSE);
}

static void startArtScale(HWND page) {
    BOOL running=artView.scaling;
    artView.scaling=TRUE;
    if(!animateControls||(!running&&!SetTimer(page,ART_SCALE_TIMER,MOTION_FRAME,NULL)))
        tickArtScale(page,TRUE);
}

/* A single timer lives through a wheel gesture. Do not defer the first visible
   motion indefinitely by resetting that timer for each fractional delta. */
static void zoomArt(HWND page,int target,const POINT *anchor) {
    ArtPreview *v=&artView;
    if(v->dragging||artMap.dragging) return;
    target=clamp(target,FIT_SCALE,MAX_SCALE);
    if(target==v->scaleTrack.to) return;
    RECT area=artArea(page);
    if(IsRectEmpty(&area)) return;
    tickArtScale(page,FALSE);
    POINT focus=anchor?*anchor:artCenter(area);
    uint64_t now=motionNow();
    if(!v->pinned||v->pin.x!=focus.x||v->pin.y!=focus.y||now-v->pinTime>650){
        v->pinImage=placedArt(area,v);
        v->pin=focus;
    }
    v->pinned=TRUE;
    SetRectEmpty(&v->resizeImage);
    v->pinTime=now;
    v->wheel=artWheelForZoom(target);
    if(v->previous){
        finishArtFade(page,v);
        InvalidateRect(page,&area,FALSE);
    }
    unsigned ms=anchor?135:160;
    v->scaleTrack=(Motion){now,v->zoom,target,ms};
    refreshArtControls(page);
    startArtScale(page);
}

static void stepArtZoom(HWND page,int direction,const POINT *anchor) {
    zoomArt(page,artNextZoom(artView.scaleTrack.to,direction),anchor);
}

static void panArtBy(HWND page,int dx,int dy) {
    ArtPreview *v=&artView;
    if(v->dragging||artMap.dragging) return;
    tickArtScale(page,v->pinned);
    if(v->zoom<=FIT_SCALE) return;
    RECT area=artArea(page);
    int x=v->xTrack.to+dx,y=v->yTrack.to+dy;
    panLimits(area,v->zoom,&x,&y);
    if(x==v->xTrack.to&&y==v->yTrack.to) return;
    uint64_t now=motionNow();
    v->pinned=FALSE;
    SetRectEmpty(&v->resizeImage);
    v->scaleTrack=(Motion){now,v->zoom,v->zoom,136};
    v->xTrack=(Motion){now,v->panX,x,136};
    v->yTrack=(Motion){now,v->panY,y,136};
    startArtScale(page);
}

static void resizeArt(HWND page,RECT area) {
    ArtPreview *v=&artView;
    if(!v->art||!v->zoom||IsRectEmpty(&area)||EqualRect(&area,&v->lastArea)) return;
    RECT prior=v->lastArea;
    clearArtMap(page);
    finishArtFade(page,v);
    dropArtSurface(v);
    KillTimer(page,ART_SCALE_TIMER);
    if(GetCapture()==page) ReleaseCapture();
    v->dragging=v->pinned=v->scaling=FALSE;
    int zoom=v->scaleTrack.to;
    RECT centered=artAtScale(area,v->art->width,v->art->height,zoom);
    /* During a resize, preserve a single reference point until the user
       zooms or pans again. Never accumulate rounding errors across WM_SIZE. */
    if(IsRectEmpty(&v->resizeImage)){
        v->resizeImage=placedArt(prior,v);
        v->resizeCenter=artCenter(prior);
    }
    POINT pan=alignArt(v->resizeImage,centered,v->resizeCenter,artCenter(area));
    int x=pan.x,y=pan.y;
    constrainArt(area,centered,&x,&y);
    v->zoom=zoom;v->panX=x;v->panY=y;
    v->xTrack.to=x;v->yTrack.to=y;
    v->lastArea=area;
}

static void moveArt(HWND page,POINT pt) {
    ArtPreview *v=&artView;
    if(!v->dragging) return;
    int dx=pt.x-v->dragOrigin.x,dy=pt.y-v->dragOrigin.y;
    if(!v->dragMoved&&abs(dx)<px(3)&&abs(dy)<px(3)) return;
    v->dragMoved=TRUE;
    v->pinned=FALSE;
    if(v->zoom<=FIT_SCALE) return;
    int x=v->panOrigin.x+dx,y=v->panOrigin.y+dy;
    RECT area=artArea(page);
    panLimits(area,v->zoom,&x,&y);
    if(x==v->panX&&y==v->panY) return;
    SetRectEmpty(&v->resizeImage);
    v->panX=v->xTrack.to=x;
    v->panY=v->yTrack.to=y;
    showArtMap(page);
    v->frameDirty=TRUE;
    InvalidateRect(page,&area,FALSE);
}

static void changePreview(HWND dialog,ArtPreview *view,int direction) {
    if(view->count<2) return;
    int next=(view->index+view->count+direction)%view->count;
    const Splash *art=findSplash(wcstoul(skins[view->rows[next]].id,NULL,10));
    HBITMAP bitmap=decodeSplash(art);
    if(!bitmap) return;
    DeleteObject(view->original);
    view->original=bitmap;
    view->light.ready=FALSE;
    view->art=art;
    view->index=next;
    /* On rapid paging, previous contains the most recently displayed frame.
       Keep it so a reversed transition begins at that exact image. */
    if(view->previous){
        if(view->fitted) DeleteObject(view->fitted);
    } else view->previous=view->fitted;
    view->fitted=NULL;
    view->opacity=0;
    if(view->previous){
        view->started=motionNow();
        if(!animateControls||!SetTimer(dialog,ART_TIMER,MOTION_FRAME,NULL)) finishArtFade(dialog,view);
    }
    resetArtViewport(dialog,view);
    changeArtTitle(dialog);
    InvalidateRect(dialog,NULL,FALSE);
}

static void paintArt(HDC dc,HBITMAP frame,RECT bounds,ArtPreview *view) {
    RECT destination=placedArt(bounds,view);
    int x=destination.left,y=destination.top;
    int w=destination.right-x,h=destination.bottom-y;
    if(x>0||y>0||destination.right<bounds.right||destination.bottom<bounds.bottom){
        if(!lightMargins(frame,view->original,&view->light,destination))
            fillColor(dc,bounds,RGB(7,12,20));
    }
    if(frame&&renderArtPixels(frame,view->original,destination)) return;
    HDC source=CreateCompatibleDC(dc);
    if(!source){fillColor(dc,bounds,RGB(7,12,20));return;}
    HGDIOBJ old=SelectObject(source,view->original);
    int saved=SaveDC(dc);
    IntersectClipRect(dc,0,0,bounds.right,bounds.bottom);
    SetStretchBltMode(dc,HALFTONE);
    SetBrushOrgEx(dc,0,0,NULL);
    /* Clip in source coordinates before scaling. Even the 4x case allocates
       only one viewport-sized destination bitmap. */
    int iw=view->art->width,ih=view->art->height;
    int l=clamp(MulDiv(-x,iw,w)-1,0,iw-1),t=clamp(MulDiv(-y,ih,h)-1,0,ih-1);
    int r=clamp(MulDiv(bounds.right-x,iw,w)+1,l+1,iw);
    int b=clamp(MulDiv(bounds.bottom-y,ih,h)+1,t+1,ih);
    int left=MulDiv(l,w,iw),top=MulDiv(t,h,ih);
    StretchBlt(dc,x+left,y+top,MulDiv(r,w,iw)-left,MulDiv(b,h,ih)-top,
               source,l,t,r-l,b-t,SRCCOPY);
    RestoreDC(dc,saved);
    SelectObject(source,old);
    DeleteDC(source);
}

static void buildPureHint(ArtInset *in,HDC dc,HDC frame,RECT bounds);

/* Scale once on each resize or page change. Intermediate frames only blend
   two equal-size surfaces without re-decoding the JPEG. */
static void paintArtFrame(HDC dc,RECT bounds,ArtPreview *view) {
    int w=bounds.right,h=bounds.bottom;
    if(w<1||h<1) return;
    HDC layer=CreateCompatibleDC(dc);
    if(!layer){paintArt(dc,NULL,bounds,view);return;}
    BOOL fresh=!view->fitted;
    if(fresh) view->fitted=artSurface(dc,w,h);
    if(!view->fitted){DeleteDC(layer);paintArt(dc,NULL,bounds,view);return;}
    HGDIOBJ old=SelectObject(layer,view->fitted);
    if(!old){DeleteDC(layer);paintArt(dc,NULL,bounds,view);return;}
    if(fresh||view->frameDirty){
        paintArt(layer,view->fitted,bounds,view);
        view->frameDirty=FALSE;
    }
    BOOL blended=FALSE;
    if(view->previous&&animateControls){
        unsigned phase=easeInOut(motionPhase(motionNow()-view->started,ART_MS));
        int next=MulDiv(255,(int)phase,MOTION_FULL);
        blended=paintDissolve(dc,layer,view->previous,view->fitted,w,h,&view->opacity,next);
    }
    if(!blended){
        ArtInset insets[2]={0};
        buildArtMap(insets,dc,layer,bounds);
        if(artView.pureHint) buildPureHint(insets+1,dc,layer,bounds);
        else buildStripHint(insets+1,dc,layer,bounds);
        presentArtInsets(dc,layer,bounds,insets,ARRAYSIZE(insets));
    }
    SelectObject(layer,old);
    DeleteDC(layer);
}

static BOOL registerPreviewSkin(int skin) {
    if(skin<0||skin>=SKIN_COUNT||artView.count>=SKIN_COUNT) return FALSE;
    if(!findSplash(wcstoul(skins[skin].id,NULL,10))) return FALSE;
    if(skin==selected) artView.index=artView.count;
    artView.rows[artView.count++]=skin;
    return TRUE;
}

static BOOL preparePreview(void) {
    if(selected<0||!currentSplash) return FALSE;
    artView=(ArtPreview){.index=-1,.art=currentSplash,.original=decodeSplash(currentSplash)};
    if(!artView.original) return FALSE;
    if(galleryActive()){
        for(int i=0;i<resultTotal;i++) registerPreviewSkin(resultOrder[i]);
    } else {
        int count=ListView_GetItemCount(hList);
        for(int i=0;i<count;i++) registerPreviewSkin(rowValue(i));
    }
    if(artView.index<0){artView.index=0;artView.count=1;artView.rows[0]=selected;}
    return TRUE;
}
#endif
