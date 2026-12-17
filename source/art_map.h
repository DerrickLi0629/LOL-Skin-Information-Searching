#ifndef LOL_ART_MAP_H
#define LOL_ART_MAP_H

/* A transient inset in the existing image surface. No additional window,
   separate image decode or screen readback is involved. */
enum { MAP_TIMER=5,MAP_FADE_TIMER=6 };
static struct {
    Motion fade;
    BOOL dragging,hot,left;
    POINT origin,pan;
    HBITMAP miniature;
    int width,height;
} artMap;

static RECT mapBox(RECT area) {
    int margin=px(16);
    int width=clamp((area.right-area.left)/6,px(116),px(196));
    int height=MulDiv(width,artView.art->height,artView.art->width);
    int maxH=(area.bottom-area.top)/3;
    if(height>maxH){
        height=maxH;
        width=MulDiv(height,artView.art->width,artView.art->height);
    }
    if(width<px(76)||width+margin*2>area.right-area.left) return (RECT){0};
    int x=artMap.left?area.left+margin:area.right-width-margin;
    return boxAt(x,area.bottom-height-margin,width,height);
}

static RECT mapArt(RECT area) {
    RECT r=mapBox(area);
    InflateRect(&r,-px(4),-px(4));
    return r;
}

static BOOL mapAllowed(void) {
    return artView.zoom>FIT_SCALE&&!artView.hidden&&!artView.toolsTrack.to&&
           !artView.toolsTrack.duration;
}

static void invalidateMap(HWND page) {
    RECT r=mapBox(artArea(page));
    if(!IsRectEmpty(&r)) InvalidateRect(page,&r,FALSE);
}

static void clearArtMap(HWND page) {
    KillTimer(page,MAP_TIMER);
    KillTimer(page,MAP_FADE_TIMER);
    BOOL release=artMap.dragging&&GetCapture()==page;
    if(artMap.miniature) DeleteObject(artMap.miniature);
    memset(&artMap,0,sizeof(artMap));
    if(release) ReleaseCapture();
}

static void mapFade(HWND page,BOOL visible) {
    retarget(&artMap.fade,visible?100:0,motionNow(),animateControls?(visible?130:185):0);
    if(artMap.fade.duration){
        if(!SetTimer(page,MAP_FADE_TIMER,MOTION_FRAME,NULL)) artMap.fade.duration=0;
    } else KillTimer(page,MAP_FADE_TIMER);
    invalidateMap(page);
}

static void showArtMap(HWND page) {
    if(!mapAllowed()){
        if(artMap.fade.to||artMap.fade.duration||artMap.miniature) clearArtMap(page);
        return;
    }
    if(!artMap.fade.to){
        if(!artMap.fade.duration){
            artMap.left=FALSE;
            if(artView.pinned){
                RECT r=mapBox(artArea(page));
                InflateRect(&r,px(12),px(12));
                if(PtInRect(&r,artView.pin)) artMap.left=TRUE;
            }
        }
        mapFade(page,TRUE);
    }
    if(!SetTimer(page,MAP_TIMER,1680,NULL)) mapFade(page,FALSE);
}

static void tickArtMap(HWND page,UINT_PTR timer) {
    if(timer==MAP_TIMER){
        if(artMap.dragging||artMap.hot) return;
        KillTimer(page,MAP_TIMER);
        mapFade(page,FALSE);
    } else if(timer==MAP_FADE_TIMER){
        if(!animateControls||motionDone(&artMap.fade,motionNow())){
            KillTimer(page,MAP_FADE_TIMER);
            artMap.fade.duration=0;
        }
        invalidateMap(page);
    }
}

static BOOL pointInMap(HWND page,POINT pt) {
    if(!artMap.fade.to||!mapAllowed()) return FALSE;
    RECT rect=mapBox(artArea(page));
    return PtInRect(&rect,pt);
}

static void hoverArtMap(HWND page,BOOL hot) {
    if(artMap.hot==hot) return;
    if(hot){
        TRACKMOUSEEVENT leave={sizeof(leave),TME_LEAVE,page,0};
        hot=TrackMouseEvent(&leave);
    }
    artMap.hot=hot;
    if(!hot&&artMap.fade.to) showArtMap(page);
    invalidateMap(page);
}

static void moveArtMap(HWND page,POINT pt) {
    if(!artMap.dragging) return;
    RECT area=artArea(page),thumb=mapArt(area);
    if(IsRectEmpty(&thumb)) return;
    RECT image=placedArt(area,&artView);
    int x=artMap.pan.x-MulDiv(pt.x-artMap.origin.x,image.right-image.left,thumb.right-thumb.left);
    int y=artMap.pan.y-MulDiv(pt.y-artMap.origin.y,image.bottom-image.top,thumb.bottom-thumb.top);
    panLimits(area,artView.zoom,&x,&y);
    if(x==artView.panX&&y==artView.panY) return;
    artView.panX=artView.xTrack.to=x;
    artView.panY=artView.yTrack.to=y;
    SetRectEmpty(&artView.resizeImage);
    artView.frameDirty=TRUE;
    InvalidateRect(page,&area,FALSE);
}

static void grabArtMap(HWND page,POINT pt) {
    RECT area=artArea(page),thumb=mapArt(area);
    RECT sight=artMapSight(area,placedArt(area,&artView),thumb);
    if(IsRectEmpty(&sight)) return;
    SetCapture(page);
    if(GetCapture()!=page) return;
    artView.pinned=FALSE;
    artMap.dragging=TRUE;
    artMap.origin=PtInRect(&sight,pt)?pt:artCenter(sight);
    artMap.pan=(POINT){artView.panX,artView.panY};
    moveArtMap(page,pt);
    invalidateMap(page);
}

static void releaseArtMap(HWND page) {
    if(!artMap.dragging) return;
    artMap.dragging=FALSE;
    artMap.hot=FALSE;
    if(GetCapture()==page) ReleaseCapture();
    showArtMap(page);
    invalidateMap(page);
}

/* During a drag only the sight changes. Keep one small, undecorated
   copy for this image and this DPI, released on fit/resize/page change. */
static void drawMapImage(HDC dc,RECT thumb) {
    int w=thumb.right-thumb.left,h=thumb.bottom-thumb.top;
    if(artMap.miniature&&(w!=artMap.width||h!=artMap.height)){
        DeleteObject(artMap.miniature);
        artMap.miniature=NULL;
    }
    HDC cache=CreateCompatibleDC(dc);
    BOOL fresh=!artMap.miniature;
    if(fresh&&cache){
        artMap.miniature=CreateCompatibleBitmap(dc,w,h);
        artMap.width=w;
        artMap.height=h;
    }
    BOOL copied=FALSE,ready=FALSE;
    HGDIOBJ prior=cache&&artMap.miniature?SelectObject(cache,artMap.miniature):NULL;
    if(prior){
        ready=!fresh||artCrop(cache,artView.original,artView.art->width,artView.art->height,
                              boxAt(0,0,w,h),50,50,1000);
        if(ready) copied=BitBlt(dc,thumb.left,thumb.top,w,h,cache,0,0,SRCCOPY);
        SelectObject(cache,prior);
    }
    if(cache) DeleteDC(cache);
    if(!ready&&fresh&&artMap.miniature){
        DeleteObject(artMap.miniature);
        artMap.miniature=NULL;
    }
    if(!copied) artCrop(dc,artView.original,artView.art->width,artView.art->height,thumb,50,50,1000);
}

static void paintMapInset(HDC dc,RECT r,RECT thumb,RECT sight) {
    COLORREF night=RGB(6,14,25),ink=artMap.dragging||artMap.hot?RGB(255,227,165):RGB(237,245,255);
    rounded(dc,r,RGB(12,22,36),artMap.hot?ink:RGB(105,131,155),14);
    int saved=clipRounded(dc,thumb,8);
    drawMapImage(dc,thumb);
    int mask=SaveDC(dc);
    ExcludeClipRect(dc,sight.left,sight.top,sight.right,sight.bottom);
    shadeOverlay(dc,thumb,night,156,156,TRUE);
    RestoreDC(dc,mask);
    RECT outside=sight;
    InflateRect(&outside,px(1),px(1));
    outline(dc,outside,night,5,px(3));
    InflateRect(&sight,-px(1),-px(1));
    outline(dc,sight,ink,4,px(2));
    if(saved) RestoreDC(dc,saved);
}

static void buildArtMap(ArtInset *in,HDC dc,HDC frame,RECT bounds) {
    if(!mapAllowed()) return;
    int phase=motionValue(&artMap.fade,motionNow());
    if(phase<=0) return;
    RECT r=mapBox(bounds),thumb=mapArt(bounds);
    RECT sight=artMapSight(bounds,placedArt(bounds,&artView),thumb);
    if(IsRectEmpty(&sight)) return;
    HDC inset=beginArtInset(in,dc,frame,r,phase);
    if(!inset) return;
    OffsetRect(&thumb,-r.left,-r.top);OffsetRect(&sight,-r.left,-r.top);
    paintMapInset(inset,boxAt(0,0,r.right-r.left,r.bottom-r.top),thumb,sight);
}
#endif
