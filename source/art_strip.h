#ifndef LOL_ART_STRIP_H
#define LOL_ART_STRIP_H

/* Slots are ordinary owner-drawn buttons. Keep a visible range still when
   one is chosen, so the other covers stay under the reader's pointer. */
static int stripStart,stripLength;
enum { STRIP_WAIT_TIMER=7,STRIP_FADE_TIMER=8 };
static struct {
    int over,shown,center; /* Slot and image are one-based. Zero means none. */
    Motion fade;
} stripHint;

static void invalidateStripHint(HWND page) {
    RECT r=artArea(page);
    r.top=max(r.top,r.bottom-px(62));
    InvalidateRect(page,&r,FALSE);
}

static void clearStripHint(HWND page) {
    KillTimer(page,STRIP_WAIT_TIMER);
    KillTimer(page,STRIP_FADE_TIMER);
    if(stripHint.shown) invalidateStripHint(page);
    memset(&stripHint,0,sizeof(stripHint));
}

static void fadeStripHint(HWND page,int target) {
    retarget(&stripHint.fade,target,motionNow(),animateControls?128:0);
    if(stripHint.fade.duration&&!SetTimer(page,STRIP_FADE_TIMER,MOTION_FRAME,NULL))
        stripHint.fade.duration=0;
    if(!stripHint.fade.duration){
        KillTimer(page,STRIP_FADE_TIMER);
        if(!target) stripHint.shown=0;
    }
    invalidateStripHint(page);
}

static void revealStripHint(HWND page) {
    KillTimer(page,STRIP_WAIT_TIMER);
    int index=stripHint.over-1;
    if(index<0||index>=stripLength||artView.hidden||artView.toolsTrack.to) return;
    HWND thumb=GetDlgItem(page,ART_THUMB+index);
    if(!IsWindowVisible(thumb)) return;
    RECT box;
    if(!GetWindowRect(thumb,&box)) return;
    MapWindowPoints(NULL,page,(POINT*)&box,2);
    stripHint.center=(box.left+box.right)/2;
    stripHint.shown=stripStart+index+1;
    fadeStripHint(page,100);
}

static void tickStripHint(HWND page,UINT_PTR timer) {
    if(timer==STRIP_WAIT_TIMER) revealStripHint(page);
    else {
        if(!animateControls||motionDone(&stripHint.fade,motionNow())){
            KillTimer(page,STRIP_FADE_TIMER);
            stripHint.fade.duration=0;
            if(!stripHint.fade.to) stripHint.shown=0;
        }
        invalidateStripHint(page);
    }
}

static LRESULT CALLBACK stripSubclass(HWND h,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR data) {
    (void)data;
    HWND page=GetParent(h);
    int slot=GetDlgCtrlID(h)-ART_THUMB+1;
    if(msg==WM_MOUSEMOVE&&stripHint.over!=slot&&!(wp&MK_LBUTTON)){
        stripHint.over=slot;
        if(!SetTimer(page,STRIP_WAIT_TIMER,stripHint.shown?50:190,NULL)) revealStripHint(page);
    } else if(msg==WM_MOUSELEAVE&&stripHint.over==slot){
        stripHint.over=0;
        KillTimer(page,STRIP_WAIT_TIMER);
        if(stripHint.shown) fadeStripHint(page,0);
    } else if(msg==WM_LBUTTONDOWN) clearStripHint(page);
    else if(msg==WM_NCDESTROY) RemoveWindowSubclass(h,stripSubclass,id);
    return DefSubclassProc(h,msg,wp,lp);
}

static void buildStripHint(ArtInset *in,HDC dc,HDC frame,RECT bounds) {
    if(!stripHint.shown||artView.hidden||artView.toolsTrack.to) return;
    int index=stripHint.shown-1;
    if(index<stripStart||index>=stripStart+stripLength||index>=artView.count) return;
    int phase=motionValue(&stripHint.fade,motionNow());
    if(phase<=0) return;
    const Skin *skin=skins+artView.rows[index];
    wchar_t order[32];
    swprintf(order,ARRAYSIZE(order),L"%d / %d",index+1,artView.count);
    int step=labelWidth(dc,smallFont,order),text=labelWidth(dc,boldFont,skin->name);
    int margin=px(14),height=px(38),left=margin,right=bounds.right-margin;
    if(mapAllowed()){
        RECT r=mapBox(bounds);
        if(!IsRectEmpty(&r)){
            if(artMap.left) left=r.right+margin;
            else right=r.left-margin;
        }
    }
    if(right-left<px(120)||bounds.bottom<height+margin) return;
    int width=min(text+step+px(52),right-left);
    int x=clamp(stripHint.center-width/2,left,right-width);
    int y=bounds.bottom-margin-height+MulDiv(100-phase,px(5),100);
    HDC inset=beginArtInset(in,dc,frame,boxAt(x,y,width,height),phase);
    if(!inset) return;
    rounded(inset,boxAt(0,0,width,height),RGB(13,25,41),RGB(90,115,139),15);
    labelLine(inset,boxAt(px(14),0,step+px(2),height),smallFont,RGB(252,215,150),order,DT_LEFT);
    int divider=step+px(26);
    fillColor(inset,boxAt(divider,px(12),1,height-2*px(12)),RGB(99,122,145));
    labelLine(inset,(RECT){divider+px(11),0,width-px(12),height},boldFont,
              RGB(242,247,255),skin->name,DT_LEFT);
}

static void arrangeFilmstrip(HWND page) {
    if(artView.count<2){stripStart=stripLength=0;return;}
    RECT rc;GetClientRect(page,&rc);
    int space=max(px(84),rc.right-px(280)),gap=px(7);
    int n=clamp((space+gap)/px(100),1,min(STRIP_COUNT,artView.count));
    if(artView.count<=4&&space>=artView.count*px(82)) n=artView.count;
    else if(n>2&&n<artView.count&&!(n%2)) n--;
    int w=min(px(100),(space+gap)/n-gap);
    int start=(rc.right-n*w-gap*(n-1))/2;
    if(stripLength!=n||artView.index<stripStart||artView.index>=stripStart+n){
        stripStart=clamp(artView.index-n/2,0,artView.count-n);
        stripLength=n;
        /* The viewer completely covers the old result surfaces. Retire
           stale work before scheduling any new cover. A decode which has
           already started can finish normally. */
        cancelQueuedThumbnails();
        if(loader.thread&&artView.hidden<MOTION_FULL){
            thumbnail(artView.rows[artView.index]);
            for(int i=0;i<n;i++)
                if(stripStart+i!=artView.index) thumbnail(artView.rows[stripStart+i]);
        }
    }
    int y=artRailTop(rc)+px(11);
    Placements moves={0};
    for(int i=0;i<min(artView.count,STRIP_COUNT);i++){
        HWND h=GetDlgItem(page,ART_THUMB+i);
        if(!h) continue;
        if(i<n){
            const Skin *skin=&skins[artView.rows[stripStart+i]];
            wchar_t current[160]={0};
            GetWindowTextW(h,current,ARRAYSIZE(current));
            if(wcscmp(current,skin->name)) SetWindowTextW(h,skin->name);
            SendMessageW(h,BM_SETCHECK,stripStart+i==artView.index?BST_CHECKED:BST_UNCHECKED,0);
            place(&moves,h,start+(w+gap)*i,y,w,px(52));
        }
    }
    applyPlacements(&moves);
    for(int i=0;i<min(artView.count,STRIP_COUNT);i++){
        HWND h=GetDlgItem(page,ART_THUMB+i);
        if(!h) continue;
        BOOL show=i<n&&artView.hidden<MOTION_FULL;
        showControl(h,show);
        if(show) InvalidateRect(h,NULL,FALSE);
    }
}

static void paintStripItem(const DRAWITEMSTRUCT *item) {
    HDC dc=item->hDC;
    RECT frame=item->rcItem;
    fillColor(dc,frame,C_SURFACE);
    int slot=stripStart+(int)item->CtlID-ART_THUMB;
    if(slot>=artView.count) return;
    BOOL active=slot==artView.index;
    ButtonState state=buttonState(item->hwndItem,item->itemState&ODS_SELECTED,active);
    int key=artView.rows[slot];
    SkinCard tile={.index=key};
    InflateRect(&frame,-px(1),-px(1));
    RECT crop=frame;
    int inset=px(2)+MulDiv(px(2),state.press,100);
    InflateRect(&crop,-inset,-inset);
    if(loadCardArt(item->hwndItem,&tile)){
        int save=clipRounded(dc,crop,10);
        SkinFrame art=skinFrame(tile.width,tile.height,crop,key,frameStrip,
                                1000+state.hover/2+state.check/4);
        paintCardArtwork(dc,&tile,art);
        if(state.check<100){
            int alpha=MulDiv(80-state.hover*7/10,100-state.check,100);
            shadeOverlay(dc,crop,RGB(6,12,23),alpha,alpha,TRUE);
        }
        if(save) RestoreDC(dc,save);
    } else {
        rounded(dc,crop,palette->header,palette->header,10);
        symbol(dc,crop,0xEB9F,C_MUTED);
    }
    if(active||state.hover||state.check||(item->itemState&ODS_FOCUS)){
        int emphasis=max(state.hover*7/10,state.check);
        COLORREF border=blendColor(C_LINE,focusInk(),active?max(65,emphasis):emphasis);
        outline(dc,frame,border,14,active?max(px(2),1):px(1));
    }
}

#endif
