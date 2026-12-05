#ifndef LOL_FILTER_VIEW_H
#define LOL_FILTER_VIEW_H

static HWND hTierLabel,hOwnershipLabel,hFilterHelp,hResetFilters,hSortLabel;
static HWND tierChoices[7],ownershipChoices[3];

static HWND createFilterChoice(HWND parent,const wchar_t *label,int id,BOOL first) {
    DWORD style=WS_CHILD|BS_AUTORADIOBUTTON|BS_PUSHLIKE;
    if(first) style|=WS_GROUP|WS_TABSTOP;
    HWND h=CreateWindowExW(0,L"BUTTON",label,style,0,0,0,0,parent,(HMENU)(INT_PTR)id,instance,NULL);
    SendMessageW(h,WM_SETFONT,(WPARAM)boldFont,FALSE);
    return h;
}

static void createFilterBar(HWND window) {
    const wchar_t *tiers[]={L"全部",L"T0",L"T1",L"T2",L"T3",L"T4",L"T5"};
    const wchar_t *ownership[]={L"全部",L"已拥有",L"未拥有"};
    hTierLabel=control(window,L"STATIC",L"品质",SS_CENTERIMAGE,0,0);
    for(unsigned i=0;i<ARRAYSIZE(tierChoices);i++)
        tierChoices[i]=createFilterChoice(window,tiers[i],ID_TIER_FIRST+i,i==0);
    hOwnershipLabel=control(window,L"STATIC",L"拥有状态",SS_CENTERIMAGE,0,0);
    for(unsigned i=0;i<ARRAYSIZE(ownershipChoices);i++)
        ownershipChoices[i]=createFilterChoice(window,ownership[i],ID_OWN_FIRST+i,i==0);
    hFilterHelp=control(window,L"STATIC",L"导入收藏后可按拥有状态筛选",SS_CENTERIMAGE|SS_ENDELLIPSIS,0,0);
    hResetFilters=control(window,L"BUTTON",L"重置筛选",WS_GROUP|WS_TABSTOP,ID_RESET_FILTERS,0);
    hSortLabel=control(window,L"STATIC",L"英雄排序",SS_CENTERIMAGE,0,0);
    hCollectionSort=control(window,L"COMBOBOX",L"",CBS_DROPDOWNLIST|CBS_OWNERDRAWFIXED|CBS_HASSTRINGS|WS_TABSTOP,
                            ID_COLLECTION_SORT,0);
    const wchar_t *orders[]={L"图鉴顺序",L"拥有最多",L"收集率最高"};
    for(unsigned i=0;i<ARRAYSIZE(orders);i++) SendMessageW(hCollectionSort,CB_ADDSTRING,0,(LPARAM)orders[i]);
    collectionSort=settingsFile[0]?clamp((int)GetPrivateProfileIntW(L"Interface",L"CollectionSort",0,settingsFile),0,SORT_PROGRESS):0;
    SendMessageW(hCollectionSort,CB_SETCURSEL,collectionSort,0);
    SendMessageW(hCollectionSort,CB_SETITEMHEIGHT,(WPARAM)-1,px(23));
    SetWindowSubclass(hCollectionSort,profileFrameProc,1,0);
    HWND captions[]={hTierLabel,hOwnershipLabel,hFilterHelp,hSortLabel};
    for(unsigned i=0;i<ARRAYSIZE(captions);i++) SendMessageW(captions[i],WM_SETFONT,(WPARAM)smallFont,FALSE);
}

static BOOL isFilterChoice(UINT id) {
    return (id>=ID_TIER_FIRST&&id<ID_TIER_FIRST+ARRAYSIZE(tierChoices))||
           (id>=ID_OWN_FIRST&&id<ID_OWN_FIRST+ARRAYSIZE(ownershipChoices));
}

static LRESULT paintFilterChoice(NMCUSTOMDRAW *draw) {
    if(draw->dwDrawStage!=CDDS_PREPAINT) return CDRF_DODEFAULT;
    HWND h=draw->hdr.hwndFrom;
    HDC dc=draw->hdc;
    RECT cell=draw->rc;
    BOOL checked=SendMessageW(h,BM_GETCHECK,0,0)==BST_CHECKED;
    BOOL hot=(draw->uItemState&(CDIS_HOT|CDIS_SELECTED))!=0;
    fillColor(dc,cell,C_SURFACE);
    wchar_t label[24];
    GetWindowTextW(h,label,ARRAYSIZE(label));
    COLORREF accent=darkMode?RGB(245,211,149):RGB(112,76,27);
    if(label[0]==L'T'){
        accent=tierColor(label);
    }
    COLORREF border=checked?accent:hot?C_MUTED:C_LINE;
    COLORREF bg=checked?blendColor(C_SURFACE,accent,darkMode?22:12):hot?palette->soft:C_SURFACE;
    rounded(dc,cell,bg,border,9);
    HGDIOBJ old=SelectObject(dc,checked?boldFont:font);
    SetBkMode(dc,TRANSPARENT);SetTextColor(dc,checked?accent:C_TEXT);
    DrawTextW(dc,label,-1,&cell,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);
    if(GetFocus()==h&&!(SendMessageW(h,WM_QUERYUISTATE,0,0)&UISF_HIDEFOCUS)){
        focusOutline(dc,cell,focusInk(),3);
    }
    SelectObject(dc,old);
    return CDRF_SKIPDEFAULT;
}

static void placeFilterControl(HWND h,int x,int y,int width,BOOL show) {
    if(show) MoveWindow(h,x,y,width,px(30),TRUE);
    ShowWindow(h,show?SW_SHOWNA:SW_HIDE);
}

static void layoutFilters(PageLayout p) {
    int top=p.searchTop+px(64),x=p.left+px(14),width=p.end-p.left;
    BOOL open=filtersOpen&&!showImportWelcome()&&!compactDetail();
    BOOL twoRows=width<px(personalPage?670:780);
    BOOL hasAccount=activeCollection.account.key[0]!=0;
    placeFilterControl(hTierLabel,x,top,px(43),open);
    x+=px(43);
    int step=clamp((width-px(155))/7,px(34),px(44));
    for(unsigned i=0;i<ARRAYSIZE(tierChoices);i++){
        placeFilterControl(tierChoices[i],x,top,step-px(4),open);
        x+=step;
    }
    x=twoRows?p.left+px(14):x+px(18);
    int second=twoRows?top+px(36):top;
    BOOL sorting=open&&personalPage;
    placeFilterControl(hSortLabel,x,second,px(60),sorting);
    if(sorting) MoveWindow(hCollectionSort,x+px(62),second+px(1),px(124),px(160),TRUE);
    showControl(hCollectionSort,sorting);
    BOOL ownership=open&&!personalPage&&hasAccount;
    placeFilterControl(hOwnershipLabel,x,second,px(66),ownership);
    placeFilterControl(hFilterHelp,x,second,p.end-x-px(100),open&&!personalPage&&!hasAccount);
    x+=px(66);
    for(unsigned i=0;i<ARRAYSIZE(ownershipChoices);i++){
        placeFilterControl(ownershipChoices[i],x,second,px(60),ownership);
        x+=px(64);
    }
    placeFilterControl(hResetFilters,p.end-px(90),top,px(76),open);
}

static void syncFilterControls(void) {
    int tier=tierFilters[personalPage],ownership=appliedOwnershipFilter();
    if(SendMessageW(tierChoices[tier],BM_GETCHECK,0,0)!=BST_CHECKED)
        CheckRadioButton(GetParent(hList),ID_TIER_FIRST,ID_TIER_FIRST+6,ID_TIER_FIRST+tier);
    if(SendMessageW(ownershipChoices[ownership],BM_GETCHECK,0,0)!=BST_CHECKED)
        CheckRadioButton(GetParent(hList),ID_OWN_FIRST,ID_OWN_FIRST+2,ID_OWN_FIRST+ownership);
    EnableWindow(hResetFilters,tier||ownership!=OWNERSHIP_ANY);
    BOOL showOwnership=filtersOpen&&!compactDetail()&&!personalPage&&activeCollection.account.key[0];
    if(filtersOpen&&showOwnership!=((GetWindowLongPtrW(hOwnershipLabel,GWL_STYLE)&WS_VISIBLE)!=0)){
        RECT rc;GetClientRect(GetParent(hList),&rc);
        layoutFilters(pageLayout(rc));
    }
}

static void resetFilters(void) {
    tierFilters[personalPage]=0;
    if(!personalPage) ownershipFilter=OWNERSHIP_ANY;
}

static void applyFilterChoice(HWND window,UINT id) {
    if(id==ID_RESET_FILTERS){
        if(GetFocus()==hResetFilters) SetFocus(hFilter);
        resetFilters();
    }
    else if(id>=ID_OWN_FIRST){
        if(personalPage||!activeCollection.account.key[0]) return;
        ownershipFilter=(int)(id-ID_OWN_FIRST);
    } else tierFilters[personalPage]=(int)(id-ID_TIER_FIRST);
    KillTimer(window,1);
    renderCatalog(TRUE,INT_MIN);
}

#endif
