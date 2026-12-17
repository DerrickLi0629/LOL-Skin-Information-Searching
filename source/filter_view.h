#ifndef LOL_FILTER_VIEW_H
#define LOL_FILTER_VIEW_H

static HWND hTierLabel,hOwnershipLabel,hFilterHelp,hResetFilters,hSortLabel;
static HWND tierChoices[7],ownershipChoices[3],scopeChoices[SCOPE_COUNT],hScopeLabel,hSnapshot;
static const wchar_t *const compactScopes[SCOPE_COUNT]={
    L"全部",L"商城",L"限时",L"国服",L"海外",L"折算",L"待核"
};
enum { TIER_COUNT_WIDTH=60, OWNER_COUNT_WIDTH=88, FILTER_ALL_EXTRA=12 };
static const wchar_t *const tierNames[]={L"全部",L"T0",L"T1",L"T2",L"T3",L"T4",L"T5"};
static const wchar_t *const ownershipNames[]={L"全部",L"已拥有",L"未拥有"};

static HWND createFilterChoice(HWND parent,const wchar_t *label,int id,BOOL first) {
    DWORD style=WS_CHILD|WS_CLIPSIBLINGS|BS_AUTORADIOBUTTON|BS_PUSHLIKE;
    if(first) style|=WS_GROUP|WS_TABSTOP;
    HWND h=CreateWindowExW(0,L"BUTTON",label,style,0,0,0,0,parent,(HMENU)(INT_PTR)id,instance,NULL);
    SendMessageW(h,WM_SETFONT,(WPARAM)boldFont,FALSE);
    return h;
}

static void createFilterBar(HWND window) {
    hTierLabel=control(window,L"STATIC",L"品质",SS_CENTERIMAGE,0,0);
    for(unsigned i=0;i<ARRAYSIZE(tierChoices);i++)
        tierChoices[i]=createFilterChoice(window,tierNames[i],ID_TIER_FIRST+i,i==0);
    hOwnershipLabel=control(window,L"STATIC",L"拥有状态",SS_CENTERIMAGE,0,0);
    for(unsigned i=0;i<ARRAYSIZE(ownershipChoices);i++)
        ownershipChoices[i]=createFilterChoice(window,ownershipNames[i],ID_OWN_FIRST+i,i==0);
    hScopeLabel=control(window,L"STATIC",L"资料",SS_CENTERIMAGE,0,0);
    for(unsigned i=0;i<SCOPE_COUNT;i++)
        scopeChoices[i]=createFilterChoice(window,scopeNames[i],ID_SCOPE_FIRST+i,i==0);
    hSnapshot=control(window,L"STATIC",L"核对日  " STORE_SNAPSHOT_DAY,SS_CENTERIMAGE|SS_RIGHT,0,0);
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
    HWND captions[]={hTierLabel,hOwnershipLabel,hFilterHelp,hSortLabel,hScopeLabel,hSnapshot};
    for(unsigned i=0;i<ARRAYSIZE(captions);i++) SendMessageW(captions[i],WM_SETFONT,(WPARAM)smallFont,FALSE);
}

static BOOL isFilterChoice(UINT id) {
    return (id>=ID_TIER_FIRST&&id<ID_TIER_FIRST+ARRAYSIZE(tierChoices))||
           (id>=ID_OWN_FIRST&&id<ID_OWN_FIRST+ARRAYSIZE(ownershipChoices))||
           (id>=ID_SCOPE_FIRST&&id<ID_SCOPE_FIRST+SCOPE_COUNT);
}

static LRESULT paintFilterChoice(NMCUSTOMDRAW *draw) {
    if(draw->dwDrawStage!=CDDS_PREPAINT) return CDRF_DODEFAULT;
    HWND h=draw->hdr.hwndFrom;
    HDC dc=draw->hdc;
    RECT cell=draw->rc;
    BOOL checked=SendMessageW(h,BM_GETCHECK,0,0)==BST_CHECKED;
    ButtonState state=buttonState(h,(draw->uItemState&CDIS_SELECTED)!=0,checked);
    fillColor(dc,cell,C_SURFACE);
    BOOL tier=draw->hdr.idFrom<ID_OWN_FIRST,scope=draw->hdr.idFrom>=ID_SCOPE_FIRST;
    int choice=(int)draw->hdr.idFrom-(tier?ID_TIER_FIRST:scope?ID_SCOPE_FIRST:ID_OWN_FIRST);
    int count=tier?searchCounts.tiers[choice]:scope?searchCounts.scopes[choice]:searchCounts.ownership[choice];
    int width=draw->rc.right-draw->rc.left;
    const wchar_t *label=tier?tierNames[choice]:scope?
        (width<px(65)?compactScopes[choice]:scopeNames[choice]):ownershipNames[choice];
    COLORREF accent=tier&&choice?tierColor(label):!tier&&!scope&&choice==OWNERSHIP_OWNED?collectionInk():focusInk();
    if(scope){
        if(choice==SCOPE_SHOP||choice==SCOPE_CN) accent=collectionInk();
        else if(choice==SCOPE_PENDING||choice==SCOPE_TIMED) accent=palette->warning;
        else if(choice) accent=lineInk();
    }
    COLORREF idle=blendColor(palette->header,palette->soft,state.hover);
    COLORREF border=blendColor(blendColor(idle,C_MUTED,state.hover*2/3),
                               blendColor(C_SURFACE,accent,70),state.check);
    COLORREF bg=blendColor(idle,blendColor(C_SURFACE,accent,darkMode?20:10),state.check);
    bg=blendColor(bg,accent,state.press/9);
    if(animateControls&&state.press>40) InflateRect(&cell,-1,-1);
    rounded(dc,cell,bg,border,13);
    COLORREF ink=checked||(tier&&choice)?accent:C_TEXT;
    if(!count&&!checked) ink=blendColor(ink,C_MUTED,64);
    wchar_t number[16];
    swprintf(number,ARRAYSIZE(number),L"%d",count);
    int left=labelWidth(dc,boldFont,label),right=labelWidth(dc,miniFont,number);
    /* Reserve four digits for every count in the group. Changing the query
       never moves the controls or makes individual counts pop in and out. */
    int gap=width-left-right>=px(17)?px(6):px(4);
    BOOL counted=width>=(tier?px(TIER_COUNT_WIDTH)+(choice?0:px(FILTER_ALL_EXTRA)):scope?px(104):px(OWNER_COUNT_WIDTH));
    if(counted&&width>=left+gap+right+px(6)){
        int x=draw->rc.left+(width-left-gap-right)/2;
        RECT title=draw->rc,num=draw->rc;
        title.left=x;title.right=x+left+px(2);
        num.left=x+left+gap;num.right=num.left+right+px(2);
        labelLine(dc,title,boldFont,ink,label,DT_LEFT);
        labelLine(dc,num,miniFont,checked?accent:C_MUTED,number,DT_LEFT);
    } else labelLine(dc,cell,boldFont,ink,label,DT_CENTER);
    if(GetFocus()==h&&!(SendMessageW(h,WM_QUERYUISTATE,0,0)&UISF_HIDEFOCUS)){
        focusOutline(dc,cell,focusInk(),3);
    }
    return CDRF_SKIPDEFAULT;
}

static void layoutFilters(PageLayout p) {
    int top=p.searchTop+px(64),start=p.left+px(14),width=p.end-p.left;
    BOOL open=filtersOpen&&!showImportWelcome()&&!compactDetail();
    BOOL twoRows=wrapFilters(width);
    BOOL sorting=open&&personalPage;
    BOOL ownership=open&&!personalPage&&activeCollection.account.key[0];
    BOOL help=open&&!personalPage&&!ownership;
    int second=twoRows?top+px(36):top;
    int third=second+px(36);
    BOOL stamp=open&&width>=px(978);
    if(open){
        Placements row={0};
        int height=px(30),x=start+px(38),end=p.end-px(102);
        int gap=px(14),label=px(64),groupMin=ownership?label+3*px(58):px(186);
        int tierRoom=(twoRows?p.end-px(14):end-gap-groupMin)-x-px(FILTER_ALL_EXTRA);
        int step=min(tierRoom/7,px(81));
        /* Available room changes with the side rail, account and window.
           Keep the compact labels together, or show counts for all of them. */
        if(step<px(TIER_COUNT_WIDTH)+px(5)) step=min(step,px(46));
        int gutter=step>px(46)?px(5):px(4);
        place(&row,hTierLabel,start,top,px(38),height);
        for(unsigned i=0;i<ARRAYSIZE(tierChoices);i++){
            int span=step+(i==0?px(FILTER_ALL_EXTRA):0);
            place(&row,tierChoices[i],x,top,span-gutter,height);
            x+=span;
        }
        x=twoRows?start:x+gap;
        if(sorting){
            place(&row,hSortLabel,x,second,px(60),height);
            place(&row,hCollectionSort,x+px(62),second+px(1),px(124),px(160));
        } else if(ownership){
            place(&row,hOwnershipLabel,x,second,label,height);
            x+=label;
            int span=min(px(108),(end-x)/3);
            if(span<px(OWNER_COUNT_WIDTH)+px(4)) span=min(span,px(70));
            for(unsigned i=0;i<ARRAYSIZE(ownershipChoices);i++,x+=span)
                place(&row,ownershipChoices[i],x,second,span-px(4),height);
        } else if(help) place(&row,hFilterHelp,x,second,end-x,height);
        place(&row,hResetFilters,p.end-px(90),second,px(76),height);
        place(&row,hScopeLabel,start,third,px(38),height);
        int begin=start+px(38);
        int room=p.end-px(14)-begin-(stamp?px(151):0);
        int col=min(px(122),room/SCOPE_COUNT);
        int space=px(col<px(67)?3:5);
        for(int i=0;i<SCOPE_COUNT;i++)
            place(&row,scopeChoices[i],begin+col*i,third,col-space,height);
        if(stamp) place(&row,hSnapshot,p.end-px(159),third,px(145),height);
        applyPlacements(&row);
    }
    showControl(hScopeLabel,open);
    showControl(hSnapshot,stamp);
    for(size_t i=0;i<ARRAYSIZE(scopeChoices);i++) showControl(scopeChoices[i],open);
    showControl(hTierLabel,open);
    for(size_t i=0;i<ARRAYSIZE(tierChoices);i++) showControl(tierChoices[i],open);
    showControl(hOwnershipLabel,ownership);
    for(size_t i=0;i<ARRAYSIZE(ownershipChoices);i++) showControl(ownershipChoices[i],ownership);
    showControl(hFilterHelp,help);
    showControl(hSortLabel,sorting);
    showControl(hCollectionSort,sorting);
    showControl(hResetFilters,open);
    if(open){
        RECT area={p.left,p.searchTop+px(56),p.end,p.accountTop};
        RedrawWindow(GetParent(hList),&area,NULL,RDW_INVALIDATE|RDW_ALLCHILDREN);
    }
}

/* Expose counts to assistive technology even at widths where only the name
   fits. Avoid repainting the entire bar when just one group changed. */
static void updateChoiceCount(HWND h,const wchar_t *name,int count) {
    wchar_t previous[48],caption[48];
    swprintf(caption,ARRAYSIZE(caption),L"%ls，%d 款",name,count);
    GetWindowTextW(h,previous,ARRAYSIZE(previous));
    if(wcscmp(caption,previous)){
        SetWindowTextW(h,caption);
        InvalidateRect(h,NULL,FALSE);
    }
}

static void syncFilterControls(void) {
    int tier=tierFilters[personalPage],ownership=appliedOwnershipFilter();
    if(SendMessageW(tierChoices[tier],BM_GETCHECK,0,0)!=BST_CHECKED)
        CheckRadioButton(GetParent(hList),ID_TIER_FIRST,ID_TIER_FIRST+6,ID_TIER_FIRST+tier);
    if(SendMessageW(ownershipChoices[ownership],BM_GETCHECK,0,0)!=BST_CHECKED)
        CheckRadioButton(GetParent(hList),ID_OWN_FIRST,ID_OWN_FIRST+2,ID_OWN_FIRST+ownership);
    for(size_t i=0;i<ARRAYSIZE(tierChoices);i++)
        updateChoiceCount(tierChoices[i],tierNames[i],searchCounts.tiers[i]);
    for(size_t i=0;i<ARRAYSIZE(ownershipChoices);i++)
        updateChoiceCount(ownershipChoices[i],ownershipNames[i],searchCounts.ownership[i]);
    int scope=scopeFilters[personalPage];
    if(SendMessageW(scopeChoices[scope],BM_GETCHECK,0,0)!=BST_CHECKED)
        CheckRadioButton(GetParent(hList),ID_SCOPE_FIRST,ID_SCOPE_FIRST+SCOPE_COUNT-1,ID_SCOPE_FIRST+scope);
    for(size_t i=0;i<ARRAYSIZE(scopeChoices);i++)
        updateChoiceCount(scopeChoices[i],scopeNames[i],searchCounts.scopes[i]);
    EnableWindow(hResetFilters,tier||ownership!=OWNERSHIP_ANY||scope);
    BOOL showOwnership=filtersOpen&&!compactDetail()&&!personalPage&&activeCollection.account.key[0];
    if(filtersOpen&&showOwnership!=((GetWindowLongPtrW(hOwnershipLabel,GWL_STYLE)&WS_VISIBLE)!=0)){
        RECT rc;GetClientRect(GetParent(hList),&rc);
        layoutFilters(pageLayout(rc));
    }
}

static void resetFilters(void) {
    tierFilters[personalPage]=0;
    scopeFilters[personalPage]=SCOPE_ALL;
    if(!personalPage) ownershipFilter=OWNERSHIP_ANY;
}

static void applyFilterChoice(HWND window,UINT id) {
    if(id==ID_RESET_FILTERS){
        if(GetFocus()==hResetFilters) SetFocus(hFilter);
        resetFilters();
    }
    else if(id>=ID_SCOPE_FIRST&&id<ID_SCOPE_FIRST+SCOPE_COUNT){
        scopeFilters[personalPage]=(int)(id-ID_SCOPE_FIRST);
    }
    else if(id>=ID_OWN_FIRST){
        if(personalPage||!activeCollection.account.key[0]) return;
        ownershipFilter=(int)(id-ID_OWN_FIRST);
    } else tierFilters[personalPage]=(int)(id-ID_TIER_FIRST);
    KillTimer(window,1);
    renderCatalog(TRUE,INT_MIN);
}

#endif
