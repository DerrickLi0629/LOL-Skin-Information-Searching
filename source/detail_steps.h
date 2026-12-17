#ifndef LOL_DETAIL_STEPS_H
#define LOL_DETAIL_STEPS_H

/* Navigation always uses the existing, ordered result set. In an unfiltered
   directory keep the current hero. Searches and filters can span heroes.
   Unlisted client IDs have no skin document and remain in the results. */
typedef struct {
    int count,at,target[2];
    BOOL singleHero;
} DetailRoute;

typedef struct {
    RECT button[2],caption;
    BOOL illustrated;
} DetailSteps;

static DetailRoute detailRoute;
static DetailSteps detailSteps;

static DetailRoute adjacentSkins(int skin) {
    DetailRoute route={.target={-1,-1}};
    if(skin<0||skin>=SKIN_COUNT) return route;
    int at=resultSlots[skin];
    if(at<0||at>=resultTotal||resultOrder[at]!=skin) return route;
    int first=0,end=resultTotal;
    while(end>0&&resultOrder[end-1]>=SKIN_COUNT) end--;
    if(!filtersActive&&!*displayedQuery.words){
        const wchar_t *hero=skins[skin].hero;
        int stop=end;
        first=at;
        end=at+1;
        while(first>0&&!wcscmp(skins[resultOrder[first-1]].hero,hero)) first--;
        while(end<stop&&!wcscmp(skins[resultOrder[end]].hero,hero)) end++;
    }
    route.count=end-first;
    route.at=at-first;
    if(route.count>1){
        route.target[0]=resultOrder[at>first?at-1:end-1];
        route.target[1]=resultOrder[at+1<end?at+1:first];
        route.singleHero=!wcscmp(skins[resultOrder[first]].hero,skins[resultOrder[end-1]].hero);
    }
    return route;
}

static void createDetailSteps(void) {
    for(int i=0;i<2;i++){
        hDetailStep[i]=control(hDetail,L"BUTTON",L"",WS_TABSTOP|BS_NOTIFY,ID_DETAIL_PREV+i,0);
        showControl(hDetailStep[i],FALSE);
    }
}

/* Only spend space left after the complete note, including its bottom
   margin. A shorter pane still supports Left and Right from the detail. */
static DetailSteps detailStepBounds(RECT rc,int documentBottom,int count) {
    DetailSteps p={0};
    int left=px(18),right=rc.right-left,span=right-left,gap=px(10);
    int bottom=rc.bottom-px(12),freeHeight=bottom-documentBottom;
    if(count<2||freeHeight+px(6)<px(33)||span<px(204)) return p;
    int columns=count==2?1:2;
    int width=(span-gap*(columns-1))/columns;
    int maximum=clamp(MulDiv(width,82,100),px(128),px(201))+px(35);
    int top=bottom-min(freeHeight,maximum);
    if(width>=px(153)&&freeHeight>=px(71)){
        p.illustrated=TRUE;
        if(freeHeight>=px(106)){
            p.caption=(RECT){left,top,right,top+px(27)};
            top+=px(35);
        }
        p.button[1]=(RECT){right-width,top,right,bottom};
        if(columns==2) p.button[0]=(RECT){left,top,right-width-gap,bottom};
    } else {
        int w=clamp((span-px(84))/2,px(59),px(101));
        top=bottom-px(33);
        p.button[1]=(RECT){right-w,top,right,bottom};
        if(columns==2) p.button[0]=(RECT){left,top,left+w,bottom};
        p.caption=(RECT){columns==2?left+w:left,top,right-w,bottom};
    }
    return p;
}

static BOOL layoutDetailSteps(HWND h,RECT rc) {
    detailSteps=detailStepBounds(rc,detailTotal+detailHeadingHeight,selected>=0?detailRoute.count:0);
    Placements moves={0};
    BOOL visible=FALSE;
    for(int i=0;i<2;i++){
        HWND button=hDetailStep[i];
        RECT r=detailSteps.button[i];
        int skin=detailRoute.target[i];
        if(!button) continue;
        if(IsRectEmpty(&r)||skin<0){
            if(button==GetFocus()) SetFocus(h);
            if(hWorkspace&&workspaceOrigin==button) workspaceOrigin=h;
            showControl(button,FALSE);
            continue;
        }
        wchar_t name[160],old[160]={0};
        swprintf(name,ARRAYSIZE(name),L"%ls · %ls",i?L"下一款":L"上一款",skins[skin].name);
        GetWindowTextW(button,old,ARRAYSIZE(old));
        if(wcscmp(name,old)) SetWindowTextW(button,name);
        place(&moves,button,r.left,r.top,r.right-r.left,r.bottom-r.top);
        visible=TRUE;
    }
    applyPlacements(&moves);
    for(int i=0;i<2;i++){
        HWND button=hDetailStep[i];
        if(button&&!IsRectEmpty(&detailSteps.button[i])){
            showControl(button,TRUE);
            InvalidateRect(button,NULL,FALSE);
        }
    }
    return visible;
}

static void refreshDetailSteps(int skin) {
    if(selected<0||!detailSteps.illustrated) return;
    for(int i=0;i<2;i++)
        if(hDetailStep[i]&&detailRoute.target[i]==skin&&!IsRectEmpty(&detailSteps.button[i]))
            InvalidateRect(hDetailStep[i],NULL,FALSE);
}

static void drawDetailPosition(HDC dc) {
    RECT box=detailSteps.caption;
    if(IsRectEmpty(&box)||detailRoute.count<2) return;
    wchar_t count[48];
    swprintf(count,ARRAYSIZE(count),L"%d / %d",detailRoute.at+1,detailRoute.count);
    if(detailSteps.illustrated){
        const wchar_t *title=detailRoute.singleHero?
                             (personalPage?L"同英雄收藏":L"同英雄皮肤"):L"当前结果";
        labelLine(dc,box,heroFont,C_TEXT,title,DT_LEFT);
        labelLine(dc,box,smallFont,C_MUTED,count,DT_RIGHT);
    } else {
        HFONT face=labelWidth(dc,smallFont,count)+px(8)<=box.right-box.left?smallFont:miniFont;
        labelLine(dc,box,face,C_MUTED,count,detailRoute.count==2?DT_LEFT:DT_CENTER);
    }
}

/* Keep subjects out of the direction label. Panning may already be at
   the left edge of the original. In that case move just the photo,
   retaining its aspect ratio and feather the exposed margin. */
static SkinFrame stepArtwork(int iw,int ih,RECT r,int target,int zoom,int caption,int edge) {
    ArtFraming layout=frameCard;
    layout.x=69;
    layout.y=37;
    SkinFrame frame=skinFrame(iw,ih,r,target,layout,zoom);
    reserveCaption(&frame,caption);
    int w=r.right-r.left,sw=frame.sample.right-frame.sample.left;
    int dx=max(0,edge+px(15)-frame.subject.x);
    if(dx&&dx<w&&sw>1){
        frame.sample.right-=min(sw-1,MulDiv(dx,sw,w));
        frame.dest.left+=dx;
        int x=MulDiv(iw,skinFocus(target).x,100)-frame.sample.left;
        frame.subject.x=frame.dest.left+MulDiv(x,w-dx,frame.sample.right-frame.sample.left);
    }
    return frame;
}

static void drawDetailStep(const DRAWITEMSTRUCT *item) {
    HDC dc=item->hDC;
    RECT r=item->rcItem;
    fillColor(dc,r,C_SURFACE);
    int side=item->CtlID-ID_DETAIL_PREV;
    if((unsigned)side>=ARRAYSIZE(hDetailStep)||selected<0) return;
    int target=detailRoute.target[side];
    if(target<0||target>=SKIN_COUNT) return;
    BOOL focus=(item->itemState&ODS_FOCUS)&&!(item->itemState&ODS_NOFOCUSRECT);
    ButtonState state=buttonState(item->hwndItem,(item->itemState&ODS_SELECTED)!=0,FALSE);
    int press=MulDiv(px(1),state.press,100);
    InflateRect(&r,-press,-press);
    int w=r.right-r.left,h=r.bottom-r.top;
    COLORREF edge=blendColor(C_LINE,focusInk(),focus?100:state.hover);
    COLORREF accent=personalPage?RGB(160,245,214):RGB(255,222,162);
    const wchar_t *label=side?L"下一款":L"上一款";
    int dx=MulDiv(px(side?3:-3),state.hover,100);
    if(!detailSteps.illustrated){
        COLORREF bg=blendColor(palette->header,focusInk(),state.hover/11+state.press/13);
        rounded(dc,r,bg,edge,13);
        COLORREF ink=blendColor(C_TEXT,focusInk(),state.hover);
        int text=labelWidth(dc,smallFont,label);
        int pad=w>=text+px(25)?px(20):0;
        RECT name=boxAt(r.left+(w-text-pad)/2+(side?0:pad),r.top,text+1,h);
        labelLine(dc,name,smallFont,ink,label,DT_CENTER);
        if(pad){
            int x=(side?name.right:name.left-pad)+dx;
            symbol(dc,boxAt(x,r.top,pad,h),side?0xE76C:0xE76B,ink);
        }
    } else {
        COLORREF night=personalPage?RGB(8,32,40):RGB(10,23,42);
        int inset=px(w<px(183)?10:13);
        CardLines title=cardTitle(dc,skins[target].name,w,w-2*inset,TRUE);
        int height=title.line[1][0]?2*title.height:px(23);
        int x=r.left+inset;
        int caption=r.bottom-height-px(6);
        int first=min(r.top+px(8),caption-px(23));
        int text=labelWidth(dc,smallFont,label);
        int clip=clipRounded(dc,r,15);
        fillColor(dc,r,night);
        SkinCard tile={.index=target};
        if(loadCardArt(item->hwndItem,&tile)){
            int zoom=1000+MulDiv(54,state.hover,100);
            int edge=x+text+px(24);
            SkinFrame frame=stepArtwork(tile.width,tile.height,r,target,zoom,caption,edge);
            paintCardArtwork(dc,&tile,frame);
            RECT shade=frame.dest;
            shade.right=min(r.right,max(edge,shade.left+px(9)));
            shadeOverlay(dc,shade,night,255,176,FALSE);
            shade.left=shade.right;
            shade.right=min(r.right,shade.left+min(px(115),w/3));
            shadeOverlay(dc,shade,night,176,0,FALSE);
            shade=r;
            shade.bottom=caption;
            shade.top=max(r.top,caption-px(33));
            shadeOverlay(dc,shade,night,0,151,TRUE);
            shade.top=shade.bottom;shade.bottom=frame.dest.bottom;
            shadeOverlay(dc,shade,night,151,frame.dest.bottom<r.bottom?255:245,TRUE);
        }
        if(clip) RestoreDC(dc,clip);
        RECT head=boxAt(x+(side?0:px(20)),first,text+1,px(21));
        labelLine(dc,head,smallFont,accent,label,DT_LEFT);
        symbol(dc,boxAt((side?head.right:x-px(3))+dx,first,px(20),px(21)),side?0xE72A:0xE72B,accent);
        for(int line=0;line<2&&title.line[line][0];line++){
            RECT box=boxAt(x,caption+line*title.height,w-2*inset,title.line[1][0]?title.height:height);
            cardInk(dc,box,&title,line,RGB(255,255,255));
        }
        outline(dc,r,edge,15,1);
    }
    if(focus) focusOutline(dc,r,detailSteps.illustrated?accent:focusInk(),3);
}
#endif
