#ifndef LOL_LINE_VIEW_H
#define LOL_LINE_VIEW_H

#include "line_index.h"
#include "shelf_motion.h"
#include <d2d1.h>

enum {
    SHELF_QUERY=500,SHELF_CLEAR,SHELF_MINE,SHELF_SORT,SHELF_PREV=SHELF_SORT+3,
    SHELF_NEXT,SHELF_FIRST=510,SHELF_TIMER=49,SHELF_WARM=50,SHELF_PREPARE=WM_APP+4
};
_Static_assert(SHELF_SLOTS<32,"One readiness bit per series card");

typedef struct {
    HDC dc;
    HBITMAP bitmap;
    HGDIOBJ original;
    ID2D1Bitmap *texture;
    int first;
    unsigned drawn,transient;
} ShelfSheet;

typedef struct {
    HWND edit,tiles[SHELF_SLOTS];
    LineIndex index;
    ShelfGrid grid;
    int anchor,wheel,hoverPage,mouseEntry,restoredLine;
    POINT pressedAt;
    BOOL profile,composing,pending,ready;
    BOOL staging,preparing;
    ShelfTravel travel;
    ShelfSheet front,next;
    RECT viewport;
} LineWorkspace;
static LineWorkspace shelf;
typedef struct { wchar_t text[128];int anchor,sort; } LineBookmark;
static LineBookmark linePages[2];
static int resumeShelf=-1;
static const wchar_t *const lineSortNames[]={L"精选",L"数量",L"名称"};

static const ShelfItem *shelfEntry(int at) {
    if(at<0||at>=shelf.index.count) return NULL;
    return &shelf.index.items[shelf.index.order[at]];
}

static const ShelfItem *shelfAt(int slot) {
    return slot<0||slot>=shelf.grid.shown?NULL:shelfEntry(shelf.grid.first+slot);
}

static void stopShelfMotion(HWND page);
static void setupShelfSheets(HWND page);
static void destroyShelfPresenter(void);
static PageSlices shelfSlices(void);
static void updateShelfProgress(HWND page,BOOL counter);

/* Owner-drawn buttons can paint synchronously on WM_SETTEXT. Never expose
   a partly relabelled page or let a show/hide paint over the moving sheet. */
static void showShelfTile(HWND h,BOOL visible) {
    if(!!(GetWindowLongPtrW(h,GWL_STYLE)&WS_VISIBLE)==visible) return;
    SetWindowPos(h,NULL,0,0,0,0,SWP_NOSIZE|SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE|
                 SWP_NOREDRAW|(visible?SWP_SHOWWINDOW:SWP_HIDEWINDOW));
}

static int currentShelfTile(void) {
    HWND h=GetFocus();
    for(int i=0;i<shelf.grid.shown;i++) if(h==shelf.tiles[i]) return i;
    return -1;
}

static void labelShelfTile(HWND h,const ShelfItem *item) {
    wchar_t name[144],old[144]={0};
    const wchar_t *line=skinLines[item->line].name;
    if(shelf.profile)
        swprintf(name,ARRAYSIZE(name),L"%ls，已拥有 %d / %d 款，查看%ls系列皮肤",
                 line,item->owned,item->total,shelf.index.mine?L"收藏中的":L"全部");
    else swprintf(name,ARRAYSIZE(name),L"%ls，%d 款，查看系列皮肤",line,item->total);
    GetWindowTextW(h,old,ARRAYSIZE(old));
    if(wcscmp(name,old)) SetWindowTextW(h,name);
}

static void layoutShelf(HWND page,BOOL preserveFocus) {
    if(!shelf.ready) return;
    RECT rc;GetClientRect(page,&rc);
    if(rc.right<px(460)||rc.bottom<px(290)) return;
    int slot=currentShelfTile(),at=slot<0?-1:shelf.grid.first+slot;
    int anchor=preserveFocus&&at>=0?at:shelf.anchor;
    shelf.staging=TRUE;
    BOOL preview=shelf.hoverPage!=0;
    shelf.hoverPage=0;
    shelf.grid=lineGrid(rc,shelf.index.count,anchor,shelf.profile);
    ShelfGrid p=shelf.grid;
    shelf.anchor=clamp(anchor,p.first,max(p.first,p.first+p.shown-1));
    Placements moves={0};
    HWND clear=GetDlgItem(page,SHELF_CLEAR),mine=GetDlgItem(page,SHELF_MINE);
    HWND prev=GetDlgItem(page,SHELF_PREV),next=GetDlgItem(page,SHELF_NEXT);
    BOOL hasText=GetWindowTextLengthW(shelf.edit)>0;
    if(!shelf.travel.active){
        int edge=p.query.left+px(37),right=hasText?p.clear.left-px(4):p.query.right-px(12);
        place(&moves,shelf.edit,edge,px(20),max(1,right-edge),px(25));
        placeBox(&moves,clear,p.clear);
        if(shelf.profile) placeBox(&moves,mine,p.mine);
        for(int i=0;i<3;i++) placeBox(&moves,GetDlgItem(page,SHELF_SORT+i),p.sort[i]);
        placeBox(&moves,prev,p.prev);
        placeBox(&moves,next,p.next);
    }
    for(int i=0;i<p.shown;i++){
        const ShelfItem *item=shelfAt(i);
        labelShelfTile(shelf.tiles[i],item);
        placeBox(&moves,shelf.tiles[i],p.slots[i]);
    }
    applyPlacements(&moves);
    BOOL back=p.first>0,forward=p.first+p.shown<shelf.index.count;
    if((!back&&GetFocus()==prev)||(!forward&&GetFocus()==next))
        SetFocus(back?prev:forward?next:shelf.edit);
    EnableWindow(prev,back);EnableWindow(next,forward);
    if(!shelf.travel.active){
        if(!hasText&&GetFocus()==clear) SetFocus(shelf.edit);
        showControl(clear,hasText);
        showControl(mine,shelf.profile);
        SetWindowTextW(mine,shelf.index.mine?L"仅看已拥有，已开启":L"仅看已拥有，已关闭");
    }
    if(slot>=p.shown) SetFocus(shelf.edit);
    for(int i=0;i<SHELF_SLOTS;i++) showShelfTile(shelf.tiles[i],i<p.shown);
    if(slot>=0&&p.shown){
        int nextSlot=clamp(preserveFocus?at-p.first:slot,0,p.shown-1);
        if(GetFocus()!=shelf.tiles[nextSlot]) SetFocus(shelf.tiles[nextSlot]);
    }
    wchar_t title[100];
    swprintf(title,ARRAYSIZE(title),L"系列图鉴，%d 个系列，%d 款皮肤，第 %d / %d 页",
             shelf.index.count,shelf.index.matched,shelf.index.count?p.first/p.capacity+1:0,
             shelf.index.count?p.pages:0);
    if(!shelf.index.mine&&!hasText&&shelf.index.matched<SKIN_COUNT){
        size_t used=wcslen(title);
        swprintf(title+used,ARRAYSIZE(title)-used,L"，另有 %d 款暂无系列",SKIN_COUNT-shelf.index.matched);
    }
    SetWindowTextW(page,title);
    shelf.staging=FALSE;
    if(!shelf.travel.active){
        setupShelfSheets(page);
        RedrawWindow(page,NULL,NULL,RDW_INVALIDATE|RDW_ALLCHILDREN);
    } else if(preview) updateShelfProgress(page,TRUE);
}

static void collectShelf(HWND page,BOOL mine,int order,int anchor) {
    stopShelfMotion(page);
    wchar_t text[128]={0};
    GetWindowTextW(shelf.edit,text,ARRAYSIZE(text));
    shelf.profile=hasLineProfile();
    buildLineIndex(&shelf.index,text,mine&&shelf.profile,order);
    shelf.anchor=anchor;
    shelf.wheel=0;
    shelf.restoredLine=0;
    layoutShelf(page,FALSE);
}

static LRESULT CALLBACK shelfEditProc(HWND edit,UINT msg,WPARAM wp,LPARAM lp,
                                      UINT_PTR sub,DWORD_PTR data) {
    (void)data;
    if(msg==WM_IME_STARTCOMPOSITION){
        shelf.composing=TRUE;
        InvalidateRect(edit,NULL,FALSE);
    }
    if((msg==WM_IME_ENDCOMPOSITION||msg==WM_KILLFOCUS)&&shelf.composing){
        LRESULT result=DefSubclassProc(edit,msg,wp,lp);
        shelf.composing=FALSE;
        if(shelf.ready&&shelf.edit==edit&&shelf.pending){
            shelf.pending=FALSE;
            collectShelf(GetParent(edit),shelf.index.mine,shelf.index.sort,0);
        }
        InvalidateRect(edit,NULL,FALSE);
        return result;
    }
    if((msg==WM_PAINT||msg==WM_PRINTCLIENT)&&!shelf.composing&&!GetWindowTextLengthW(edit))
        return paintSearchCue(edit,msg,wp,lp,TRUE);
    if(msg==WM_NCDESTROY) RemoveWindowSubclass(edit,shelfEditProc,sub);
    return DefSubclassProc(edit,msg,wp,lp);
}

static void createShelf(HWND page) {
    shelf=(LineWorkspace){0};
    BOOL mine=(resumeShelf>=0?resumeShelf:personalPage)&&hasLineProfile();
    LineBookmark bookmark=linePages[mine];
    shelf.edit=control(page,L"EDIT",L"",WS_TABSTOP|ES_AUTOHSCROLL,SHELF_QUERY,0);
    SetWindowSubclass(shelf.edit,shelfEditProc,1,0);
    SendMessageW(shelf.edit,EM_SETLIMITTEXT,ARRAYSIZE(bookmark.text)-1,0);
    SendMessageW(shelf.edit,EM_SETCUEBANNER,TRUE,(LPARAM)L"搜索系列、英雄、皮肤或 ID");
    SetWindowTextW(shelf.edit,bookmark.text);
    pageButton(page,SHELF_CLEAR,L"清空系列搜索");
    pageButton(page,SHELF_MINE,L"仅看已拥有");
    for(int i=0;i<3;i++) pageButton(page,SHELF_SORT+i,lineSortNames[i]);
    enableRapidClicks(pageButton(page,SHELF_PREV,L"上一页"));
    enableRapidClicks(pageButton(page,SHELF_NEXT,L"下一页"));
    for(int i=0;i<SHELF_SLOTS;i++){
        shelf.tiles[i]=pageButton(page,SHELF_FIRST+i,L"");
        showControl(shelf.tiles[i],FALSE);
    }
    shelf.ready=TRUE;
    collectShelf(page,mine,bookmark.sort,bookmark.anchor);
    const ShelfItem *restored=resumeShelf>=0?shelfEntry(shelf.anchor):NULL;
    if(restored) shelf.restoredLine=restored->line+1;
}

static void rememberShelf(void) {
    LineBookmark *bookmark=&linePages[shelf.index.mine];
    if(shelf.edit&&IsWindow(shelf.edit))
        GetWindowTextW(shelf.edit,bookmark->text,ARRAYSIZE(bookmark->text));
    bookmark->anchor=shelf.anchor;
    bookmark->sort=shelf.index.sort;
}

static void destroyShelf(HWND page) {
    if(!shelf.ready) return;
    rememberShelf();
    stopShelfMotion(page);
    destroyShelfPresenter();
    shelf=(LineWorkspace){0};
}

static void paintShelfProgress(HDC dc) {
    ShelfGrid g=shelf.grid;
    COLORREF accent=shelf.index.mine?collectionInk():focusInk();
    wchar_t counter[40];
    int first=shelfDisplayedFirst(&shelf.travel,g.first);
    int at=shelf.index.count?first/g.capacity+1:0;
    BOOL preview=shelf.hoverPage&&shelf.hoverPage!=at;
    if(preview) swprintf(counter,ARRAYSIZE(counter),L"第 %d 页",shelf.hoverPage);
    else swprintf(counter,ARRAYSIZE(counter),L"%d / %d",at,shelf.index.count?g.pages:0);
    labelLine(dc,g.counter,smallFont,preview?accent:C_TEXT,counter,DT_CENTER);
    if(g.pages>1){
        rounded(dc,g.track,C_LINE,C_LINE,3);
        if(preview){
            RECT target=shelfMarker(&g,shelf.hoverPage);
            COLORREF tint=blendColor(C_LINE,accent,56);
            InflateRect(&target,0,px(1));
            rounded(dc,target,tint,tint,4);
        }
        RECT marker=shelfMarker(&g,at);
        if(shelf.travel.sliding){
            RECT a=shelfMarker(&g,1+shelf.travel.from/g.capacity);
            RECT b=shelfMarker(&g,1+shelf.travel.to/g.capacity);
            PageSlices visible=shelfSlices();
            int share=MulDiv(visible.newWidth,MOTION_FULL,visible.oldWidth+visible.newWidth);
            marker.left=mixPosition(a.left,b.left,share);
            marker.right=mixPosition(a.right,b.right,share);
        }
        if(shelf.hoverPage==at) InflateRect(&marker,0,px(1));
        rounded(dc,marker,accent,accent,4);
    }
}

/* Redrawing the counter and track as a single invalid region includes
   every card between them. Present the two small strips independently. */
static void updateShelfProgress(HWND page,BOOL counter) {
    HDC dc=GetDC(page);
    RECT band[]={shelf.grid.track,shelf.grid.counter};
    InflateRect(&band[0],0,px(3));
    for(int i=0;i<1+counter;i++){
        if(!dc){InvalidateRect(page,&band[i],FALSE);continue;}
        PaintLayer layer=beginLayer(dc,band[i]);
        fillColor(layer.dc,band[i],C_PAGE);
        paintShelfProgress(layer.dc);
        endLayer(layer);
    }
    if(dc) ReleaseDC(page,dc);
}

static void paintShelfHeading(HDC dc,RECT rc) {
    ShelfGrid g=shelf.grid;
    if(!shelf.ready||!g.capacity) return;
    SetBkMode(dc,TRANSPARENT);
    fillColor(dc,boxAt(0,0,rc.right,px(64)),C_SURFACE);
    fillColor(dc,boxAt(0,px(64)-1,rc.right,1),C_LINE);
    int left=px(72);
    if(g.query.left>px(288)){
        drawCrest(dc,px(86),px(32),px(32),C_SURFACE,0);
        left=px(112);
    }
    labelLine(dc,(RECT){left,0,g.query.left-px(8),px(64)},sectionFont,C_TEXT,L"系列图鉴",DT_LEFT);
    if(g.query.left>px(550)){
        labelLine(dc,(RECT){left+px(91),0,g.query.left-px(12),px(64)},smallFont,C_MUTED,
                  L"按客户端系列归类",DT_LEFT);
    }
    COLORREF accent=shelf.index.mine?collectionInk():focusInk();
    BOOL focused=GetFocus()==shelf.edit;
    rounded(dc,g.query,C_PAGE,focused?accent:C_LINE,14);
    symbol(dc,boxAt(g.query.left+px(10),g.query.top,px(21),g.query.bottom-g.query.top),
           0xE721,focused?accent:C_MUTED);
    int mid=(g.summary.top+g.summary.bottom)/2;
    wchar_t heading[44],name[70];
    swprintf(heading,ARRAYSIZE(heading),L"%d 个系列",shelf.index.count);
    swprintf(name,ARRAYSIZE(name),L"%d 款%ls",shelf.index.matched,
             GetWindowTextLengthW(shelf.edit)?L"匹配皮肤":shelf.index.mine?L"已拥有皮肤":L"皮肤");
    int w=labelWidth(dc,sectionFont,heading);
    labelLine(dc,g.summary,sectionFont,C_TEXT,heading,DT_LEFT);
    int start=g.summary.left+w+px(19);
    if(!shelf.index.mine&&!GetWindowTextLengthW(shelf.edit)&&shelf.index.matched<SKIN_COUNT){
        wchar_t totals[70];
        swprintf(totals,ARRAYSIZE(totals),L"%d 款已归类  ·  %d 款暂无系列",
                 shelf.index.matched,SKIN_COUNT-shelf.index.matched);
        if(start+labelWidth(dc,smallFont,totals)>=g.summary.right)
            swprintf(totals,ARRAYSIZE(totals),L"已归类 %d  ·  暂无系列 %d",
                     shelf.index.matched,SKIN_COUNT-shelf.index.matched);
        if(start+labelWidth(dc,smallFont,totals)<g.summary.right) wcscpy(name,totals);
    }
    if(start+labelWidth(dc,smallFont,name)<g.summary.right){
        fillColor(dc,boxAt(start-px(10),mid-px(6),1,px(12)),C_LINE);
        labelLine(dc,(RECT){start,g.summary.top,g.summary.right,g.summary.bottom},smallFont,C_MUTED,name,DT_LEFT);
    }
    if(!shelf.index.count){
        int center=rc.right/2,y=(rc.bottom+g.summary.bottom)/2-px(39);
        rounded(dc,boxAt(center-px(23),y-px(23),px(46),px(46)),palette->soft,palette->soft,42);
        symbol(dc,boxAt(center-px(19),y-px(19),px(38),px(38)),0xE721,C_MUTED);
        labelLine(dc,boxAt(0,y+px(33),rc.right,px(33)),sectionFont,C_TEXT,
                  shelf.index.mine?L"收藏中没有匹配的系列":L"没有匹配的系列",DT_CENTER);
        labelLine(dc,boxAt(0,y+px(69),rc.right,px(24)),smallFont,C_MUTED,
                  shelf.index.mine?L"试试关闭「仅看已拥有」，或更换关键词":L"试试英雄名或皮肤 ID。未收录系列的皮肤可在图鉴中查找",DT_CENTER);
    }
    paintShelfProgress(dc);
}

static void hoverShelfTrack(HWND page,int target) {
    if(target==shelf.hoverPage) return;
    if(target&&!shelf.hoverPage){
        TRACKMOUSEEVENT track={sizeof(track),TME_LEAVE,page,0};
        if(!TrackMouseEvent(&track)) return;
    }
    shelf.hoverPage=target;
    updateShelfProgress(page,TRUE);
}

static void paintShelfTool(const DRAWITEMSTRUCT *item) {
    HDC dc=item->hDC;
    int id=(int)item->CtlID;
    RECT r=item->rcItem;
    BOOL sort=id>=SHELF_SORT&&id<SHELF_SORT+3;
    BOOL mine=id==SHELF_MINE;
    BOOL checked=(sort&&id-SHELF_SORT==shelf.index.sort)||(mine&&shelf.index.mine);
    BOOL focus=(item->itemState&ODS_FOCUS)&&!(item->itemState&ODS_NOFOCUSRECT);
    BOOL enabled=!(item->itemState&ODS_DISABLED);
    ButtonState state=buttonState(item->hwndItem,(item->itemState&ODS_SELECTED)!=0,checked);
    COLORREF accent=mine||shelf.index.mine?collectionInk():focusInk();
    COLORREF paper=mine?C_SURFACE:C_PAGE;
    COLORREF ink=checked?accent:!enabled?blendColor(C_MUTED,C_PAGE,48):C_MUTED;
    fillColor(dc,r,paper);
    if(enabled) ink=blendColor(ink,accent,state.hover);
    COLORREF fill=sort||id==SHELF_CLEAR?paper:C_SURFACE;
    if(mine) fill=C_PAGE;
    if(checked) fill=blendColor(C_SURFACE,accent,darkMode?18:10);
    if(enabled) fill=blendColor(fill,accent,state.hover/12+state.press/10);
    COLORREF edge=checked?blendColor(C_LINE,accent,54):sort||id==SHELF_CLEAR?fill:C_LINE;
    if(animateControls&&state.press>40) InflateRect(&r,-1,-1);
    rounded(dc,r,fill,edge,12);
    if(sort) labelLine(dc,r,checked?boldFont:smallFont,ink,lineSortNames[id-SHELF_SORT],DT_CENTER);
    else if(mine){
        BOOL compact=r.right-r.left<px(100);
        const wchar_t *label=compact?L"已拥有":L"仅看已拥有";
        int x=(r.right+r.left-labelWidth(dc,smallFont,label)-px(23))/2;
        symbol(dc,boxAt(x,r.top,px(19),r.bottom-r.top),checked?0xE73A:0xE739,ink);
        r.left=x+px(23);
        labelLine(dc,r,smallFont,ink,label,DT_LEFT);
    } else {
        wchar_t glyph=id==SHELF_PREV?0xE76B:id==SHELF_NEXT?0xE76C:0xE711;
        symbol(dc,r,glyph,ink);
    }
    if(focus) focusOutline(dc,item->rcItem,accent,2);
}

typedef struct {
    RECT name,sub,mark,arrow;
    HFONT face;
    int margin,caption;
    BOOL lead;
} ShelfCaption;

static ShelfCaption shelfCaption(HDC dc,RECT r,const wchar_t *text,BOOL lead) {
    int width=r.right-r.left,height=r.bottom-r.top;
    int m=px(lead?24:width<px(241)?12:16);
    int row=px(lead?40:27),bottom=r.bottom-px(lead?21:11);
    int sub=px(lead?25:21),end=r.right-m;
    RECT name={r.left+m,bottom-sub-row,end,bottom-sub};
    HFONT faces[]={lead?titleFont:sectionFont,lead?displayFont:heroFont,boldFont,smallFont,miniFont};
    HFONT face=miniFont;
    for(unsigned i=0;i<ARRAYSIZE(faces);i++){
        face=faces[i];
        if(labelWidth(dc,face,text)<=name.right-name.left) break;
    }
    int size=px(lead?35:26);
    RECT arrow=boxAt(end-size,bottom-size+(lead?0:px(2)),size,size);
    if(name.right-name.left>=labelWidth(dc,face,text)+size+px(10))
        name.right=arrow.left-px(6);
    else {
        arrow.top=bottom-sub;
        arrow.bottom=bottom;
    }
    RECT info=boxAt(name.left,name.bottom,arrow.left-px(6)-name.left,sub);
    int tagY=r.top+px(lead?19:10),tagH=px(lead?28:23);
    RECT mark=height>=px(145)?boxAt(name.left,tagY,px(lead?86:62),tagH):(RECT){0};
    return (ShelfCaption){name,info,mark,arrow,face,m,name.top,lead};
}

static void drawShelfCard(const DRAWITEMSTRUCT *item,const ShelfItem *entry,ButtonState state) {
    int slot=(int)item->CtlID-SHELF_FIRST;
    HDC dc=item->hDC;
    RECT r=item->rcItem;
    fillColor(dc,r,C_PAGE);
    if(!entry) return;
    /* Keep the card we came from identifiable for mouse users too. The
       cue follows the series across a resize and disappears on focus loss. */
    BOOL focus=(item->itemState&ODS_FOCUS)&&
               (!(item->itemState&ODS_NOFOCUSRECT)||shelf.restoredLine==entry->line+1);
    BOOL lead=slot==0&&shelf.grid.featured;
    int inset=animateControls?MulDiv(px(2),state.press,100):0;
    InflateRect(&r,-inset,-inset);
    const wchar_t *name=skinLines[entry->line].name;
    ShelfCaption cap=shelfCaption(dc,r,name,lead);
    int h=r.bottom-r.top;
    int radius=lead?22:16;
    COLORREF deep=shelf.index.mine?RGB(6,27,32):RGB(9,19,36);
    COLORREF mint=RGB(152,245,215),gold=RGB(255,218,154);
    COLORREF accent=shelf.index.mine?mint:gold;
    SkinCard tile={.index=entry->art};
    int save=clipRounded(dc,r,radius);
    fillColor(dc,r,deep);
    POINT subject={0};
    if(loadCardArt(item->hwndItem,&tile)){
        int zoom=1000+MulDiv(52,state.hover,100);
        ArtFraming crop=frameCard;
        if(lead) crop=(ArtFraming){57,33,23,44,1000,1360,70};
        SkinFrame frame=skinFrame(tile.width,tile.height,r,tile.index,crop,zoom);
        reserveCaption(&frame,cap.caption);
        subject=frame.subject;
        paintCardArtwork(dc,&tile,frame);
        int shift=min(h/2,px(lead?115:65));
        int y=max((int)r.top,cap.caption-shift);
        RECT shade={r.left,y,r.right,min(frame.dest.bottom,cap.caption+px(9))};
        shadeOverlay(dc,shade,deep,0,176,TRUE);
        shade.top=shade.bottom;shade.bottom=frame.dest.bottom;
        shadeOverlay(dc,shade,deep,176,frame.dest.bottom<r.bottom?255:246,TRUE);
    }
    if(save) RestoreDC(dc,save);
    if(entry->patch&&!IsRectEmpty(&cap.mark)){
        RECT safe=cap.mark;
        InflateRect(&safe,px(12),px(13));
        if(!PtInRect(&safe,subject)){
            rounded(dc,cap.mark,RGB(14,35,54),RGB(138,140,126),12);
            if(lead){
                int y=(cap.mark.top+cap.mark.bottom)/2;
                lozenge(dc,boxAt(cap.mark.left+px(11),y-px(5),px(8),px(10)),gold);
                cap.mark.left+=px(15);
            }
            labelLine(dc,cap.mark,lead?boldFont:miniFont,gold,PATCH_LABEL,DT_CENTER);
        }
    }
    RECT shadow=cap.name;
    OffsetRect(&shadow,0,px(1));
    labelLine(dc,shadow,cap.face,RGB(4,10,19),name,DT_LEFT);
    labelLine(dc,cap.name,cap.face,RGB(254,254,255),name,DT_LEFT);
    wchar_t info[80];
    if(shelf.profile)
        swprintf(info,ARRAYSIZE(info),L"%d 款  ·  已拥有 %d 款",entry->total,entry->owned);
    else swprintf(info,ARRAYSIZE(info),L"%d 款皮肤",entry->total);
    HFONT subFace=lead?font:smallFont;
    if(labelWidth(dc,subFace,info)>cap.sub.right-cap.sub.left) subFace=miniFont;
    labelLine(dc,cap.sub,subFace,shelf.profile&&entry->owned?mint:RGB(215,230,245),info,DT_LEFT);
    if(lead){
        COLORREF fill=blendColor(RGB(27,44,64),accent,state.hover/4);
        rounded(dc,cap.arrow,fill,blendColor(fill,accent,54),36);
    }
    int move=MulDiv(px(3),state.hover,100);
    OffsetRect(&cap.arrow,move,0);
    symbol(dc,cap.arrow,0xE72A,blendColor(lead?accent:RGB(202,220,241),accent,state.hover));
    outline(dc,r,blendColor(C_LINE,accent,focus?100:state.hover),radius,1);
    if(focus){
        InflateRect(&r,-px(3),-px(3));
        outline(dc,r,accent,radius-4,px(2));
    }
}

#include "shelf_surface.h"

static void openShelfEntry(HWND page,int at) {
    const ShelfItem *item=shelfEntry(at);
    if(!item||shelf.composing) return;
    int art=item->art;
    const SkinLine *line=skinLines+item->line;
    BOOL mine=shelf.index.mine;
    shelf.anchor=at;
    HWND owner=GetParent(page);
    rememberShelf();
    rememberLocation(TRUE);
    beginPageChange();
    closeWorkspace();
    openShelfResults(owner,line,mine,art);
    finishPageChange(owner);
}

static void chooseShelfItem(HWND page,int slot) {
    if(slot>=0&&slot<shelf.grid.shown) openShelfEntry(page,shelf.grid.first+slot);
}

/* Mouse input belongs to the card under the pointer, even if it has moved
   across a native button boundary. Keyboard and accessibility activation
   use the requested page. Blank gutters never activate a hidden result. */
static int movingShelfEntry(RECT client,POINT pt) {
    if(!PtInRect(&shelf.viewport,pt)) return -1;
    PageSlices s=shelfSlices();
    int x=pt.x-shelf.viewport.left,first;
    if(x>=s.oldX&&x<s.oldX+s.oldWidth){
        first=shelf.travel.from;
        pt.x+=s.oldSource-s.oldX;
    } else if(x>=s.newX&&x<s.newX+s.newWidth){
        first=shelf.travel.to;
        pt.x+=s.newSource-s.newX;
    } else return -1;
    ShelfGrid shown=lineGrid(client,shelf.index.count,first,shelf.profile);
    for(int i=0;i<shown.shown;i++) if(PtInRect(&shown.slots[i],pt)) return first+i;
    return -1;
}

static BOOL pressMovingShelf(HWND page,HWND child,POINT point) {
    if(!shelf.travel.active||shelf.composing) return FALSE;
    MapWindowPoints(child,page,&point,1);
    if(!PtInRect(&shelf.viewport,point)) return FALSE;
    RECT client;
    GetClientRect(page,&client);
    int at=movingShelfEntry(client,point);
    if(at>=0){
        SetCapture(page);
        if(GetCapture()==page){
            shelf.mouseEntry=at+1;
            shelf.pressedAt=point;
        }
    }
    return TRUE;
}

static void releaseMovingShelf(HWND page,POINT pt) {
    int at=shelf.mouseEntry-1;
    shelf.mouseEntry=0;
    if(GetCapture()!=page) return;
    ReleaseCapture();
    if(at>=0&&abs(pt.x-shelf.pressedAt.x)<=px(6)&&abs(pt.y-shelf.pressedAt.y)<=px(6))
        openShelfEntry(page,at);
}

static void shelfCommand(HWND page,int id,int code) {
    if(!shelf.ready) return;
    if(id==SHELF_QUERY){
        if(code==EN_CHANGE){
            if(shelf.composing) shelf.pending=TRUE;
            else collectShelf(page,shelf.index.mine,shelf.index.sort,0);
        } else if(code==EN_SETFOCUS||code==EN_KILLFOCUS)
            InvalidateRect(page,&shelf.grid.query,FALSE);
        return;
    }
    if(code!=BN_CLICKED||shelf.composing) return;
    if(id==SHELF_CLEAR){
        SetFocus(shelf.edit);SetWindowTextW(shelf.edit,L"");return;
    }
    if(id==SHELF_MINE&&shelf.profile){
        rememberShelf();
        collectShelf(page,!shelf.index.mine,shelf.index.sort,0);return;
    }
    if(id>=SHELF_SORT&&id<SHELF_SORT+3){
        if(id-SHELF_SORT!=shelf.index.sort) collectShelf(page,shelf.index.mine,id-SHELF_SORT,0);
        return;
    }
    if(id==SHELF_PREV||id==SHELF_NEXT){changeShelfPage(page,id==SHELF_NEXT?1:-1);return;}
    if(id>=SHELF_FIRST&&id<SHELF_FIRST+SHELF_SLOTS) chooseShelfItem(page,id-SHELF_FIRST);
}

/* Use screen geometry rather than a fixed row stride: the lead illustration
   can span two rows. Prefer a neighbour with an overlapping edge. */
static int shelfNeighbour(const ShelfGrid *p,int at,WPARAM key) {
    if(at<0||at>=p->shown) return -1;
    RECT a=p->slots[at];
    int best=-1,bestCost=INT_MAX;
    BOOL x=key==VK_LEFT||key==VK_RIGHT;
    for(int i=0;i<p->shown;i++){
        RECT b=p->slots[i];
        int dist=key==VK_RIGHT?b.left-a.right:key==VK_LEFT?a.left-b.right:
                 key==VK_DOWN?b.top-a.bottom:a.top-b.bottom;
        if(dist<0) continue;
        if(x?(a.top>=b.bottom||b.top>=a.bottom):(a.left>=b.right||b.left>=a.right)) continue;
        int align=x?abs(a.top-b.top):abs(a.left-b.left);
        int cost=dist*8+align;
        if(cost<bestCost){bestCost=cost;best=i;}
    }
    return best;
}

static BOOL shelfKey(HWND page,WPARAM key) {
    if(!shelf.ready||shelf.composing) return FALSE;
    HWND focused=GetFocus();
    BOOL ctrl=(GetKeyState(VK_CONTROL)&0x8000)!=0;
    if(ctrl&&key=='F'){
        SetFocus(shelf.edit);SendMessageW(shelf.edit,EM_SETSEL,0,-1);return TRUE;
    }
    if(ctrl&&key=='3'){closeWorkspace();return TRUE;}
    if(key==VK_NEXT||key==VK_PRIOR){
        changeShelfPage(page,key==VK_NEXT?1:-1);return TRUE;
    }
    if(focused==shelf.edit){
        if(ctrl&&!(GetKeyState(VK_SHIFT)&0x8000)&&!(GetKeyState(VK_MENU)&0x8000)){
            if(key=='A'){SendMessageW(shelf.edit,EM_SETSEL,0,-1);return TRUE;}
            if(key==VK_BACK||key==VK_DELETE){
                eraseSearchWord(shelf.edit,key==VK_BACK);return TRUE;
            }
        }
        if(key==VK_RETURN){chooseShelfItem(page,0);return TRUE;}
        if(key==VK_DOWN){
            if(shelf.grid.shown) SetFocus(shelf.tiles[0]);
            return TRUE;
        }
        return FALSE;
    }
    if(key==VK_RETURN&&focused&&IsChild(page,focused)){
        SendMessageW(focused,BM_CLICK,0,0);return TRUE;
    }
    int at=currentShelfTile();
    if(at<0) return FALSE;
    if(key==VK_HOME||key==VK_END){
        int last=key==VK_HOME?0:shelf.grid.pages-1;
        changeShelfPage(page,last-shelf.grid.first/shelf.grid.capacity);
        shelf.anchor=key==VK_HOME?0:max(0,shelf.index.count-1);
        if(shelf.grid.shown) SetFocus(shelf.tiles[key==VK_HOME?0:shelf.grid.shown-1]);
        return TRUE;
    }
    if(key<VK_LEFT||key>VK_DOWN) return FALSE;
    int next=shelfNeighbour(&shelf.grid,at,key);
    if(next>=0) SetFocus(shelf.tiles[next]);
    else if(key==VK_UP) SetFocus(shelf.edit);
    else if(key==VK_RIGHT||key==VK_DOWN){
        if(shelf.grid.first+shelf.grid.shown<shelf.index.count){
            changeShelfPage(page,1);SetFocus(shelf.tiles[0]);
        }
    } else if(key==VK_LEFT&&shelf.grid.first>0){
        changeShelfPage(page,-1);SetFocus(shelf.tiles[shelf.grid.shown-1]);
    }
    return TRUE;
}
#endif

