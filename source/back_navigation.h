#ifndef LOL_BACK_NAVIGATION_H
#define LOL_BACK_NAVIGATION_H

/* Page transitions only. Typing, scrolling, hover, thumbnail updates and
   individual wheel ticks must not fill history. Never persist it to disk. */
typedef struct {
    BrowsePage catalog;
    OverviewOrigin overview;
    LineBookmark line;
    HWND focus;
    int tier,scope,ownership,seriesStart,dpi,arrival;
    BOOL personal,filters,inspecting,viaLine,mine;
} BrowseLocation;
static BrowseLocation locations[24];
static unsigned locationCount;

/* A card opened from an overview goes back to that overview first. A
   result auto-selected by a series search goes straight back to the shelf. */
static BOOL previousIsOverview(void) {
    if(!hasOverviewLink()) return FALSE;
    if(!locationCount) return TRUE;
    if(!overviewName&&(selected<0||overviewOrigin[personalPage].skinKey!=selected+1)) return FALSE;
    /* A hero or card restored by a tab switch predates that switch. */
    int arrival=locations[locationCount-1].arrival;
    return arrival==INT_MIN||arrival!=rowValue(ListView_GetNextItem(hList,-1,LVNI_SELECTED));
}

static void syncBackButton(void) {
    if(!hGoBack) return;
    BOOL enabled=locationCount||hasOverviewLink();
    if(!enabled&&GetFocus()==hGoBack) SetFocus(hQuery);
    if(!!IsWindowEnabled(hGoBack)!=enabled) EnableWindow(hGoBack,enabled);
    const wchar_t *text=L"返回上一页";
    if(previousIsOverview()) text=overviewReturnLabel();
    else if(locationCount){
        const BrowseLocation *last=locations+locationCount-1;
        text=last->viaLine?L"返回系列图鉴":last->personal?L"返回我的皮肤":L"返回皮肤图鉴";
    }
    wchar_t old[32]={0};
    GetWindowTextW(hGoBack,old,ARRAYSIZE(old));
    if(wcscmp(old,text)) stageCaption(hGoBack,text);
}

static void clearLocations(void) {
    locationCount=0;
    memset(locations,0,sizeof(locations));
    syncBackButton();
}

static void rememberLocation(BOOL series) {
    if(locationCount==ARRAYSIZE(locations)){
        locationCount--;
        memmove(locations,locations+1,locationCount*sizeof(*locations));
    }
    BrowseLocation *p=locations+locationCount;
    *p=(BrowseLocation){.focus=series?workspaceOrigin:GetFocus(),.personal=personalPage,
        .tier=tierFilters[personalPage],.scope=scopeFilters[personalPage],.ownership=ownershipFilter,
        .filters=filtersOpen,.inspecting=compactDetail(),.overview=overviewOrigin[personalPage],
        .seriesStart=seriesStart[personalPage],.dpi=scale,.viaLine=series,.arrival=INT_MIN};
    if(series){
        p->mine=shelf.index.mine;
        p->line=linePages[p->mine];
    }
    rememberBrowsePage(&p->catalog);
    locationCount++;
    syncBackButton();
}

static void switchCatalogTab(HWND window,BOOL personal) {
    if(personal==personalPage) return;
    rememberLocation(FALSE);
    const BrowsePage *target=browsePages+personal;
    if(target->visited&&(!personal||target->accountGeneration==collectionGeneration))
        locations[locationCount-1].arrival=target->selection;
    navigate(window,personal);
}

/* Restore the catalog underneath the series browser first. A second Back
   then reaches the original search, not the series result we just left. */
static void restoreLocation(HWND window) {
    BrowseLocation place=locations[--locationCount];
    BOOL personal=place.personal;
    beginPageChange();
    if(personal!=personalPage) navigate(window,personal);
    if(filtersOpen!=place.filters){
        filtersOpen=place.filters;
        animateToggle(window,FILTER_TIMER,filtersOpen);
    }
    tierFilters[personal]=place.tier;
    scopeFilters[personal]=place.scope;
    if(!personal) ownershipFilter=place.ownership;
    seriesStart[personal]=place.seriesStart;
    SetWindowTextW(hQuery,place.catalog.query);
    KillTimer(window,1);
    inspecting=compactWindow&&place.inspecting;
    layout(window);
    place.catalog.detailTop=MulDiv(place.catalog.detailTop,scale,place.dpi);
    restoreBrowsePage(&place.catalog);
    overviewOrigin[personal]=place.overview;
    syncOverviewLink();
    HWND focus=place.focus;
    if(!focus||!IsChild(window,focus)||!IsWindowVisible(focus)||!IsWindowEnabled(focus))
        focus=compactDetail()?hDetail:showImportWelcome()?hImport:IsWindowVisible(resultControl())?resultControl():hQuery;
    SetFocus(focus);
    if(place.viaLine){
        linePages[place.mine]=place.line;
        resumeShelf=place.mine;
        openWorkspace(window,PAGE_LINES);
        resumeShelf=-1;
    }
    finishPageChange(window);
}

static void goBack(HWND window) {
    if(queryComposing||shelf.composing) return;
    if(hWorkspace){closeWorkspace();return;}
    if(GetCapture()==hDivider){SendMessageW(hDivider,WM_CANCELMODE,0,0);return;}
    if(selectionEdit&&GetFocus()==selectionEdit){closeDetailSelection(hDetail);return;}
    HWND combo[]={hProfiles,hCollectionSort};
    for(unsigned i=0;i<ARRAYSIZE(combo);i++){
        if(SendMessageW(combo[i],CB_GETDROPPEDSTATE,0,0)){
            SendMessageW(combo[i],CB_SHOWDROPDOWN,FALSE,0);return;
        }
    }
    if(compactDetail()){inspectCompact(FALSE);return;}
    if(previousIsOverview()) navigateOverview(window);
    else if(locationCount) restoreLocation(window);
}

static BOOL backMessage(HWND window,const MSG *message) {
    UINT msg=message->message;
    WPARAM key=message->wParam;
    BOOL mouse=(msg==WM_XBUTTONDOWN||msg==WM_XBUTTONUP||msg==WM_XBUTTONDBLCLK)&&
               GET_XBUTTON_WPARAM(key)==XBUTTON1;
    if(mouse){
        if(msg==WM_XBUTTONUP) goBack(window);
        return TRUE;
    }
    BOOL alt=msg==WM_SYSKEYDOWN&&key==VK_LEFT&&(message->lParam&(1L<<29));
    BOOL back=msg==WM_KEYDOWN&&key==VK_BROWSER_BACK;
    if(msg==WM_KEYDOWN&&key==VK_BACK){
        HWND focus=GetFocus();
        wchar_t cls[32]={0};
        GetClassNameW(focus,cls,ARRAYSIZE(cls));
        if(!lstrcmpiW(cls,L"Edit")||!lstrcmpiW(cls,L"ComboBox")||
           ((GetKeyState(VK_CONTROL)|GetKeyState(VK_SHIFT)|GetKeyState(VK_MENU))&0x8000)) return FALSE;
        back=TRUE;
    }
    if(!alt&&!back) return FALSE;
    if(!(message->lParam&(1L<<30))) goBack(window);
    return TRUE;
}

/* A round-ended chevron with a 2.3 DIP stroke. Sample the two arms as
   one shape so the centre stays smooth at fractional Windows scales. */
static void backChevron(HDC dc,RECT box,COLORREF paper,COLORREF ink,int shift) {
    DWORD pixels[96*96];
    int side=min(96,px(22));
    int x=(box.left+box.right-side)/2-shift;
    int y=(box.top+box.bottom-side)/2;
    double unit=22.0/side;
    for(int row=0;row<side;row++) for(int col=0;col<side;col++){
        int covered=0;
        for(int sy=0;sy<4;sy++) for(int sx=0;sx<4;sx++){
            double dx=(col+sx*.25+.125)*unit-6.4;
            double dy=(row+sy*.25+.125)*unit-11;
            if(dy<0) dy=-dy;
            double along=(dx+dy)*.5;
            along=max(0.0,min(8.0,along));
            dx-=along;dy-=along;
            covered+=(dx*dx+dy*dy<=1.15*1.15);
        }
        COLORREF color=blendColor(paper,ink,(covered*100+8)/16);
        pixels[row*side+col]=RGB(GetBValue(color),GetGValue(color),GetRValue(color));
    }
    if(!copyArtPixels(dc,boxAt(x,y,side,side),pixels)) symbol(dc,box,0xE76B,ink);
}

static void drawBackButton(const DRAWITEMSTRUCT *item) {
    HDC dc=item->hDC;
    RECT r=item->rcItem;
    BOOL rail=item->CtlID==ID_GO_BACK||item->CtlID==ID_BACK;
    BOOL owned=workspaceKind==PAGE_LINES&&!rail?shelf.index.mine:personalPage;
    BOOL enabled=!(item->itemState&ODS_DISABLED);
    ButtonState state=buttonState(item->hwndItem,(item->itemState&ODS_SELECTED)!=0,FALSE);
    COLORREF base=rail?C_NAVY:C_SURFACE;
    COLORREF accent=(rail||darkMode)?(owned?RGB(151,235,210):RGB(249,216,157)):
                                    (owned?RGB(15,101,82):RGB(117,76,15));
    COLORREF faint=rail?RGB(133,160,186):C_MUTED;
    fillColor(dc,r,base);
    int press=animateControls?MulDiv(px(2),state.press,100):0;
    int pad=px(2)+press;
    InflateRect(&r,-pad,-pad);
    COLORREF face=blendColor(base,enabled?accent:faint,enabled?10+state.hover/9+state.press/10:4);
    COLORREF edge=blendColor(base,enabled?accent:faint,enabled?34+state.hover/3:22);
    rounded(dc,r,face,edge,21);
    int shift=animateControls?MulDiv(px(2),state.hover,100):0;
    backChevron(dc,r,face,enabled?accent:blendColor(base,faint,64),shift);
    if((item->itemState&ODS_FOCUS)&&!(item->itemState&ODS_NOFOCUSRECT))
        focusOutline(dc,r,accent,3);
}
#endif
