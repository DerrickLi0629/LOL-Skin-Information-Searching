#ifndef LOL_SHELF_SURFACE_H
#define LOL_SHELF_SURFACE_H

/* One retained pair for the series viewport. Native buttons still own
   focus, names and keyboard actions. WM_PRINT, WM_PAINT and the timer all
   see the same pair of pages and the same already-sampled scroll offset. */
static void paintShelfSpread(HDC dc,int x,int y);
#include "shelf_present.h"

static void freeShelfSheet(ShelfSheet *sheet) {
    forgetShelfTexture(sheet);
    if(sheet->original) SelectObject(sheet->dc,sheet->original);
    if(sheet->bitmap) DeleteObject(sheet->bitmap);
    if(sheet->dc) DeleteDC(sheet->dc);
    *sheet=(ShelfSheet){0};
}

static void stopShelfMotion(HWND page) {
    if(shelf.mouseEntry&&GetCapture()==page) ReleaseCapture();
    shelf.mouseEntry=0;
    if(shelf.travel.active) RedrawWindow(page,NULL,NULL,RDW_INVALIDATE|RDW_ALLCHILDREN);
    KillTimer(page,SHELF_TIMER);
    KillTimer(page,SHELF_WARM);
    hideShelfCanvas();
    shelf.travel=(ShelfTravel){0};
    shelf.preparing=FALSE;
    freeShelfSheet(&shelf.front);
    freeShelfSheet(&shelf.next);
    cancelThumbnailPlan();
}

static BOOL newShelfSheet(HWND page,ShelfSheet *sheet) {
    int w=shelf.viewport.right-shelf.viewport.left,h=shelf.viewport.bottom-shelf.viewport.top;
    if(w<1||h<1||(uint64_t)w*h>LAYER_PIXELS) return FALSE;
    HDC screen=GetDC(page);
    if(!screen) return FALSE;
    sheet->dc=CreateCompatibleDC(screen);
    if(sheet->dc) sheet->bitmap=artSurface(screen,w,h);
    ReleaseDC(page,screen);
    if(sheet->bitmap) sheet->original=SelectObject(sheet->dc,sheet->bitmap);
    if(!sheet->original){freeShelfSheet(sheet);return FALSE;}
    SetBkMode(sheet->dc,TRANSPARENT);
    sheet->first=-1;
    return TRUE;
}

static void bindShelfSheet(ShelfSheet *sheet,int first) {
    if(first==sheet->first) return;
    forgetShelfTexture(sheet);
    sheet->first=first;
    sheet->drawn=sheet->transient=0;
    RECT r=shelf.viewport;
    OffsetRect(&r,-r.left,-r.top);
    fillColor(sheet->dc,r,C_PAGE);
}

static unsigned shelfMask(int first) {
    int count=min(shelf.grid.capacity,shelf.index.count-first);
    return (1u<<count)-1;
}

/* Prioritize the latest destination in the replaceable decoder plan.
   Speculation is bounded by the LRU and stops at the adjacent pages. */
static void planShelfArt(int first,int direction) {
    int keys[THUMB_LIMIT],n=0,step=shelf.grid.capacity;
    if(!step||!loader.thread) return;
    int order[]={first,first+direction*step,first-direction*step};
    for(int k=0;k<(direction?3:1);k++){
        if(order[k]<0||order[k]>=shelf.index.count) continue;
        for(int i=order[k];i<min(order[k]+step,shelf.index.count)&&n<THUMB_LIMIT-step;i++){
            int key=shelfEntry(i)->art;
            if(!findThumbnail(key)) keys[n++]=key;
        }
    }
    planThumbnails(keys,n,NULL,THUMB_GALLERY);
}

static void setupShelfSheets(HWND page) {
    freeShelfSheet(&shelf.front);
    freeShelfSheet(&shelf.next);
    if(!animateControls||shelf.grid.pages<=1) return;
    RECT rc;
    GetClientRect(page,&rc);
    shelf.viewport=(RECT){shelf.grid.track.left,shelf.grid.slots[0].top,
                          shelf.grid.track.right,rc.bottom-px(27)};
    if(newShelfSheet(page,&shelf.front)){
        bindShelfSheet(&shelf.front,shelf.grid.first);
        planShelfArt(shelf.grid.first,1);
        if(presenter.target) warmShelfPresenter(page);
        else if(!presenter.unavailable) SetTimer(page,SHELF_WARM,110,NULL);
    }
}

static void scheduleShelf(HWND page) {
    if(!shelf.preparing&&shelf.travel.active&&!shelf.travel.sliding)
        shelf.preparing=PostMessageW(page,SHELF_PREPARE,0,0);
}

static void refreshShelfArt(int skin) {
    for(int i=0;i<shelf.grid.shown;i++){
        const ShelfItem *item=shelfAt(i);
        if(!item||item->art!=skin) continue;
        if(shelf.travel.active) scheduleShelf(GetParent(shelf.tiles[i]));
        else {
            /* Keep the last complete tile available until the sharper
               cover is drawn. A wheel message may beat WM_PAINT. */
            shelf.front.transient|=1u<<i;
            InvalidateRect(shelf.tiles[i],NULL,FALSE);
        }
    }
}

static BOOL renderShelfSlot(ShelfSheet *sheet,int slot,const DRAWITEMSTRUCT *button,ButtonState state) {
    RECT r=shelf.grid.slots[slot];
    int x=r.left-shelf.viewport.left,y=r.top-shelf.viewport.top;
    int w=r.right-r.left,h=r.bottom-r.top;
    int save=SaveDC(sheet->dc);
    if(!save) return FALSE;
    forgetShelfTexture(sheet);
    SetViewportOrgEx(sheet->dc,x,y,NULL);
    IntersectClipRect(sheet->dc,0,0,w,h);
    DRAWITEMSTRUCT part={.CtlID=SHELF_FIRST+slot,.hDC=sheet->dc,.rcItem=boxAt(0,0,w,h)};
    if(button){part.hwndItem=button->hwndItem;part.itemState=button->itemState;}
    const ShelfItem *entry=shelfEntry(sheet->first+slot);
    drawShelfCard(&part,entry,state);
    RestoreDC(sheet->dc,save);
    unsigned bit=1u<<slot;
    sheet->drawn|=bit;
    DWORD_PTR data=0;
    BOOL sample=button&&GetWindowSubclass(button->hwndItem,buttonSubclass,1,&data)&&
                ((ButtonMotion *)data)->sampleKey!=0;
    if(state.hover||state.press||(part.itemState&ODS_FOCUS)||sample||!findThumbnail(entry->art))
        sheet->transient|=bit;
    else sheet->transient&=~bit;
    return TRUE;
}

static int shelfGutter(void) {
    int w=shelf.viewport.right-shelf.viewport.left;
    return max((w+63)/64,clamp(w/48,px(16),px(32)));
}

static PageSlices shelfSlices(void) {
    int w=shelf.viewport.right-shelf.viewport.left;
    const ShelfTravel *t=&shelf.travel;
    return pageSlices(w,shelfGutter(),t->phase,shelfDirection(t));
}

/* The only moving edges are the two sides of the viewport. A caption is
   never blended with a different name or cut independently of its cover. */
static void paintShelfSpread(HDC dc,int x,int y) {
    PageSlices r=shelfSlices();
    int w=shelf.viewport.right-shelf.viewport.left,h=shelf.viewport.bottom-shelf.viewport.top;
    int gap=w-r.oldWidth-r.newWidth;
    if(gap) fillColor(dc,boxAt(x+(shelfDirection(&shelf.travel)>0?r.oldWidth:r.newWidth),y,gap,h),C_PAGE);
    if(r.oldWidth) BitBlt(dc,x+r.oldX,y,r.oldWidth,h,shelf.front.dc,r.oldSource,0,SRCCOPY);
    if(r.newWidth) BitBlt(dc,x+r.newX,y,r.newWidth,h,shelf.next.dc,r.newSource,0,SRCCOPY);
}

static void paintShelfButton(const DRAWITEMSTRUCT *item) {
    if(item->CtlID<SHELF_FIRST){paintShelfTool(item);return;}
    int slot=item->CtlID-SHELF_FIRST;
    const ShelfItem *entry=shelfAt(slot);
    if(!entry){fillColor(item->hDC,item->rcItem,C_PAGE);return;}
    RECT box=shelf.grid.slots[slot];
    int x=box.left-shelf.viewport.left,y=box.top-shelf.viewport.top;
    if(shelf.travel.active){
        paintShelfSpread(item->hDC,-x,-y);
        return;
    }
    ButtonState state=buttonState(item->hwndItem,(item->itemState&ODS_SELECTED)!=0,FALSE);
    if(shelf.front.dc){
        unsigned bit=1u<<slot;
        BOOL update=!(shelf.front.drawn&bit)||(shelf.front.transient&bit)||
                    state.hover||state.press||(item->itemState&ODS_FOCUS);
        if((!update||renderShelfSlot(&shelf.front,slot,item,state))&&
           BitBlt(item->hDC,0,0,box.right-box.left,box.bottom-box.top,shelf.front.dc,x,y,SRCCOPY)) return;
    }
    drawShelfCard(item,entry,state);
}

/* In the GDI path the progress track, page number and cards must reach
   the window in a single BitBlt. Keep the toolbar and buttons untouched
   even when the counter changes exactly halfway through a turn. */
static void presentShelf(HWND page,BOOL counter) {
    if(presentShelfTextures(page)){
        updateShelfProgress(page,counter);
        return;
    }
    RECT r=shelf.viewport,track=shelf.grid.track,count=shelf.grid.counter;
    InflateRect(&track,0,px(3));
    RECT bounds={r.left,counter?count.top:r.top,r.right,track.bottom};
    HDC dc=GetDCEx(page,NULL,DCX_CACHE);
    if(!dc){
        RedrawWindow(page,&bounds,NULL,RDW_INVALIDATE|RDW_ALLCHILDREN);
        return;
    }
    int saved=SaveDC(dc);
    BOOL clipped=saved&&ExcludeClipRect(dc,r.left,r.bottom,r.right,track.top);
    if(clipped&&counter){
        clipped=ExcludeClipRect(dc,r.left,count.top,count.left,count.bottom)&&
                ExcludeClipRect(dc,count.right,count.top,r.right,count.bottom)&&
                ExcludeClipRect(dc,r.left,count.bottom,r.right,r.top);
    }
    PaintLayer frame=beginLayer(dc,clipped?bounds:r);
    paintShelfSpread(frame.dc,r.left,r.top);
    if(clipped){
        fillColor(frame.dc,track,C_PAGE);
        if(counter) fillColor(frame.dc,count,C_PAGE);
        paintShelfProgress(frame.dc);
    }
    endLayer(frame);
    if(saved) RestoreDC(dc,saved);
    ReleaseDC(page,dc);
    if(!clipped) updateShelfProgress(page,counter);
}

/* Behind the accelerated surface Windows retains the last GDI frame.
   Replace it before hiding the surface, so even a slow desktop compositor
   cannot expose the old page while the native controls catch up. */
static void commitShelf(HWND page) {
    if(!presenter.canvas||!IsWindowVisible(presenter.canvas)) return;
    RECT r=shelf.viewport;
    HDC dc=GetDCEx(page,NULL,DCX_CACHE);
    BOOL ok=dc&&BitBlt(dc,r.left,r.top,r.right-r.left,r.bottom-r.top,shelf.front.dc,0,0,SRCCOPY);
    if(dc) ReleaseDC(page,dc);
    hideShelfCanvas();
    if(!ok) RedrawWindow(page,&r,NULL,RDW_INVALIDATE|RDW_ALLCHILDREN);
}

static void finishShelf(HWND page,int direction) {
    KillTimer(page,SHELF_TIMER);
    shelf.travel=(ShelfTravel){0};
    commitShelf(page);
    if(!presenter.target&&!presenter.unavailable) SetTimer(page,SHELF_WARM,110,NULL);
    planShelfArt(shelf.grid.first,direction);
    for(int i=0;i<shelf.grid.shown;i++){
        HWND button=shelf.tiles[i];
        ButtonState state=buttonState(button,FALSE,FALSE);
        if((shelf.front.transient&(1u<<i))||state.hover||state.press||GetFocus()==button)
            InvalidateRect(button,NULL,FALSE);
    }
}

/* Build the target away from the visible buttons. Yield between short
   batches, and wait for loader notifications instead of polling a missing
   image. On a decode failure the standard artwork sample still has a label. */
static void prepareShelf(HWND page) {
    ShelfTravel *t=&shelf.travel;
    if(!t->active||t->sliding||t->want==t->from) return;
    if(!shelf.next.dc&&!newShelfSheet(page,&shelf.next)){stopShelfMotion(page);return;}
    bindShelfSheet(&shelf.next,t->want);
    uint64_t start=motionNow();
    BOOL expired=!loader.thread||start-t->lastInput>=SHELF_LOAD_MS;
    for(int i=0;i<shelf.grid.shown;i++){
        if(shelf.next.drawn&(1u<<i)) continue;
        if(!expired&&!findThumbnail(shelfAt(i)->art)) continue;
        if(!renderShelfSlot(&shelf.next,i,NULL,(ButtonState){0})){
            stopShelfMotion(page);
            return;
        }
        if(motionNow()-start>=4){
            scheduleShelf(page);
            break;
        }
    }
    uint64_t now=motionNow();
    if(shelf.next.drawn==shelfMask(t->want)&&shelfCanLaunch(t,now)) launchShelf(t,now);
}

static void tickShelf(HWND page) {
    ShelfTravel *t=&shelf.travel;
    if(!t->active) return;
    if(!animateControls||!IsWindowVisible(page)||IsIconic(GetAncestor(page,GA_ROOT))){
        stopShelfMotion(page);return;
    }
    if(!t->sliding){
        int before=t->lead;
        leadShelf(t,motionNow());
        if(before!=t->lead) presentShelf(page,FALSE);
        if(t->want==t->from&&!t->lead) finishShelf(page,1);
        else prepareShelf(page);
        return;
    }
    int first=shelfDisplayedFirst(t,shelf.grid.first);
    int direction=t->to>t->from?1:-1;
    BOOL done=advanceShelf(t,motionNow());
    if(done){
        if(t->from==shelf.next.first){
            ShelfSheet old=shelf.front;
            shelf.front=shelf.next;
            shelf.next=old;
        } else direction=-direction;
        shelf.next.drawn&=~shelf.next.transient;
    }
    presentShelf(page,first!=shelfDisplayedFirst(t,shelf.grid.first));
    if(done){
        if(t->active) scheduleShelf(page);
        else finishShelf(page,direction);
    }
}

static BOOL haveShelfFrame(void) {
    return shelf.front.dc&&(shelf.travel.active||shelf.front.drawn==shelfMask(shelf.grid.first));
}

static void changeShelfPage(HWND page,int direction) {
    if(!shelf.ready||!shelf.grid.capacity||!direction||shelf.composing) return;
    int anchor=shelfDestination(&shelf.grid,direction);
    if(anchor==shelf.grid.first) return;
    BOOL running=shelf.travel.active;
    BOOL slide=animateControls&&haveShelfFrame()&&IsWindowVisible(page)&&!IsIconic(GetAncestor(page,GA_ROOT))&&
               (running||SetTimer(page,SHELF_TIMER,MOTION_FRAME,NULL));
    if(slide){
        uint64_t now=motionNow();
        if(shelf.travel.sliding&&anchor!=shelf.travel.to&&!shelfSlices().newWidth)
            redirectUnseenShelf(&shelf.travel,now);
        aimShelf(&shelf.travel,shelf.grid.first,anchor,now);
    } else stopShelfMotion(page);
    shelf.anchor=anchor;
    shelf.restoredLine=0;
    layoutShelf(page,FALSE);
    if(shelf.travel.active){
        planShelfArt(anchor,0);
        scheduleShelf(page);
    }
}

static void wheelShelf(HWND page,int delta) {
    if(!shelf.ready||shelf.composing) return;
    int direction=shelfWheelStep(&shelf.wheel,delta);
    if(direction) changeShelfPage(page,direction);
}
#endif
