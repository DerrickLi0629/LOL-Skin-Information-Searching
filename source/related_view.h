#ifndef LOL_RELATED_VIEW_H
#define LOL_RELATED_VIEW_H
#include "related_geometry.h"

/* Exact searches often occupy only two native list rows. Use unoccupied
   space for a separate, clearly labelled artwork browser. Nothing here is
   inserted in the list, gallery, result order or their selection. */
enum { RELATED_TIMER=47,RELATED_MS=268 };
static struct {
    HWND cards[RELATED_LIMIT],prev,next;
    ButtonMotion motion[RELATED_LIMIT+2];
    BOOL ready;
    int keys[SKIN_COUNT],count,group,focusAfterLayout;
    RelatedGrid grid;
    struct { int firstMatch,anchor; } tab[2];
    uint64_t started,until;
    PageTurn turn;
} related;

static void createRelated(HWND owner) {
    for(int i=0;i<RELATED_LIMIT+2;i++){
        int id=i==RELATED_LIMIT?ID_RELATED_PREV:
               i==RELATED_LIMIT+1?ID_RELATED_NEXT:ID_RELATED_FIRST+i;
        const wchar_t *name=i==RELATED_LIMIT?L"上一组原画":i==RELATED_LIMIT+1?L"下一组原画":L"";
        HWND h=control(owner,L"BUTTON",name,(!i||i>=RELATED_LIMIT)?WS_TABSTOP:0,id,0);
        if(!h) return;
        showControl(h,FALSE);
        SetWindowSubclass(h,buttonSubclass,1,(DWORD_PTR)&related.motion[i]);
        if(i<RELATED_LIMIT) related.cards[i]=h;
        else if(i==RELATED_LIMIT) related.prev=h;
        else related.next=h;
    }
    related.ready=TRUE;
}

static BOOL relatedControl(int id) {
    return id==ID_RELATED_PREV||id==ID_RELATED_NEXT||
           (id>=ID_RELATED_FIRST&&id<ID_RELATED_FIRST+RELATED_LIMIT);
}

static int relatedKeyAt(int slot) {
    int row=related.grid.first+slot;
    if(slot<0||slot>=related.grid.shown||row>=related.count) return -1;
    return related.keys[row];
}

static void indexRelated(void) {
    related.count=0;
    related.group=-1;
    if(!related.ready||!displayedQuery.words[0]||resultTotal<1||resultTotal>3||
       resultHeroes!=1||resultOrder[0]>=SKIN_COUNT) return;
    int first=resultOrder[0],group=skinGroup[first];
    for(int i=1;i<resultTotal;i++)
        if(resultOrder[i]>=SKIN_COUNT||skinGroup[resultOrder[i]]!=group) return;
    int tier=tierFilters[personalPage],owner=appliedOwnershipFilter();
    for(int key=groups[group].head;key>=0;key=nextSkin[key]){
        if(matching[key]||(personalPage&&!ownedCatalog[key])) continue;
        if(!(scopeMask(&skins[key])&(1u<<scopeFilters[personalPage]))) continue;
        if(!skinPassesFilters(&skins[key],tier,owner,ownedCatalog[key])) continue;
        if(findSplash(wcstoul(skins[key].id,NULL,10)))
            related.keys[related.count++]=key;
    }
    related.group=group;
    if(related.tab[personalPage].firstMatch!=first+1)
        related.tab[personalPage].anchor=0;
    related.tab[personalPage].firstMatch=first+1;
}

static void stopRelated(HWND owner) {
    endPageTurn(&related.turn);
    if(related.until) KillTimer(owner,RELATED_TIMER);
    related.started=related.until=0;
}

static void animateRelated(HWND owner,BOOL entering) {
    if(!related.grid.shown||!animateControls||liveGalleryResize()||hWorkspace) return;
    uint64_t now=motionNow();
    if(!related.until&&!SetTimer(owner,RELATED_TIMER,MOTION_FRAME,NULL)) return;
    if(entering) related.started=now;
    uint64_t end=now+(entering?RELATED_MS:142);
    related.until=max(related.until,end);
}

static void tickRelated(HWND owner) {
    if(!animateControls||!related.grid.shown||hWorkspace||liveGalleryResize()||
       motionNow()>=related.until) stopRelated(owner);
    for(int i=0;i<related.grid.shown;i++) InvalidateRect(related.cards[i],NULL,FALSE);
}

static void refreshRelatedThumbnail(int key) {
    for(int i=0;i<related.grid.shown;i++) if(relatedKeyAt(i)==key){
        animateRelated(GetParent(hList),FALSE);
        InvalidateRect(related.cards[i],NULL,FALSE);
        return;
    }
}

static int expandedResultsHeight(int width,int height) {
    if(galleryActive()) return galleryNaturalGrid(width,height,scale,resultTotal,galleryLevel).content;
    RECT header,row;
    int head=px(36),step=px(CATALOG_ROW);
    if(GetWindowRect(ListView_GetHeader(hList),&header)) head=max(head,header.bottom-header.top);
    if(ListView_GetItemRect(hList,0,&row,LVIR_BOUNDS)) step=max(step,row.bottom-row.top);
    return head+(1+resultTotal)*step+px(5);
}

static void placeRelatedControl(Placements *moves,HWND h,PageLayout p,GalleryBox b) {
    place(moves,h,p.left+1+b.left,p.top+1+b.top,b.right-b.left,b.bottom-b.top);
}

static int placeRelated(PageLayout p,Placements *moves,BOOL keepFocus) {
    /* A slot can refer to a different artwork after a column break. Keep
       the absolute image index, including when another page owns focus. */
    HWND current=hWorkspace?workspaceOrigin:GetFocus();
    int slot=current?GetDlgCtrlID(current)-ID_RELATED_FIRST:-1;
    int target=-1;
    if(keepFocus&&slot>=0&&slot<RELATED_LIMIT&&current==related.cards[slot]){
        if(hWorkspace&&workspaceKind==PAGE_ART&&artView.fromRelated)
            target=related.tab[personalPage].anchor;
        else if(slot<related.grid.shown) target=related.grid.first+slot;
        if(target>=0&&target<related.count) related.tab[personalPage].anchor=target;
    }
    int width=p.split-p.left-2,height=p.bottom-p.top-2;
    RelatedGrid next={.split=height};
    if(related.count&&emptyState==RESULTS_AVAILABLE&&!compactDetail())
        next=relatedGrid(width,height,expandedResultsHeight(width,height),scale,related.count,
                         related.tab[personalPage].anchor);
    if(next.pages>1){
        placeRelatedControl(moves,related.prev,p,next.previous);
        placeRelatedControl(moves,related.next,p,next.next);
    }
    for(int i=0;i<next.shown;i++) placeRelatedControl(moves,related.cards[i],p,next.card[i]);
    related.focusAfterLayout=target>=next.first&&target<next.first+next.shown?target-next.first:-1;
    related.grid=next;
    return next.split;
}

static void showRelated(HWND owner) {
    RelatedGrid *g=&related.grid;
    if(!g->shown||liveGalleryResize()) stopRelated(owner);
    HWND focus=hWorkspace?workspaceOrigin:GetFocus();
    int selectedSlot=focus?GetDlgCtrlID(focus)-ID_RELATED_FIRST:-1;
    if(related.focusAfterLayout>=0){
        HWND next=related.cards[related.focusAfterLayout];
        if(hWorkspace) workspaceOrigin=next;
        else if(focus!=next){
            showControl(next,TRUE);
            SetFocus(next);
        }
    } else if(!hWorkspace&&((selectedSlot>=g->shown&&selectedSlot<RELATED_LIMIT)||
              (focus&&(focus==related.next||focus==related.prev)&&g->pages<=1))){
        HWND fallback=compactDetail()?hDetail:IsWindowVisible(resultControl())?resultControl():hQuery;
        SetFocus(g->shown?related.cards[0]:fallback);
    }
    for(int i=0;i<RELATED_LIMIT;i++){
        HWND h=related.cards[i];
        int key=relatedKeyAt(i);
        if(key>=0){
            wchar_t name[180],old[180]={0};
            swprintf(name,ARRAYSIZE(name),L"预览原画 · %ls",skins[key].name);
            GetWindowTextW(h,old,ARRAYSIZE(old));
            if(wcscmp(old,name)) SetWindowTextW(h,name);
        }
        showControl(h,key>=0);
    }
    showControl(related.prev,g->pages>1);
    showControl(related.next,g->pages>1);
}

static void updateRelated(BOOL rebuild) {
    BOOL previous=related.grid.shown!=0;
    if(rebuild){
        stopRelated(GetParent(hList));
        indexRelated();
    }
    if(!previous&&!related.count) return;
    HWND owner=GetParent(hList);
    RECT rc;
    if(!owner||!GetClientRect(owner,&rc)||IsIconic(owner)) return;
    layoutPanes(owner,pageLayout(rc));
    if(rebuild||!previous) animateRelated(owner,TRUE);
}

static void drawRelatedHeading(HDC dc,PageLayout p) {
    RelatedGrid *g=&related.grid;
    if(!g->shown||!related.count||related.group<0||compactDetail()) return;
    int x=p.left+1+px(14),right=p.split-1-px(14);
    int y=p.top+1+g->header;
    fillColor(dc,boxAt(x,p.top+1+g->split,right-x,1),C_LINE);
    if(g->pages>1){
        wchar_t page[32];
        swprintf(page,ARRAYSIZE(page),L"%d / %d",1+g->first/g->capacity,g->pages);
        RECT label={p.left+1+g->previous.right,y-px(14),p.left+1+g->next.left,y+px(14)};
        labelLine(dc,label,smallFont,C_MUTED,page,DT_CENTER);
        right=p.left+1+g->previous.left-px(10);
    }
    wchar_t title[128],count[64];
    swprintf(title,ARRAYSIZE(title),personalPage?L"%ls的其他收藏":L"%ls的其他皮肤",
             groups[related.group].name);
    swprintf(count,ARRAYSIZE(count),filtersActive?L"筛选后 %d 款  ·  单击预览原画":
             L"%d 款  ·  单击预览原画",related.count);
    HFONT face=sectionFont;
    int titleWidth=labelWidth(dc,face,title);
    if(titleWidth+px(30)>right-x){
        face=boldFont;
        titleWidth=labelWidth(dc,face,title);
    }
    if(titleWidth+px(30)<=right-x){
        symbol(dc,boxAt(x,y-px(14),px(20),px(28)),0xEB9F,focusInk());
        x+=px(28);
    }
    labelLine(dc,(RECT){x,y-px(15),right,y+px(15)},face,C_TEXT,title,DT_LEFT);
    x+=titleWidth+px(12);
    if(labelWidth(dc,smallFont,count)>right-x)
        swprintf(count,ARRAYSIZE(count),L"%d 款",related.count);
    if(labelWidth(dc,smallFont,count)<=right-x)
        labelLine(dc,(RECT){x,y-px(15),right,y+px(15)},smallFont,C_MUTED,count,DT_LEFT);
}

static void paintRelatedButton(const DRAWITEMSTRUCT *item,BOOL still) {
    HDC dc=item->hDC;
    RECT r=item->rcItem;
    fillColor(dc,r,C_SURFACE);
    int id=(int)item->CtlID;
    BOOL focus=(item->itemState&ODS_FOCUS)&&!(item->itemState&ODS_NOFOCUSRECT);
    ButtonState state=buttonState(item->hwndItem,item->itemState&ODS_SELECTED,FALSE);
    if(id==ID_RELATED_PREV||id==ID_RELATED_NEXT){
        BOOL forward=id==ID_RELATED_NEXT;
        COLORREF ink=focusInk();
        COLORREF shade=blendColor(C_SURFACE,ink,5+(state.hover+state.press)/12);
        rounded(dc,r,shade,blendColor(C_LINE,ink,state.hover*3/4),12);
        if(focus) focusOutline(dc,r,ink,3);
        OffsetRect(&r,MulDiv(px(forward?2:-2),state.hover,100),MulDiv(px(1),state.press,100));
        symbol(dc,r,forward?0xE76C:0xE76B,ink);
        return;
    }
    int slot=id-ID_RELATED_FIRST,key=relatedKeyAt(slot);
    if(key<0) return;
    uint64_t now=motionNow();
    BOOL reveal=!still&&related.until&&animateControls&&!liveGalleryResize();
    SkinCard card={.index=key,.entry=MOTION_FULL,.hover=state.hover,.press=state.press};
    if(reveal&&related.started)
        card.entry=easeOut(staggeredPhase(motionPhase(now-related.started,RELATED_MS),slot*29));
    if(liveGalleryResize()){
        /* Keep glyphs at their native size during a live divider drag. */
        int w=r.right-r.left,h=r.bottom-r.top;
        int dx=(w%px(10))/2,dy=min(max(0,(h-px(111))/2),(h%px(6))/2);
        InflateRect(&r,-dx,-dy);
    }
    drawPosterCard(dc,r,card,FALSE,now,reveal);
    if(focus) focusOutline(dc,r,RGB(246,249,255),4);
}

static void drawRelatedButton(const DRAWITEMSTRUCT *item) {
    int slot=(int)item->CtlID-ID_RELATED_FIRST;
    if(slot>=0&&slot<related.grid.shown&&
       slidePageTile(&related.turn,slot,relatedKeyAt(slot),item,
                     related.started,RELATED_MS,paintRelatedButton)) return;
    paintRelatedButton(item,FALSE);
}

static void selectRelatedPage(int target,int direction) {
    if(target<0||target>=related.count||!related.grid.shown) return;
    if(target>=related.grid.first&&target<related.grid.first+related.grid.shown) return;
    HWND owner=GetParent(hList);
    PageTurn page=currentPage(owner,related.cards,related.grid.shown,direction,drawRelatedButton);
    stopRelated(owner);
    related.tab[personalPage].anchor=target;
    RECT rc;GetClientRect(owner,&rc);
    PageLayout p=pageLayout(rc);
    Placements moves={0};
    placeRelated(p,&moves,FALSE);
    applyPlacements(&moves);
    showRelated(owner);
    animateRelated(owner,TRUE);
    if(related.started) related.turn=page;
    else endPageTurn(&page);
    RECT dirty={p.left,p.top+1+related.grid.split,p.split,p.bottom};
    RedrawWindow(owner,&dirty,NULL,RDW_INVALIDATE|RDW_ALLCHILDREN);
}

static void openRelatedArt(HWND owner,int slot) {
    int key=relatedKeyAt(slot);
    if(key<0||hWorkspace||!IsWindowVisible(related.cards[slot])) return;
    const Splash *art=findSplash(wcstoul(skins[key].id,NULL,10));
    HBITMAP image=decodeSplash(art);
    if(!image) return;
    int index=related.grid.first+slot;
    related.tab[personalPage].anchor=index;
    artView=(ArtPreview){.art=art,.original=image,.count=related.count,.index=index,.fromRelated=TRUE};
    memcpy(artView.rows,related.keys,related.count*sizeof(related.keys[0]));
    SetFocus(related.cards[slot]);
    if(!openWorkspace(owner,PAGE_ART)) freeArtPreview(owner);
}

static void handleRelated(HWND owner,int id) {
    if(!related.grid.shown||queryComposing||hWorkspace||applyPendingSearch(owner)) return;
    if(id==ID_RELATED_PREV||id==ID_RELATED_NEXT){
        int pages=related.grid.pages;
        int page=related.grid.first/related.grid.capacity;
        int next=(page+(id==ID_RELATED_NEXT?1:-1)+pages)%pages;
        selectRelatedPage(next*related.grid.capacity,id==ID_RELATED_NEXT?1:-1);
    } else openRelatedArt(owner,id-ID_RELATED_FIRST);
}

static BOOL relatedNavigation(WPARAM key) {
    if(!related.grid.shown) return FALSE;
    int slot=GetDlgCtrlID(GetFocus())-ID_RELATED_FIRST;
    if(relatedKeyAt(slot)<0||GetFocus()!=related.cards[slot]) return FALSE;
    int target=related.grid.first+slot;
    switch(key){
    case VK_LEFT:target--;break;
    case VK_RIGHT:target++;break;
    case VK_UP:target-=related.grid.columns;break;
    case VK_DOWN:target+=related.grid.columns;break;
    case VK_HOME:target=0;break;
    case VK_END:target=related.count-1;break;
    case VK_PRIOR:target-=related.grid.capacity;break;
    case VK_NEXT:target+=related.grid.capacity;break;
    default:return FALSE;
    }
    target=clamp(target,0,related.count-1);
    selectRelatedPage(target,target<related.grid.first?-1:1);
    related.tab[personalPage].anchor=target;
    int next=target-related.grid.first;
    if(relatedKeyAt(next)>=0) SetFocus(related.cards[next]);
    return TRUE;
}
#endif
