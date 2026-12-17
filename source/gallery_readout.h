#ifndef LOL_GALLERY_READOUT_H
#define LOL_GALLERY_READOUT_H

/* The existing heading temporarily shows the reader's position. Keep the
   normal result count as its accessible name and leave every card exposed. */
enum { RANGE_HOLD=3,RANGE_TICK=4,RANGE_HOLD_MS=1160 };
static struct {
    Motion slide;
    int origin;
    uint64_t lastInput;
    BOOL visible;
} readout;

typedef struct {
    RECT face,name,number,rail,marker;
    wchar_t caption[96];
    int portrait;
    wchar_t value[64];
} RangeLabel;

static RangeLabel rangeLabel(HDC dc,RECT bounds,GalleryGrid g,int scroll,
                             GalleryRange span,const wchar_t *first,const wchar_t *last,int portrait) {
    RangeLabel out={.portrait=portrait};
    int room=min(bounds.right-bounds.left,px(266));
    int cy=(bounds.top+bounds.bottom)/2-px(2);
    int limit=galleryMaximum(g);
    int start=span.first+1,end=span.end;
    if(start==end) swprintf(out.value,ARRAYSIZE(out.value),L"%d / %d",end,g.count);
    else swprintf(out.value,ARRAYSIZE(out.value),L"%d–%d / %d",start,end,g.count);
    int valueW=labelWidth(dc,smallFont,out.value);
    if(valueW>room&&start<end){
        swprintf(out.value,ARRAYSIZE(out.value),L"%d–%d",start,end);
        valueW=labelWidth(dc,smallFont,out.value);
    }
    if(valueW>room){
        int ratio=scroll==limit?100:clamp(MulDiv(scroll,100,max(1,limit)),0,99);
        swprintf(out.value,ARRAYSIZE(out.value),L"%d%%",ratio);
        valueW=labelWidth(dc,smallFont,out.value);
        if(valueW>room){out.value[0]=0;valueW=0;}
    }
    int left=bounds.left;
    BOOL several=wcscmp(first,last)!=0;
    if(several) swprintf(out.caption,ARRAYSIZE(out.caption),L"%ls → %ls",first,last);
    else lstrcpynW(out.caption,first,ARRAYSIZE(out.caption));
    int nameW=labelWidth(dc,smallFont,out.caption);
    if(several&&nameW+px(12)+valueW>room){
        swprintf(out.caption,ARRAYSIZE(out.caption),L"%ls等",first);
        nameW=labelWidth(dc,smallFont,out.caption);
    }
    BOOL showName=nameW>0&&nameW+px(12)+valueW<=room;
    int face=portrait>=0?px(27):0;
    BOOL showFace=face&&showName&&face+nameW+px(12)+valueW<=room;
    if(showFace){
        out.face=boxAt(left,cy-px(10),px(20),px(20));
        left+=face;
    }
    if(showName){
        out.name=boxAt(left,cy-px(11),nameW+px(2),px(22));
        left=bounds.left+room-valueW;
    }
    out.number=boxAt(left,cy-px(11),min(valueW,bounds.right-left),px(22));
    int width=room;
    if(width>=px(16)&&limit>0){
        int length=clamp(MulDiv(width,g.height,g.content),px(9),width);
        int x=MulDiv(width-length,clamp(scroll,0,limit),limit);
        out.rail=boxAt(bounds.left,bounds.bottom-px(3),width,max(2,px(2)));
        out.marker=out.rail;
        out.marker.left+=x;
        out.marker.right=out.marker.left+length;
    }
    return out;
}

static void drawResultCount(const DRAWITEMSTRUCT *item) {
    HDC dc=item->hDC;
    RECT box=item->rcItem;
    fillColor(dc,box,C_PAGE);
    GalleryRange span=galleryReadingRange(gallery.grid,gallery.scroll);
    BOOL show=readout.visible&&galleryActive()&&!hWorkspace&&
              span.first<span.end&&span.end<=resultTotal;
    int phase=show?motionValue(&readout.slide,motionNow()):0;
    int h=box.bottom-box.top,shift=MulDiv(h,phase,MOTION_FULL);
    if(shift<h){
        wchar_t label[96]={0};
        GetWindowTextW(item->hwndItem,label,ARRAYSIZE(label));
        RECT base=box;
        OffsetRect(&base,0,-shift);
        labelLine(dc,base,smallFont,C_MUTED,label,DT_LEFT);
    }
    if(shift<=0) return;
    int skin=resultOrder[span.first],tail=resultOrder[span.end-1];
    const wchar_t *name=skin>=0&&skin<SKIN_COUNT?skins[skin].hero:L"暂无档案";
    const wchar_t *last=tail>=0&&tail<SKIN_COUNT?skins[tail].hero:L"暂无档案";
    int portrait=skin>=0&&skin<SKIN_COUNT?portraitIndex(skins[skin].id):-1;
    OffsetRect(&box,0,h-shift);
    RangeLabel label=rangeLabel(dc,box,gallery.grid,gallery.scroll,span,name,last,portrait);
    COLORREF accent=focusInk();
    if(!IsRectEmpty(&label.face)){
        drawPortrait(dc,label.portrait,label.face);
        outline(dc,label.face,blendColor(C_LINE,accent,42),6,1);
    }
    labelLine(dc,label.name,smallFont,accent,label.caption,DT_LEFT);
    labelLine(dc,label.number,smallFont,C_TEXT,label.value,DT_LEFT);
    if(!IsRectEmpty(&label.rail)){
        fillColor(dc,label.rail,C_LINE);
        fillColor(dc,label.marker,accent);
    }
}

static void clearReadout(void) {
    if(readout.visible){
        KillTimer(hGallery,RANGE_HOLD);
        KillTimer(hGallery,RANGE_TICK);
        if(hResultCount) InvalidateRect(hResultCount,NULL,FALSE);
    }
    readout.slide=(Motion){0};
    readout.visible=FALSE;
    readout.lastInput=0;
}

static void animateReadout(int target) {
    if(readout.slide.to!=target){
        uint64_t now=motionNow();
        retarget(&readout.slide,target,now,animateControls?(target?160:185):0);
        if(!readout.slide.duration||!SetTimer(hGallery,RANGE_TICK,MOTION_FRAME,NULL)){
            readout.slide.duration=0;
            KillTimer(hGallery,RANGE_TICK);
            if(!target){clearReadout();return;}
        }
    }
    InvalidateRect(hResultCount,NULL,FALSE);
}

static void tickReadout(void) {
    if(!readout.visible||!galleryActive()||hWorkspace||!IsWindowVisible(hGallery)){
        clearReadout();
        return;
    }
    if(!animateControls||motionDone(&readout.slide,motionNow())){
        KillTimer(hGallery,RANGE_TICK);
        readout.slide.duration=0;
        if(!readout.slide.to){clearReadout();return;}
    }
    InvalidateRect(hResultCount,NULL,FALSE);
}

/* A single small wheel adjustment need not replace the count. Accumulate
   fine wheel increments too. Page keys and the native thumb act directly. */
static void trackReadingPosition(int from,int target,BOOL direct) {
    GalleryGrid g=gallery.grid;
    if(!galleryActive()||!hResultCount||hWorkspace||from==target||
       g.count<=g.columns||galleryMaximum(g)<g.pitch/2) return;
    uint64_t now=motionNow();
    if(!readout.lastInput||now-readout.lastInput>385) readout.origin=from;
    readout.lastInput=now;
    if(!readout.visible&&!direct&&abs(target-readout.origin)<g.pitch*3/4) return;
    if(!SetTimer(hGallery,RANGE_HOLD,RANGE_HOLD_MS,NULL)){clearReadout();return;}
    if(!readout.visible){
        KillTimer(hGallery,GALLERY_HINT);
        RECT r;GetClientRect(hResultCount,&r);
        updateResultCount(r.right);
        readout.visible=TRUE;
    }
    animateReadout(MOTION_FULL);
}
#endif
