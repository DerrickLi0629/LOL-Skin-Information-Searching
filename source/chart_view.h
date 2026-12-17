#ifndef LOL_CHART_VIEW_H
#define LOL_CHART_VIEW_H

/* Keep the chart keyboard-accessible. The last, unclassified row is
   informational and has no corresponding quality filter. */
static BOOL isChartAction(UINT id) {
    return id>=ID_CHART_FIRST&&id<ID_CHART_FIRST+ARRAYSIZE(hChart);
}

static void createChartActions(void) {
    for(unsigned i=0;i<ARRAYSIZE(hChart);i++){
        hChart[i]=control(hDetail,L"BUTTON",L"",WS_TABSTOP|BS_NOTIFY,ID_CHART_FIRST+(int)i,0);
        showControl(hChart[i],FALSE);
    }
}

static BOOL chartVisible(unsigned i) {
    return overviewTotal>0&&overviewCounts[i]>0;
}

static void updateChartTitles(void) {
    for(unsigned i=0;i<ARRAYSIZE(hChart);i++){
        if(!chartVisible(i)) continue;
        int ratio=MulDiv(overviewCounts[i],1000,overviewTotal);
        wchar_t title[80];
        swprintf(title,ARRAYSIZE(title),L"%ls T%u  ·  %d 款  ·  %d.%d%%",
                 chartTierChosen(i)?L"取消筛选":L"筛选",i,overviewCounts[i],ratio/10,ratio%10);
        SetWindowTextW(hChart[i],title);
    }
}

static void placeChartActions(OverviewLayout p,Placements *moves) {
    for(unsigned i=0;i<ARRAYSIZE(hChart);i++){
        if(!chartVisible(i)) continue;
        RECT r=chartRow(p,i);
        place(moves,hChart[i],r.left,r.top-detailScroll,r.right-r.left,r.bottom-r.top);
    }
}

static void refreshChart(void) {
    for(unsigned i=0;i<ARRAYSIZE(hChart);i++)
        if(hChart[i]&&chartVisible(i)) InvalidateRect(hChart[i],NULL,FALSE);
}

static void drawChartAction(const DRAWITEMSTRUCT *item) {
    unsigned index=item->CtlID-ID_CHART_FIRST;
    RECT cell=item->rcItem;
    HDC target=item->hDC;
    ButtonState state=buttonState(item->hwndItem,(item->itemState&ODS_SELECTED)!=0,FALSE);
    BOOL focused=(item->itemState&ODS_FOCUS)&&!(item->itemState&ODS_NOFOCUSRECT);
    fillColor(target,cell,C_SURFACE);
    drawTierRow(target,cell,index,state.hover,state.press,focused);
}
#endif
