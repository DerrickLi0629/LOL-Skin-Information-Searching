#ifndef LOL_OVERVIEW_LINK_H
#define LOL_OVERVIEW_LINK_H

/* The two tabs keep independent return locations for cards opened on a
   later page or below the fold. A normal search never acquires a bookmark. */
enum OverviewTarget { TO_CATALOG, TO_COLLECTION, TO_RESULTS, TO_HERO, TO_PATCH };

static BOOL hasOverviewLink(void) {
    return !compactWindow&&emptyState==RESULTS_AVAILABLE&&
           (selected>=0||overviewName||detailMessage==unknownMessage);
}

static enum OverviewTarget overviewTarget(void) {
    OverviewOrigin origin=overviewOrigin[personalPage];
    BOOL fromCard=selected>=0&&origin.skinKey==selected+1;
    if(fromCard&&origin.patch&&!personalPage&&!filtersActive&&!wcscmp(appliedQuery,PATCH_LABEL))
        return TO_PATCH;
    BOOL narrowed=filtersActive||*displayedQuery.words;
    if(selected>=0&&(!narrowed||(fromCard&&origin.hero))) return TO_HERO;
    if(narrowed) return TO_RESULTS;
    return personalPage?TO_COLLECTION:TO_CATALOG;
}

static const wchar_t *overviewReturnLabel(void) {
    static const wchar_t *const labels[]={
        L"返回图鉴概览",L"返回收藏概览",L"返回结果概览",L"返回英雄概览",L"返回图鉴概览"
    };
    return labels[overviewTarget()];
}

static void syncOverviewLink(void) {
    syncBackButton();
    if(!hOverviewLink||!hasOverviewLink()) return;
    wchar_t previous[32]={0};
    GetWindowTextW(hOverviewLink,previous,ARRAYSIZE(previous));
    const wchar_t *label=overviewReturnLabel();
    if(wcscmp(previous,label)) SetWindowTextW(hOverviewLink,label);
}

static void drawOverviewLink(const DRAWITEMSTRUCT *item) {
    HDC dc=item->hDC;
    RECT box=item->rcItem;
    ButtonState state=buttonState(item->hwndItem,(item->itemState&ODS_SELECTED)!=0,FALSE);
    fillColor(dc,box,C_PAGE);
    BOOL full=box.right-box.left>=px(90);
    COLORREF ink=blendColor(C_MUTED,focusInk(),state.hover);
    COLORREF bg=blendColor(C_SURFACE,focusInk(),state.hover/11+state.press/13);
    if(animateControls&&state.press>44) InflateRect(&box,-1,-1);
    rounded(dc,box,bg,blendColor(C_LINE,focusInk(),state.hover/2),12);
    int x=full?box.left+px(15):(box.left+box.right)/2;
    if(animateControls) x-=MulDiv(px(2),(int)state.hover,100);
    int y=(box.top+box.bottom)/2;
    POINT arrow[]={{x+px(3),y-px(5)},{x-px(2),y},{x+px(3),y+px(5)}};
    HPEN line=CreatePen(PS_SOLID,max(1,px(1)),ink);
    HGDIOBJ old=SelectObject(dc,line);
    Polyline(dc,arrow,ARRAYSIZE(arrow));
    SelectObject(dc,old);DeleteObject(line);
    if(full){
        wchar_t text[32]={0};
        GetWindowTextW(item->hwndItem,text,ARRAYSIZE(text));
        RECT title=box;
        title.left+=px(18);
        labelLine(dc,title,smallFont,ink,text+2,DT_CENTER);
    }
    if((item->itemState&ODS_FOCUS)&&!(item->itemState&ODS_NOFOCUSRECT))
        focusOutline(dc,box,focusInk(),3);
}

static void navigateOverview(HWND window) {
    if(!hasOverviewLink()||queryComposing||applyPendingSearch(window)) return;
    enum OverviewTarget target=overviewTarget();
    OverviewOrigin origin=overviewOrigin[personalPage];
    int skin=selected;
    completeGroupMotion();
    SetFocus(hDetail);
    if(target==TO_PATCH){
        SetWindowTextW(hQuery,L"");
        KillTimer(window,1);
        renderCatalog(TRUE,INT_MIN);
    } else if(target==TO_HERO){
        LVFINDINFOW find={.flags=LVFI_PARAM,.lParam=-skinGroup[skin]-1};
        int row=ListView_FindItem(hList,-1,&find);
        if(row>=0) moveCatalogSelection(row);
        else returnToOverview();
    } else returnToOverview();

    /* Recompute the page from the skin instead of assuming the previous
       sort order, preview width or number of matching cards is unchanged. */
    if(skin<0||!featureTotal) return;
    int index=0;
    while(index<featureTotal&&featureRows[index]!=skin) index++;
    if(index>=featureTotal) return;
    int page=index/(int)ARRAYSIZE(hPatch);
    if(featurePage!=page){
        stopFeatureMotion(hDetail);
        featurePage=page;
        updateFeatureTitles();
        measureDetail(hDetail);
        beginFeatureMotion(hDetail);
        RedrawWindow(hDetail,NULL,NULL,RDW_INVALIDATE|RDW_ALLCHILDREN);
    }
    if(origin.skinKey==skin+1&&origin.scale>0&&origin.scroll)
        positionDetail(hDetail,MulDiv(origin.scroll,scale,origin.scale));
}

#endif
