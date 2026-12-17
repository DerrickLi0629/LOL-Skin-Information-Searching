#ifndef LOL_OVERVIEW_KEYS_H
#define LOL_OVERVIEW_KEYS_H

/* Owner-drawn buttons have no concept of the layout of their neighbours.
   Use the actual rectangles, including offscreen rows. Their creation order
   differs from the visual order when a banner or a side column appears. */
static BOOL overviewAction(HWND h) {
    if(!h||GetParent(h)!=hDetail||!IsWindowVisible(h)||!IsWindowEnabled(h)) return FALSE;
    unsigned id=(unsigned)GetDlgCtrlID(h);
    return (id>=ID_PATCH_SKIN&&id<=ID_FEATURE_NEXT)||isSeriesAction(id)||isChartAction(id)||
           (id>=ID_HERO_SHORTCUT&&id<ID_HERO_SHORTCUT+ARRAYSIZE(hLeader));
}

static void revealOverviewAction(HWND button) {
    if(!overviewAction(button)) return;
    RECT client,r;
    if(!GetClientRect(hDetail,&client)||!GetWindowRect(button,&r)||IsRectEmpty(&client)) return;
    MapWindowPoints(NULL,hDetail,(POINT*)&r,2);
    int y=0;
    if(r.top<0||r.bottom-r.top>client.bottom) y=r.top;
    else if(r.bottom>client.bottom) y=r.bottom-client.bottom;
    if(y) scrollDetail(hDetail,detailScroll+y);
}

/* While the shortcut or artwork page is open the focus belongs to that
   page, but the saved return target still has to survive a resize. */
static void resizeOverviewFocus(HWND previous) {
    if(!previous||GetParent(previous)!=hDetail) return;
    unsigned id=(unsigned)GetDlgCtrlID(previous);
    if(isSeriesAction(id)&&!IsWindowVisible(previous)){
        int slot=id==ID_SERIES_NEXT?0:min((int)id-ID_SERIES_FIRST,seriesSlots-1);
        HWND next=seriesSlots?hSeries[slot]:hDetail;
        if(hWorkspace) workspaceOrigin=next;
        else if(GetFocus()==hDetail||GetFocus()==previous) SetFocus(next);
        previous=next;
    }
    revealOverviewAction(previous);
}

static void focusAction(HWND button) {
    if(!overviewAction(button)) return;
    if(GetFocus()!=button) SetFocus(button);
    else revealOverviewAction(button);
}

static int directionCost(RECT from,RECT to,WPARAM key) {
    BOOL horizontal=key==VK_LEFT||key==VK_RIGHT;
    int advance=key==VK_LEFT?from.left-to.right:key==VK_RIGHT?to.left-from.right:
                key==VK_UP?from.top-to.bottom:to.top-from.bottom;
    if(advance<0) return INT_MAX;
    int a=horizontal?from.top:from.left,b=horizontal?from.bottom:from.right;
    int c=horizontal?to.top:to.left,d=horizontal?to.bottom:to.right;
    int missed=max(0,max(a,c)-min(b,d));
    if(horizontal&&missed>0) return INT_MAX;
    int midpoint=abs((a+b)-(c+d))/2;
    return 8*advance+midpoint+6*missed;
}

static HWND neighbourAction(HWND h,WPARAM key) {
    RECT from;
    if(!GetWindowRect(h,&from)) return NULL;
    HWND best=NULL;
    int cost=INT_MAX;
    for(HWND item=GetWindow(hDetail,GW_CHILD);item;item=GetWindow(item,GW_HWNDNEXT)){
        if(item==h||!overviewAction(item)) continue;
        RECT to;
        if(!GetWindowRect(item,&to)) continue;
        int distance=directionCost(from,to,key);
        if(distance<cost){best=item;cost=distance;}
    }
    return best;
}

static void focusFeaturedSkin(int index) {
    if(!featureTotal) return;
    index=clamp(index,0,featureTotal-1);
    int size=(int)ARRAYSIZE(hPatch);
    int page=index/size;
    if(page!=featurePage) stepFeature(page-featurePage);
    focusAction(hPatch[index%size]);
}

static void actionEndpoint(const HWND *buttons,int n,BOOL last) {
    for(int i=0;i<n;i++){
        HWND h=buttons[last?n-1-i:i];
        if(overviewAction(h)){focusAction(h);return;}
    }
}

static BOOL overviewNavigation(WPARAM key) {
    BOOL arrow=key>=VK_LEFT&&key<=VK_DOWN;
    BOOL page=key==VK_NEXT||key==VK_PRIOR;
    BOOL endpoint=key==VK_HOME||key==VK_END;
    if((!arrow&&!page&&!endpoint)||selected>=0||!overviewTotal||queryComposing||
       GetKeyState(VK_CONTROL)<0||GetKeyState(VK_SHIFT)<0) return FALSE;
    HWND h=GetFocus();
    if(!overviewAction(h)) return FALSE;
    if(applyPendingSearch(GetParent(hDetail))) return TRUE;
    SendMessageW(hDetail,WM_CHANGEUISTATE,MAKEWPARAM(UIS_CLEAR,UISF_HIDEFOCUS),0);
    int id=GetDlgCtrlID(h);
    BOOL last=key==VK_END,across=key==VK_LEFT||key==VK_RIGHT;
    int direction=key==VK_PRIOR||key==VK_LEFT?-1:1;
    if(id>=ID_PATCH_SKIN&&id<ID_FEATURE_PREV&&(page||endpoint||across)){
        int size=(int)ARRAYSIZE(hPatch);
        int index=featurePage*size+id-ID_PATCH_SKIN;
        if(endpoint) index=last?featureTotal-1:0;
        else index+=direction*(page?size:1);
        focusFeaturedSkin(index);
    } else if(page&&isSeriesAction(id)){
        stepSeriesGroup(direction);
    } else if(page&&(h==hFeatureStep[0]||h==hFeatureStep[1])){
        stepFeature(direction);
    } else if(endpoint&&isSeriesAction(id)){
        actionEndpoint(hSeries,seriesSlots,last);
    } else if(endpoint&&isChartAction(id)){
        actionEndpoint(hChart,ARRAYSIZE(hChart),last);
    } else if(endpoint&&id>=ID_HERO_SHORTCUT&&id<ID_HERO_SHORTCUT+(int)ARRAYSIZE(hLeader)){
        actionEndpoint(hLeader,(int)leaderCount,last);
    } else if(across&&isSeriesAction(id)&&id!=ID_SERIES_NEXT&&seriesSlots>0){
        int index=clamp(id-ID_SERIES_FIRST+direction,0,seriesSlots-1);
        focusAction(hSeries[index]);
    } else if(arrow) focusAction(neighbourAction(h,key));
    else return FALSE;
    /* At an edge leave focus alone. Falling back to IsDialogMessage here
       would let a held arrow move the divider or activate another group. */
    return TRUE;
}
#endif
