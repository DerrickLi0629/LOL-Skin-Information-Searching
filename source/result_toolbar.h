#ifndef LOL_RESULT_TOOLBAR_H
#define LOL_RESULT_TOOLBAR_H

/* List and gallery share a single heading and count. Keep the two view
   switches in the same place in either mode. On narrow panes the controls
   keep their tooltips and accessible names while the short labels drop out. */
static BOOL densityLabel,showDensity;
static const wchar_t *const densityNames[GALLERY_LEVELS]={L"紧凑",L"标准",L"大图",L"特大"};

static void updateResultHeading(void) {
    if(!hResultsLabel) return;
    const wchar_t *title=galleryActive()?L"皮肤画廊":*displayedQuery.words?L"查询结果":
                         filtersActive?L"筛选结果":personalPage?L"收藏目录":L"英雄目录";
    stageCaption(hResultsLabel,title);
    if(hBack) SetWindowTextW(hBack,galleryActive()?L"返回画廊":L"返回列表");
    for(unsigned i=0;i<ARRAYSIZE(hViewButtons);i++)
        if(hViewButtons[i]) SendMessageW(hViewButtons[i],BM_SETCHECK,
                              (i==1)==galleryActive()?BST_CHECKED:BST_UNCHECKED,0);
}

static void updateResultCount(int available) {
    if(!hResultCount) return;
    wchar_t label[96],old[96];
    if(available>=px(166))
        swprintf(label,ARRAYSIZE(label),L"%d 位英雄  ·  %d 款皮肤",resultHeroes,resultTotal);
    else if(available>=px(137))
        swprintf(label,ARRAYSIZE(label),L"%d 英雄  ·  %d 皮肤",resultHeroes,resultTotal);
    else swprintf(label,ARRAYSIZE(label),available<px(78)?L"%d 款":L"%d 款皮肤",resultTotal);
    GetWindowTextW(hResultCount,old,ARRAYSIZE(old));
    if(wcscmp(old,label)) stageCaption(hResultCount,label);
}

static void enableDensityButtons(void) {
    for(int i=0;i<3;i++){
        HWND h=hDensity[i];
        if(!h) continue;
        BOOL enabled=i==1||(i==0?galleryLevel>0:galleryLevel<GALLERY_LEVELS-1);
        if(!enabled&&GetFocus()==h&&IsWindowVisible(hGallery)) SetFocus(hGallery);
        if(IsWindowEnabled(h)!=enabled) EnableWindow(h,enabled);
    }
    wchar_t name[64];
    swprintf(name,ARRAYSIZE(name),L"画廊大小 · %ls，恢复标准大小",densityNames[galleryLevel]);
    SetWindowTextW(hDensity[1],name);
    InvalidateRect(hDensity[1],NULL,FALSE);
}

static void showResultTools(BOOL visible) {
    for(int i=0;i<2;i++) showControl(hViewButtons[i],visible);
    for(int i=0;i<3;i++){
        BOOL show=visible&&galleryActive()&&showDensity&&(i!=1||densityLabel);
        if(!show&&GetFocus()==hDensity[i]&&IsWindowVisible(resultControl())) SetFocus(resultControl());
        showControl(hDensity[i],show);
    }
}

static BOOL compactInspectAction(void) {
    return compactWindow&&(!personalPage||ListView_GetNextItem(hList,-1,LVNI_SELECTED)>=0);
}

static void placeResultTools(PageLayout p,Placements *moves) {
    int end=p.split-px(compactInspectAction()?114:7);
    int room=end-p.left;
    int mode=px(room>=px(474)?66:33);
    int y=p.top-px(38);
    for(int i=1;i>=0;i--){
        end-=mode;
        place(moves,hViewButtons[i],end,y,mode,px(30));
        if(i) end-=px(4);
    }
    showDensity=room>=px(300);
    densityLabel=room>=px(380);
    if(galleryActive()&&showDensity){
        end-=px(12);
        for(int i=2;i>=0;i--){
            if(i==1&&!densityLabel) continue;
            int w=px(i==1?44:29);
            end-=w;
            place(moves,hDensity[i],end,y,w,px(30));
            if(i) end-=px(2);
        }
    }
    int left=p.left+px(99),width=max(1,end-left-px(8));
    place(moves,hResultCount,left,p.top-px(37),width,px(30));
    updateResultCount(width);
}

static void arrangeResultTools(HWND window) {
    RECT rc;GetClientRect(window,&rc);
    Placements moves={0};
    placeResultTools(pageLayout(rc),&moves);
    applyPlacements(&moves);
}

static void drawViewSwitch(const DRAWITEMSTRUCT *item) {
    BOOL grid=item->CtlID==ID_VIEW_GRID;
    BOOL active=galleryActive()==grid;
    HDC dc=item->hDC;
    RECT r=item->rcItem;
    ButtonState state=buttonState(item->hwndItem,item->itemState&ODS_SELECTED,active);
    COLORREF ink=blendColor(blendColor(C_MUTED,C_TEXT,state.hover),focusInk(),state.check);
    COLORREF base=blendColor(C_SURFACE,focusInk(),state.check*(darkMode?14:9)/100);
    COLORREF fill=blendColor(base,ink,(state.hover+state.press)/10);
    COLORREF edge=blendColor(C_LINE,ink,7+state.check*45/100+state.hover/3);
    fillColor(dc,r,C_PAGE);
    int shift=MulDiv(px(1),state.press,100);
    InflateRect(&r,-shift,-shift);
    rounded(dc,r,fill,edge,13);
    BOOL labeled=r.right-r.left>=px(55);
    int x=labeled?r.left+px(17):(r.left+r.right)/2,y=(r.top+r.bottom)/2;
    if(grid){
        int side=px(6),gap=px(2);
        COLORREF tileFill=blendColor(fill,ink,state.check);
        for(int col=0;col<2;col++) for(int row=0;row<2;row++){
            RECT tile=boxAt(x+(col?gap/2:-side-gap/2),y+(row?gap/2:-side-gap/2),side,side);
            rounded(dc,tile,tileFill,ink,3);
        }
    } else {
        for(int i=-1;i<=1;i++){
            int cy=y+i*px(5);
            rounded(dc,boxAt(x-px(8),cy-px(1),px(3),px(3)),ink,ink,3);
            fillColor(dc,boxAt(x-px(3),cy,px(11),max(1,px(1))),ink);
        }
    }
    if(labeled){
        RECT label={x+px(12),r.top,r.right-px(6),r.bottom};
        labelLine(dc,label,smallFont,ink,grid?L"画廊":L"列表",DT_CENTER);
    }
    if((item->itemState&ODS_FOCUS)&&!(item->itemState&ODS_NOFOCUSRECT))
        focusOutline(dc,r,ink,2);
}

static void drawDensityButton(const DRAWITEMSTRUCT *item) {
    int step=item->CtlID-ID_DENSITY_RESET;
    HDC dc=item->hDC;
    RECT r=item->rcItem;
    BOOL disabled=(item->itemState&ODS_DISABLED)!=0;
    ButtonState state=buttonState(item->hwndItem,item->itemState&ODS_SELECTED,FALSE);
    COLORREF ink=disabled?blendColor(C_MUTED,C_PAGE,58):blendColor(C_MUTED,focusInk(),state.hover);
    COLORREF fill=blendColor(C_PAGE,focusInk(),(state.hover+state.press)/9);
    fillColor(dc,r,C_PAGE);
    int shift=MulDiv(px(1),state.press,100);
    InflateRect(&r,-shift,-shift);
    if(state.hover||state.press)
        rounded(dc,r,fill,blendColor(fill,ink,(state.hover+state.press)/6),12);
    if(step){
        int x=(r.left+r.right)/2,y=(r.top+r.bottom)/2;
        int radius=px(6)-shift,t=max(1,px(1));
        fillColor(dc,boxAt(x-radius,y-t/2,radius*2+t,t),ink);
        if(step>0) fillColor(dc,boxAt(x-t/2,y-radius,t,2*radius+t),ink);
    } else labelLine(dc,r,smallFont,ink,densityNames[galleryLevel],DT_CENTER);
    if((item->itemState&ODS_FOCUS)&&!(item->itemState&ODS_NOFOCUSRECT))
        focusOutline(dc,r,focusInk(),2);
}
#endif
