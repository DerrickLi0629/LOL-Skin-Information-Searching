#ifndef LOL_GALLERY_VIEW_H
#define LOL_GALLERY_VIEW_H
#include "gallery_surface.h"
#include "gallery_facts.h"

/* An alternate view of the same filtered results. The native list continues
   to own the selection, so keyboard, copy, preview and detail code all see
   the same skin, even after switching views or changing the sort order. */
enum { GALLERY_FRAME=1,GALLERY_HINT=2,GALLERY_ENTER_MS=250,GALLERY_SCROLL_MS=132 };
typedef struct {
    GalleryGrid grid;
    GalleryAnchor anchor;
    int scroll,active,hover,leaving,pressed,groupStart;
    int wheel,zoomWheel;
    int plannedFirst,plannedEnd,plannedDirection;
    int scrollbar,scrollbarDpi;
    BOOL measuring,tracking,animating,scrolling;
    uint64_t opened,revealUntil;
    Motion glide,hoverIn,hoverOut;
} GalleryState;
static GalleryState gallery={.active=-1,.hover=-1,.leaving=-1,.pressed=-1,.groupStart=-1};

static BOOL sizingWindow;

static BOOL liveGalleryResize(void) {
    return sizingWindow||(hDivider&&GetCapture()==hDivider);
}

static GalleryBox galleryArtworkBounds(int slot) {
    GalleryBox b=galleryBounds(gallery.grid,slot,gallery.scroll);
    if(gallery.grid.facts&&slot>=0&&slot<resultTotal&&resultOrder[slot]<SKIN_COUNT)
        b.bottom-=gallery.grid.facts;
    return liveGalleryResize()?galleryResizeBox(gallery.grid,b,scale,galleryLevel):b;
}

#include "result_toolbar.h"
#include "gallery_readout.h"

static RECT galleryItemRect(int index) {
    GalleryBox b=galleryBounds(gallery.grid,index,gallery.scroll);
    return (RECT){b.left,b.top,b.right,b.bottom};
}

static int galleryAt(POINT point) {
    return galleryHit(gallery.grid,gallery.scroll,point.x,point.y);
}

#include "gallery_density.h"

static RECT galleryPaintBox(int slot) {
    RECT r=galleryItemRect(slot);
    if(gallery.opened||densityFlow.direction){
        int padding=cardTravel();
        InflateRect(&r,padding,padding);
    }
    return r;
}

static void repaintGalleryItem(int slot) {
    if(!hGallery||slot<0||slot>=resultTotal) return;
    RECT r=galleryPaintBox(slot);
    if(r.bottom>0&&r.top<gallery.grid.height) InvalidateRect(hGallery,&r,FALSE);
}

static void stopGalleryMotion(void) {
    if(gallery.animating) KillTimer(hGallery,GALLERY_FRAME);
    densityFlow.started=0;
    gallery.animating=gallery.scrolling=FALSE;
    gallery.opened=gallery.revealUntil=0;
    gallery.hoverIn.duration=gallery.hoverOut.duration=0;
    gallery.leaving=-1;
}

static BOOL scheduleGalleryFrame(void) {
    if(gallery.animating) return TRUE;
    if(!animateControls||!hGallery||!IsWindowVisible(hGallery)||hWorkspace) return FALSE;
    gallery.animating=SetTimer(hGallery,GALLERY_FRAME,MOTION_FRAME,NULL)!=0;
    return gallery.animating;
}

static void beginGalleryMotion(void) {
    if(!galleryActive()||!resultTotal||GetCapture()==hDivider) return;
    if(scheduleGalleryFrame()){
        gallery.opened=motionNow();
        gallery.revealUntil=gallery.opened+GALLERY_ENTER_MS;
    }
    InvalidateRect(hGallery,NULL,FALSE);
}

static void refreshGalleryThumbnail(int skin) {
    if(!galleryActive()||skin<0||skin>=RESULT_LIMIT||!IsWindowVisible(hGallery)) return;
    int slot=resultSlots[skin];
    if(slot<0||slot>=resultTotal) return;
    RECT r=galleryPaintBox(slot);
    if(r.bottom<=0||r.top>=gallery.grid.height) return;
    if(!gallery.scrolling&&!liveGalleryResize()&&scheduleGalleryFrame()){
        uint64_t end=motionNow()+138;
        gallery.revealUntil=max(gallery.revealUntil,end);
    }
    InvalidateRect(hGallery,&r,FALSE);
}

static void clearGalleryHover(void) {
    repaintGalleryItem(gallery.hover);
    repaintGalleryItem(gallery.leaving);
    gallery.hover=gallery.leaving=-1;
    gallery.hoverIn=gallery.hoverOut=(Motion){0};
}

static void setGalleryHover(int slot) {
    if(slot==gallery.hover) return;
    uint64_t now=motionNow();
    int prior=motionValue(&gallery.hoverIn,now);
    int start=slot==gallery.leaving?motionValue(&gallery.hoverOut,now):0;
    repaintGalleryItem(gallery.leaving);
    gallery.leaving=gallery.hover;
    gallery.hover=slot;
    gallery.hoverOut=(Motion){now,prior,0,110};
    gallery.hoverIn=(Motion){now,start,slot<0?0:100,150};
    repaintGalleryItem(gallery.leaving);
    repaintGalleryItem(gallery.hover);
    if(!scheduleGalleryFrame()){
        gallery.hoverIn.duration=gallery.hoverOut.duration=0;
        gallery.leaving=-1;
    }
}

/* Request only what can be seen, plus a short runway in the direction
   of travel. Newly visible art goes ahead of speculative requests. */
static void planGallery(int direction,BOOL force) {
    GalleryGrid g=gallery.grid;
    if(!galleryActive()||!g.count||g.count!=resultTotal||!g.columns||hWorkspace||
       !IsWindowVisible(hGallery)) return;
    int first=galleryFirst(g,gallery.scroll,0);
    int end=galleryEnd(g,gallery.scroll,g.height);
    if(!force&&first==gallery.plannedFirst&&end==gallery.plannedEnd&&
       direction==gallery.plannedDirection) return;
    gallery.plannedFirst=first;
    gallery.plannedEnd=end;
    gallery.plannedDirection=direction;
    int wanted[THUMB_PLAN];
    SIZE sizes[THUMB_PLAN];
    unsigned count=0;
    int after=min(g.count,end+g.columns*(direction<0?1:3));
    int before=max(0,first-g.columns*(direction<0?3:1));
    if(liveGalleryResize()){before=first;after=end;}
    for(int pass=0;pass<3;pass++){
        int order=pass==0?0:pass==1?direction:-direction;
        int length=order==0?end-first:order>0?after-end:first-before;
        for(int n=0;n<length&&count<ARRAYSIZE(wanted);n++){
            int slot=order==0?first+n:order>0?end+n:first-1-n;
            int skin=resultOrder[slot];
            if(skin<0||skin>=SKIN_COUNT) continue;
            GalleryBox rect=galleryArtworkBounds(slot);
            int w=rect.right-rect.left,h=rect.bottom-rect.top;
            if(!findPoster(skin,w,h,posterStyle(skin,slot==gallery.active))&&!findThumbnail(skin)){
                sizes[count]=(SIZE){w,h};
                wanted[count++]=skin;
            }
        }
    }
    planThumbnails(wanted,count,liveGalleryResize()?NULL:sizes,THUMB_GALLERY);
}

static void finishGalleryResize(void) {
    if(!galleryActive()||!IsWindowVisible(hGallery)) return;
    planGallery(1,TRUE);
    InvalidateRect(hGallery,NULL,FALSE);
}

static void setGalleryScroll(int position) {
    position=gridClamp(position,0,galleryMaximum(gallery.grid));
    gallery.anchor=galleryAnchor(gallery.grid,position);
    if(position==gallery.scroll) return;
    int direction=position>gallery.scroll?1:-1;
    gallery.scroll=position;
    if(readout.visible) InvalidateRect(hResultCount,NULL,FALSE);
    planGallery(direction,FALSE);
    SetScrollPos(hGallery,SB_VERT,position,TRUE);
    clearGalleryHover();
    InvalidateRect(hGallery,NULL,FALSE);
}

static void glideGallery(int position,BOOL animate) {
    cancelDensity();
    int next=gridClamp(position,0,galleryMaximum(gallery.grid));
    if(gallery.scrolling&&next==gallery.glide.to&&animate) return;
    gallery.scrolling=FALSE;
    if(next==gallery.scroll) return;
    gallery.opened=gallery.revealUntil=0;
    if(!animate||!animateControls||abs(next-gallery.scroll)>gallery.grid.height*2||
       !scheduleGalleryFrame()){
        setGalleryScroll(next);
        return;
    }
    planGallery(next>gallery.scroll?1:-1,FALSE);
    gallery.glide=(Motion){motionNow(),gallery.scroll,next,GALLERY_SCROLL_MS};
    gallery.scrolling=TRUE;
}

static int galleryDestination(void) {
    return gallery.scrolling?gallery.glide.to:gallery.scroll;
}

static void finishGalleryMotion(void) {
    cancelDensity();
    clearReadout();
    int dest=galleryDestination();
    stopGalleryMotion();
    if(hGallery&&galleryActive()){
        if(dest!=gallery.scroll) setGalleryScroll(dest);
        InvalidateRect(hGallery,NULL,FALSE);
    }
}

static void tickGallery(void) {
    if(!animateControls||!galleryActive()||!IsWindowVisible(hGallery)||hWorkspace){
        finishGalleryMotion();return;
    }
    uint64_t now=motionNow();
    tickDensity(now);
    if(gallery.scrolling){
        int target=motionValue(&gallery.glide,now);
        if(motionDone(&gallery.glide,now)) gallery.scrolling=FALSE;
        setGalleryScroll(target);
    }
    if(gallery.revealUntil){
        if(now>=gallery.revealUntil) gallery.opened=gallery.revealUntil=0;
        InvalidateRect(hGallery,NULL,FALSE);
    }
    if(gallery.leaving>=0){
        repaintGalleryItem(gallery.leaving);
        if(motionDone(&gallery.hoverOut,now)) gallery.leaving=-1;
    }
    if(gallery.hover>=0&&gallery.hoverIn.duration){
        repaintGalleryItem(gallery.hover);
        if(motionDone(&gallery.hoverIn,now)) gallery.hoverIn.duration=0;
    }
    if(!densityFlow.started&&!gallery.scrolling&&!gallery.revealUntil&&gallery.leaving<0&&
       (gallery.hover<0||!gallery.hoverIn.duration)) stopGalleryMotion();
}

static void measureGallery(void) {
    if(!hGallery||gallery.measuring) return;
    cancelDensity();
    clearReadout();
    RECT frame,client;
    GetWindowRect(hGallery,&frame);
    GetClientRect(hGallery,&client);
    int width=frame.right-frame.left;
    if(width<1||client.bottom<1) return;
    gallery.measuring=TRUE;
    gallery.scrolling=FALSE;
    clearGalleryHover();
    GalleryGrid full=galleryGrid(width,client.bottom,scale,resultTotal,galleryLevel);
    if(client.right>0&&client.right<width){
        gallery.scrollbar=width-client.right;
        gallery.scrollbarDpi=scale;
    }
    int bar=gallery.scrollbarDpi==scale?gallery.scrollbar:px(17);
    GalleryGrid grid=galleryWithBar(full,width-bar,scale,galleryLevel);
    for(int pass=0;pass<3;pass++){
        int position=galleryRestore(grid,gallery.anchor);
        SCROLLINFO si={.cbSize=sizeof(si),.fMask=SIF_RANGE|SIF_PAGE|SIF_POS,
                       .nMax=max(0,grid.content-1),.nPage=(UINT)grid.height,.nPos=position};
        SetScrollInfo(hGallery,SB_VERT,&si,TRUE);
        GetClientRect(hGallery,&client);
        if(client.right==grid.width) break;
        if(client.right>0&&client.right<width){
            gallery.scrollbar=width-client.right;
            gallery.scrollbarDpi=scale;
        }
        grid=galleryWithBar(full,client.right,scale,galleryLevel);
    }
    gallery.grid=grid;
    gallery.scroll=galleryRestore(grid,gallery.anchor);
    gallery.measuring=FALSE;
    gallery.plannedFirst=-1;
    planGallery(1,TRUE);
    InvalidateRect(hGallery,NULL,FALSE);
}

static void galleryName(int value) {
    if(!hGallery) return;
    wchar_t label[256],name[128];
    if(gallery.active>=0&&value>=0){
        if(value<SKIN_COUNT) lstrcpynW(name,skins[value].name,ARRAYSIZE(name));
        else if((unsigned)(value-SKIN_COUNT)<unmatchedCount)
            swprintf(name,ARRAYSIZE(name),L"皮肤 ID %u",unmatched[value-SKIN_COUNT]);
        else name[0]=0;
        swprintf(label,ARRAYSIZE(label),L"%ls  ·  %d / %d",name,gallery.active+1,resultTotal);
    } else swprintf(label,ARRAYSIZE(label),L"皮肤画廊  ·  %d 款",resultTotal);
    SetWindowTextW(hGallery,label);
    if(galleryActive()&&IsWindowVisible(hGallery))
        NotifyWinEvent(EVENT_OBJECT_NAMECHANGE,hGallery,OBJID_CLIENT,CHILDID_SELF);
}

static void gallerySelectionChanged(int value) {
    int previous=gallery.active;
    gallery.active=value>=0&&value<RESULT_LIMIT?resultSlots[value]:-1;
    gallery.groupStart=-1;
    if(value!=INT_MIN&&value<0){
        int group=-value-1;
        for(int i=0;i<resultTotal;i++){
            int key=resultOrder[i];
            if((key<SKIN_COUNT?skinGroup[key]:groupCount)==group){
                gallery.groupStart=i;break;
            }
        }
    }
    galleryName(value);
    if(!galleryActive()) return;
    repaintGalleryItem(previous);
    repaintGalleryItem(gallery.active);
    int target=gallery.active>=0?gallery.active:gallery.groupStart;
    if(target>=0&&target<gallery.grid.count)
        glideGallery(galleryReveal(gallery.grid,target,galleryDestination()),TRUE);
}

static void galleryResultsChanged(BOOL reset) {
    if(!hGallery) return;
    clearReadout();
    clearGalleryHover();
    stopGalleryMotion();
    cancelDensity();
    gallery.active=gallery.groupStart=gallery.pressed=-1;
    gallery.wheel=gallery.zoomWheel=0;
    if(reset) gallery.anchor=(GalleryAnchor){0};
    if(!galleryActive()) return;
    cancelThumbnailPlan();
    measureGallery();
    if(reset) beginGalleryMotion();
}

static void drawUnknownCard(HDC dc,RECT rect,int skin,BOOL active,unsigned hot) {
    if((unsigned)(skin-SKIN_COUNT)>=unmatchedCount) return;
    COLORREF accent=collectionInk();
    COLORREF bg=blendColor(palette->header,collectionTint(),hot);
    rounded(dc,rect,bg,active?accent:blendColor(C_LINE,accent,hot/2),18);
    int x=(rect.left+rect.right)/2,y=(rect.top+rect.bottom)/2;
    drawCollectionAlbum(dc,boxAt(x-px(20),y-px(42),px(40),px(40)));
    wchar_t text[52];
    swprintf(text,ARRAYSIZE(text),L"ID %u",unmatched[skin-SKIN_COUNT]);
    labelLine(dc,(RECT){rect.left+px(6),y+px(3),rect.right-px(6),y+px(27)},boldFont,C_TEXT,text,DT_CENTER);
    labelLine(dc,(RECT){rect.left+px(6),y+px(26),rect.right-px(6),y+px(48)},smallFont,
              C_MUTED,L"已拥有  ·  暂无档案",DT_CENTER);
    if(active) focusOutline(dc,rect,accent,3);
}

/* The gallery and related-art section use identical artwork and
   typography. Only settled, unpressed cards can enter the surface cache. */
static void drawPosterCard(HDC dc,RECT bounds,SkinCard tile,BOOL galleryRequest,
                           uint64_t now,BOOL animateReady) {
    int skin=tile.index;
    int w=bounds.right-bounds.left,h=bounds.bottom-bounds.top;
    unsigned style=posterStyle(skin,tile.selected);
    GalleryPoster *poster=findPoster(skin,w,h,style);
    BOOL moving=tile.hover||tile.press;
    Thumbnail *image=poster&&!moving?NULL:requestThumbnail(skin,galleryRequest);
    uint64_t ready=poster?poster->ready:image&&image->bitmap?image->ready:0;
    unsigned entry=MOTION_FULL;
    if(animateReady&&ready&&now>=ready) entry=easeOut(motionPhase(now-ready,136));
    tile.waiting=!image&&!poster;
    tile.showTier=TRUE;
    if(image){
        tile.image=image->bitmap;
        tile.width=image->width;
        tile.height=image->height;
        tile.prepared=&image->prepared;
    }
    if(!poster&&!moving&&tile.image){
        poster=renderPoster(dc,tile,w,h,style,ready);
        if(poster&&image&&image->prepared.pixels){
            free(image->prepared.pixels);
            image->prepared=(ArtRaster){0};
        }
    }
    if(tile.waiting&&!moving){
        poster=findPoster(skin,w,h,style|POSTER_SAMPLE);
        if(!poster) poster=renderPoster(dc,tile,w,h,style|POSTER_SAMPLE,0);
    }
    if(poster&&(!moving||!tile.image)){
        revealPoster(dc,poster,bounds,entry);
        shadePosterEntry(dc,poster,bounds,tile.entry);
    } else drawSkinCard(dc,bounds,tile);
}

static void drawGalleryCard(HDC dc,int slot,RECT bounds,uint64_t now) {
    int skin=resultOrder[slot];
    BOOL active=gallery.active==slot;
    unsigned hot=slot==gallery.hover?(unsigned)motionValue(&gallery.hoverIn,now):
                 slot==gallery.leaving?(unsigned)motionValue(&gallery.hoverOut,now):0;
    if(skin>=SKIN_COUNT){drawUnknownCard(dc,bounds,skin,active,hot);return;}
    BOOL reveal=gallery.revealUntil&&animateControls&&!gallery.scrolling;
    SkinCard tile={.index=skin,.hover=hot,.press=gallery.pressed==slot?100u:0u,
                   .entry=MOTION_FULL,.selected=active};
    if(reveal&&gallery.opened){
        int row=slot/gallery.grid.columns-gallery.scroll/gallery.grid.pitch;
        unsigned delay=(unsigned)clamp(row*54+(slot%gallery.grid.columns)*32,0,420);
        tile.entry=easeOut(staggeredPhase(motionPhase(now-gallery.opened,GALLERY_ENTER_MS),delay));
    }
    positionGalleryCard(slot,&bounds,now,&tile.entry);
    drawPosterCard(dc,bounds,tile,TRUE,now,reveal);
    if(gallery.grid.facts){
        RECT foot=boxAt(bounds.left,bounds.bottom,bounds.right-bounds.left,gallery.grid.facts);
        paintGalleryFacts(dc,foot,skin,hot,active);
    }
    if(active&&GetFocus()==hGallery&&!(SendMessageW(hGallery,WM_QUERYUISTATE,0,0)&UISF_HIDEFOCUS))
        focusOutline(dc,bounds,RGB(240,249,255),5);
}

static void paintGallery(HWND h,HDC output) {
    PAINTSTRUCT ps;
    HDC screen=startSurface(h,&ps,output);
    RECT dirty=ps.rcPaint;
    int width=dirty.right-dirty.left,height=dirty.bottom-dirty.top;
    if(width<1||height<1){stopSurface(h,&ps,output);return;}
    PaintLayer frame=beginLayer(screen,dirty);
    HDC dc=frame.dc;
    fillColor(dc,dirty,C_SURFACE);
    if(gallery.plannedFirst<0) planGallery(1,TRUE);
    int travel=(gallery.opened||densityFlow.direction)?cardTravel():0;
    int first=galleryFirst(gallery.grid,gallery.scroll,max(0,dirty.top-travel));
    int end=min(resultTotal,galleryEnd(gallery.grid,gallery.scroll,min(gallery.grid.height,dirty.bottom+travel)));
    uint64_t now=motionNow();
    for(int i=first;i<end;i++){
        GalleryBox b=galleryArtworkBounds(i);
        RECT card={b.left,b.top,b.right,b.bottom};
        RECT item=gallery.grid.facts?galleryItemRect(i):card;
        if(travel) InflateRect(&item,travel,travel);
        if(item.left<dirty.right&&item.right>dirty.left&&RectVisible(screen,&item))
            drawGalleryCard(dc,i,card,now);
    }
    drawDensityMark(dc,now);
    if(GetFocus()==h&&gallery.active<0&&!(SendMessageW(h,WM_QUERYUISTATE,0,0)&UISF_HIDEFOCUS)){
        RECT client;GetClientRect(h,&client);
        focusOutline(dc,client,focusInk(),3);
    }
    endLayer(frame);
    stopSurface(h,&ps,output);
}

/* Change the amount of space given to the artwork. With the mouse over a
   tile use that row as the anchor, otherwise keep the selected item visible. */
static void changeGalleryLevel(int level,const POINT *point) {
    clearReadout();
    if(!galleryActive()||!resultTotal) return;
    level=clamp(level,0,GALLERY_LEVELS-1);
    GalleryPin pin=densityPin(point);
    if(level!=galleryLevel){
        GalleryGrid original=gallery.grid;
        int direction=level>galleryLevel?1:-1;
        galleryLevel=level;
        updateRelated(FALSE);
        measureGallery();
        setGalleryScroll(galleryPinScroll(gallery.grid,pin,gallery.scroll));
        gallery.opened=gallery.revealUntil=0;
        densityFlow.pin=pin;
        densityFlow.pointer=point!=NULL;
        densityFlow.origin=point?*point:(POINT){0};
        densityFlow.input=motionNow();
        if(pin.slot>=0&&!liveGalleryResize()&&
           (original.columns!=gallery.grid.columns||original.tileHeight!=gallery.grid.tileHeight||
            original.gap!=gallery.grid.gap||original.facts!=gallery.grid.facts)&&scheduleGalleryFrame()){
            densityFlow.direction=direction;
            densityFlow.started=densityFlow.input;
        }
        if(ensureSettingsFolder()){
            wchar_t key[8];swprintf(key,ARRAYSIZE(key),L"%d",galleryLevel);
            WritePrivateProfileStringW(L"Interface",L"GalleryDensity",key,settingsFile);
        }
    }
    enableDensityButtons();
    RECT rc;GetClientRect(hResultCount,&rc);
    wchar_t hint[64];
    if(densityLabel)
        swprintf(hint,ARRAYSIZE(hint),L"每行 %d 款",gallery.grid.columns);
    else if(rc.right>=px(120))
        swprintf(hint,ARRAYSIZE(hint),L"%ls  ·  每行 %d 款",densityNames[galleryLevel],gallery.grid.columns);
    else lstrcpynW(hint,densityNames[galleryLevel],ARRAYSIZE(hint));
    if(SetTimer(hGallery,GALLERY_HINT,1050,NULL)) SetWindowTextW(hResultCount,hint);
}

static void galleryWheel(int delta,BOOL zoom,POINT point) {
    if(zoom){
        gallery.zoomWheel+=delta;
        int steps=gallery.zoomWheel/WHEEL_DELTA;
        gallery.zoomWheel%=WHEEL_DELTA;
        if(steps) changeGalleryLevel(galleryLevel+steps,&point);
        return;
    }
    cancelDensity();
    gallery.zoomWheel=0;
    UINT lines=3;
    SystemParametersInfoW(SPI_GETWHEELSCROLLLINES,0,&lines,0);
    if(!lines) return;
    int unit=max(px(22),gallery.grid.pitch/5);
    int pixels=lines==WHEEL_PAGESCROLL||lines>100?gallery.grid.height:
               min(gallery.grid.height,unit*(int)lines);
    int64_t movement=(int64_t)delta*pixels+gallery.wheel;
    gallery.wheel=(int)(movement%WHEEL_DELTA);
    if(movement/WHEEL_DELTA){
        int from=galleryDestination();
        glideGallery(from-(int)(movement/WHEEL_DELTA),TRUE);
        trackReadingPosition(from,galleryDestination(),lines==WHEEL_PAGESCROLL);
    }
}

static void galleryChoose(int slot,BOOL inspect) {
    if(!galleryActive()||slot<0||slot>=resultTotal) return;
    int skin=resultOrder[slot];
    if(!revealCatalogSkin(skin)) return;
    if(gallery.active!=slot) gallerySelectionChanged(skin);
    glideGallery(galleryReveal(gallery.grid,slot,galleryDestination()),TRUE);
    if(inspect&&compactWindow) inspectCompact(TRUE);
    else SetFocus(hGallery);
}

static int galleryStart(void) {
    if(gallery.active>=0) return gallery.active;
    if(gallery.groupStart>=0) return gallery.groupStart;
    return galleryFirst(gallery.grid,gallery.scroll,0);
}

static BOOL galleryKey(WPARAM key) {
    if(!galleryActive()||!resultTotal) return FALSE;
    if(GetKeyState(VK_CONTROL)&0x8000){
        if(key==VK_ADD||key==VK_OEM_PLUS){changeGalleryLevel(galleryLevel+1,NULL);return TRUE;}
        if(key==VK_SUBTRACT||key==VK_OEM_MINUS){changeGalleryLevel(galleryLevel-1,NULL);return TRUE;}
        if(key=='0'||key==VK_NUMPAD0){changeGalleryLevel(GALLERY_NORMAL,NULL);return TRUE;}
    }
    int cols=max(1,gallery.grid.columns);
    int page=cols*max(1,gallery.grid.height/max(1,gallery.grid.pitch));
    int slot=galleryStart();
    switch(key){
    case VK_HOME:slot=0;break;
    case VK_END:slot=resultTotal-1;break;
    case VK_LEFT:if(gallery.active>=0) slot--;break;
    case VK_RIGHT:if(gallery.active>=0) slot++;break;
    case VK_UP:if(gallery.active>=0&&slot>=cols) slot-=cols;break;
    case VK_DOWN:
        if(gallery.active>=0&&slot/cols+1<gallery.grid.rows) slot+=cols;
        break;
    case VK_PRIOR:slot-=page;break;
    case VK_NEXT:slot+=page;break;
    case VK_RETURN:case VK_SPACE:{
        BOOL preview=gallery.active>=0&&!compactWindow&&selected>=0;
        galleryChoose(slot,TRUE);
        if(preview) showArtPreview(GetParent(hGallery));
        return TRUE;
    }
    default:return FALSE;
    }
    int before=galleryDestination();
    galleryChoose(clamp(slot,0,resultTotal-1),FALSE);
    trackReadingPosition(before,galleryDestination(),TRUE);
    return TRUE;
}

static LRESULT CALLBACK galleryProcedure(HWND h,UINT msg,WPARAM wp,LPARAM lp) {
    switch(msg){
    case WM_ERASEBKGND:return 1;
    case WM_GETDLGCODE:return DLGC_WANTARROWS|DLGC_WANTCHARS;
    case WM_PRINTCLIENT:case WM_PAINT:paintGallery(h,msg==WM_PRINTCLIENT?(HDC)wp:NULL);return 0;
    case WM_SIZE:
        if(galleryActive()&&!gallery.measuring) measureGallery();
        return 0;
    case WM_SHOWWINDOW:
        if(!wp){
            cancelDensity();
            clearReadout();
            stopGalleryMotion();
            KillTimer(h,GALLERY_HINT);
            cancelThumbnailPlan();
            freeGalleryPosters();
            clearGalleryHover();
            gallery.pressed=-1;
        } else if(galleryActive()) measureGallery();
        break;
    case WM_SETFOCUS:case WM_KILLFOCUS:case WM_UPDATEUISTATE:
        InvalidateRect(h,NULL,FALSE);break;
    case WM_KEYDOWN:if(galleryKey(wp)) return 0;break;
    case WM_CHAR:
        if(wp==' '||wp==VK_RETURN) return 0;
        break;
    case WM_SETCURSOR:
        if(LOWORD(lp)==HTCLIENT){
            POINT point;GetCursorPos(&point);ScreenToClient(h,&point);
            if(galleryAt(point)>=0){SetCursor(LoadCursorW(NULL,IDC_HAND));return TRUE;}
        }
        break;
    case WM_MOUSEMOVE:{
        if(!gallery.tracking){
            TRACKMOUSEEVENT leave={sizeof(leave),TME_LEAVE,h,0};
            gallery.tracking=TrackMouseEvent(&leave);
        }
        if(!gallery.scrolling) setGalleryHover(galleryAt((POINT){GET_X_LPARAM(lp),GET_Y_LPARAM(lp)}));
        return 0;
    }
    case WM_MOUSELEAVE:
        gallery.tracking=FALSE;setGalleryHover(-1);return 0;
    case WM_LBUTTONDOWN:{
        cancelDensity();
        gallery.scrolling=FALSE;
        SetFocus(h);
        int slot=galleryAt((POINT){GET_X_LPARAM(lp),GET_Y_LPARAM(lp)});
        if(slot>=0){gallery.pressed=slot;SetCapture(h);repaintGalleryItem(slot);}
        return 0;
    }
    case WM_LBUTTONUP:
        if(GetCapture()==h){
            int slot=galleryAt((POINT){GET_X_LPARAM(lp),GET_Y_LPARAM(lp)});
            BOOL choose=slot>=0&&gallery.pressed==slot;
            ReleaseCapture();
            if(choose) galleryChoose(slot,TRUE);
        }
        return 0;
    case WM_LBUTTONDBLCLK:{
        int slot=galleryAt((POINT){GET_X_LPARAM(lp),GET_Y_LPARAM(lp)});
        if(!compactWindow&&slot>=0&&gallery.active==slot) showArtPreview(GetParent(h));
        return 0;
    }
    case WM_CAPTURECHANGED:case WM_CANCELMODE:
        repaintGalleryItem(gallery.pressed);gallery.pressed=-1;
        if(msg==WM_CANCELMODE&&GetCapture()==h) ReleaseCapture();
        return 0;
    case WM_MOUSEWHEEL:{
        POINT point={GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
        ScreenToClient(h,&point);
        galleryWheel(GET_WHEEL_DELTA_WPARAM(wp),(GET_KEYSTATE_WPARAM(wp)&MK_CONTROL)!=0,point);
        return 0;
    }
    case WM_VSCROLL:{
        SCROLLINFO info={.cbSize=sizeof(info),.fMask=SIF_ALL};
        GetScrollInfo(h,SB_VERT,&info);
        int pos=galleryDestination(),from=pos;
        switch(LOWORD(wp)){
        case SB_TOP:pos=0;break;
        case SB_BOTTOM:pos=galleryMaximum(gallery.grid);break;
        case SB_PAGEUP:pos-=gallery.grid.height;break;
        case SB_PAGEDOWN:pos+=gallery.grid.height;break;
        case SB_LINEUP:pos-=max(px(25),gallery.grid.pitch/4);break;
        case SB_LINEDOWN:pos+=max(px(25),gallery.grid.pitch/4);break;
        case SB_THUMBTRACK:case SB_THUMBPOSITION:
            glideGallery(info.nTrackPos,FALSE);
            trackReadingPosition(from,galleryDestination(),TRUE);
            return 0;
        default:return 0;
        }
        glideGallery(pos,TRUE);
        trackReadingPosition(from,galleryDestination(),LOWORD(wp)!=SB_LINEUP&&LOWORD(wp)!=SB_LINEDOWN);
        return 0;
    }
    case WM_TIMER:
        if(wp==GALLERY_FRAME) tickGallery();
        if(wp==RANGE_TICK) tickReadout();
        if(wp==RANGE_HOLD&&readout.visible){
            KillTimer(h,RANGE_HOLD);
            animateReadout(0);
        }
        if(wp==GALLERY_HINT){
            RECT bounds;GetClientRect(hResultCount,&bounds);
            KillTimer(h,GALLERY_HINT);
            updateResultCount(bounds.right);
        }
        return 0;
    case WM_DESTROY:
        clearReadout();
        freeGalleryPosters();
        stopGalleryMotion();
        KillTimer(h,GALLERY_HINT);break;
    }
    return DefWindowProcW(h,msg,wp,lp);
}

static const wchar_t *gallerySetting(BOOL personal) {
    return personal?L"CollectionGallery":L"CatalogGallery";
}

static void loadGallerySettings(void) {
    if(!settingsFile[0]) return;
    for(int i=0;i<2;i++)
        galleryPreference[i]=GetPrivateProfileIntW(L"Interface",gallerySetting(i),0,settingsFile)==1;
    galleryLevel=clamp((int)GetPrivateProfileIntW(L"Interface",L"GalleryDensity",GALLERY_NORMAL,settingsFile),
                       0,GALLERY_LEVELS-1);
}

static void changeResultView(HWND window,BOOL grid) {
    if(!hGallery||emptyState!=RESULTS_AVAILABLE||queryComposing) return;
    if(compactDetail()) inspectCompact(FALSE);
    if(grid==galleryActive()){
        SetFocus(resultControl());
        return;
    }
    completeGroupMotion();
    clearCatalogHover(hList);
    finishGalleryMotion();
    int row=ListView_GetNextItem(hList,-1,LVNI_SELECTED);
    int value=rowValue(row);
    beginPageChange();
    galleryPreference[personalPage?1:0]=grid;
    updateResultHeading();
    arrangeResultTools(window);
    updateRelated(FALSE);
    updatePaneVisibility(FALSE);
    if(grid){
        measureGallery();
        gallerySelectionChanged(value);
        finishGalleryMotion();
        beginGalleryMotion();
    } else {
        cancelThumbnailPlan();
        if(row>=0) ListView_EnsureVisible(hList,row,FALSE);
        updateScrollHeading();
    }
    RECT countBounds;GetClientRect(hResultCount,&countBounds);
    updateResultCount(countBounds.right);
    SetFocus(resultControl());
    if(ensureSettingsFolder())
        WritePrivateProfileStringW(L"Interface",gallerySetting(personalPage),grid?L"1":L"0",settingsFile);
    finishPageChange(window);
}

static BOOL galleryMenuPosition(POINT *point) {
    if(!galleryActive()||!resultTotal) return FALSE;
    if(point->x==-1&&point->y==-1){
        int slot=gallery.active;
        if(slot<0) return FALSE;
        glideGallery(galleryReveal(gallery.grid,slot,gallery.scroll),FALSE);
        RECT r=galleryItemRect(slot);
        *point=(POINT){r.left+px(16),r.bottom-px(12)};
        ClientToScreen(hGallery,point);
    } else {
        POINT local=*point;ScreenToClient(hGallery,&local);
        int slot=galleryAt(local);
        if(slot<0) return FALSE;
        galleryChoose(slot,FALSE);
    }
    return gallery.active>=0;
}
#endif
