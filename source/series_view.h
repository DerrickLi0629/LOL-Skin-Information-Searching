#ifndef LOL_SERIES_VIEW_H
#define LOL_SERIES_VIEW_H

/* These are ordinary search terms, not a second definition of skin families.
   An illustration is a preference only. Each action uses a matching local
   skin, and the collection page only shows art that belongs to the profile. */
static const struct { const wchar_t *name; unsigned cover; } seriesKeys[]={
    {L"灵魂莲华",103027},{L"源计划",202004},{L"星之守护者",145040},{L"西部魔影",236008},
    {L"神龙尊者",64031},{L"K/DA",84032},{L"暗星",202005},{L"小蜜蜂",17018},
    {L"玉剑传说",238049},{L"战斗学院",51022},{L"黑夜使者",157009},{L"永恒之森",103017}
};
typedef struct {
    const wchar_t *name;
    int total,owned,art[2];
} SeriesInfo;
static SeriesInfo seriesData[ARRAYSIZE(seriesKeys)];
static unsigned seriesOrder[2][ARRAYSIZE(seriesKeys)];
static int seriesStart[2],seriesSlots;
static uint64_t seriesStarted;
enum { SERIES_TIMER=22,SERIES_MS=235 };
_Static_assert(ID_SERIES_NEXT-ID_SERIES_FIRST==ARRAYSIZE(hSeries),"Series button IDs");

static void indexSeries(void) {
    seriesAvailable[0]=seriesAvailable[1]=0;
    seriesStart[1]=0;
    for(unsigned i=0;i<ARRAYSIZE(seriesKeys);i++){
        SeriesInfo s={.name=seriesKeys[i].name,.art={-1,-1}};
        SkinQuery q=prepareSkinQuery(s.name);
        for(int j=0;j<SKIN_COUNT;j++){
            if(!matchesPreparedQuery(skins+j,&q)) continue;
            BOOL preferred=wcstoul(skins[j].id,NULL,10)==seriesKeys[i].cover;
            s.total++;
            if(s.art[0]<0||preferred) s.art[0]=j;
            if(skinIsOwned(j)){
                s.owned++;
                if(s.art[1]<0||preferred) s.art[1]=j;
            }
        }
        seriesData[i]=s;
        if(s.total) seriesOrder[0][seriesAvailable[0]++]=i;
        if(s.owned){
            int pos=seriesAvailable[1]++;
            while(pos>0&&seriesData[seriesOrder[1][pos-1]].owned<s.owned){
                seriesOrder[1][pos]=seriesOrder[1][pos-1];
                pos--;
            }
            seriesOrder[1][pos]=i;
        }
    }
}

static const SeriesInfo *seriesEntry(unsigned slot) {
    int n=seriesAvailable[personalPage];
    if(slot>=(unsigned)seriesSlots||slot>=ARRAYSIZE(hSeries)||!n) return NULL;
    int index=(seriesStart[personalPage]+(int)slot)%n;
    return &seriesData[seriesOrder[personalPage][index]];
}

static BOOL isSeriesAction(UINT id) {
    return id>=ID_SERIES_FIRST&&id<=ID_SERIES_NEXT;
}

static void createSeriesActions(void) {
    hSeriesNext=control(hDetail,L"BUTTON",L"换一组系列关键词",WS_TABSTOP|BS_NOTIFY,ID_SERIES_NEXT,0);
    showControl(hSeriesNext,FALSE);
    for(unsigned i=0;i<ARRAYSIZE(hSeries);i++){
        hSeries[i]=control(hDetail,L"BUTTON",L"",WS_TABSTOP|BS_NOTIFY,ID_SERIES_FIRST+(int)i,0);
        showControl(hSeries[i],FALSE);
    }
}

static void refreshSeriesImage(int skin) {
    for(int i=0;i<seriesSlots;i++){
        const SeriesInfo *entry=seriesEntry(i);
        if(entry&&entry->art[personalPage]==skin&&hSeries[i])
            InvalidateRect(hSeries[i],NULL,FALSE);
    }
}

static void updateSeriesLabels(void) {
    for(int i=0;i<seriesSlots;i++){
        const SeriesInfo *entry=seriesEntry(i);
        if(!entry||!hSeries[i]) continue;
        wchar_t label[80],current[80]={0};
        if(personalPage)
            swprintf(label,ARRAYSIZE(label),L"在收藏中搜索「%ls」，已拥有 %d / %d 款",
                     entry->name,entry->owned,entry->total);
        else swprintf(label,ARRAYSIZE(label),L"搜索「%ls」，%d 款",entry->name,entry->total);
        GetWindowTextW(hSeries[i],current,ARRAYSIZE(current));
        if(wcscmp(current,label)) SetWindowTextW(hSeries[i],label);
    }
}

static void placeSeriesActions(OverviewLayout p,Placements *moves) {
    seriesSlots=p.seriesRows*p.seriesColumns;
    if(!seriesSlots) return;
    if(seriesSlots<seriesAvailable[personalPage])
        place(moves,hSeriesNext,p.right-px(81),p.seriesTop+px(6)-detailScroll,px(81),px(30));
    for(int i=0;i<seriesSlots;i++){
        RECT r=seriesBounds(p,i);
        place(moves,hSeries[i],r.left,r.top-detailScroll,r.right-r.left,r.bottom-r.top);
    }
    updateSeriesLabels();
}

static void showSeriesActions(void) {
    BOOL more=seriesSlots&&seriesSlots<seriesAvailable[personalPage];
    HWND focus=GetFocus();
    if(focus&&!more&&focus==hSeriesNext) SetFocus(hDetail);
    showControl(hSeriesNext,more);
    for(int i=0;i<(int)ARRAYSIZE(hSeries);i++){
        if(!hSeries[i]) continue;
        if(i>=seriesSlots&&focus==hSeries[i]) SetFocus(hDetail);
        showControl(hSeries[i],i<seriesSlots);
        if(i<seriesSlots) InvalidateRect(hSeries[i],NULL,FALSE);
    }
}

static void redrawSeries(void) {
    for(int i=0;i<seriesSlots;i++) if(hSeries[i]) InvalidateRect(hSeries[i],NULL,FALSE);
}

static PageTurn seriesTurn;

static void stopSeriesMotion(HWND h) {
    endPageTurn(&seriesTurn);
    if(!seriesStarted) return;
    KillTimer(h,SERIES_TIMER);
    seriesStarted=0;
    redrawSeries();
}

static void beginSeriesMotion(HWND h) {
    if(!seriesSlots||!animateControls||!IsWindowVisible(h)||GetCapture()==hDivider) return;
    seriesStarted=motionNow();
    if(!SetTimer(h,SERIES_TIMER,MOTION_FRAME,NULL)) seriesStarted=0;
}

static void tickSeries(HWND h) {
    if(!seriesStarted) return;
    if(!seriesSlots||!animateControls||!IsWindowVisible(h)||motionNow()-seriesStarted>=SERIES_MS)
        stopSeriesMotion(h);
    else redrawSeries();
}

static void drawSeriesAction(const DRAWITEMSTRUCT *item);

static void stepSeriesGroup(int direction) {
    if(!seriesSlots||seriesAvailable[personalPage]<=seriesSlots) return;
    PageTurn page=currentPage(hDetail,hSeries,seriesSlots,direction,drawSeriesAction);
    stopSeriesMotion(hDetail);
    int count=seriesAvailable[personalPage];
    seriesStart[personalPage]=(seriesStart[personalPage]+count+direction*seriesSlots)%count;
    updateSeriesLabels();
    beginSeriesMotion(hDetail);
    if(seriesStarted) seriesTurn=page;
    else endPageTurn(&page);
    redrawSeries();
}

static void paintSeriesAction(const DRAWITEMSTRUCT *item,BOOL still) {
    HDC dc=item->hDC;
    RECT r=item->rcItem;
    ButtonState state=buttonState(item->hwndItem,(item->itemState&ODS_SELECTED)!=0,FALSE);
    BOOL focus=(item->itemState&ODS_FOCUS)&&!(item->itemState&ODS_NOFOCUSRECT);
    fillColor(dc,r,C_SURFACE);
    if(item->CtlID==ID_SERIES_NEXT){
        COLORREF ink=blendColor(C_MUTED,focusInk(),state.hover);
        COLORREF bg=blendColor(C_SURFACE,palette->soft,(state.hover+state.press)/3);
        rounded(dc,r,bg,bg,12);
        symbol(dc,boxAt(r.left+px(8),r.top,px(21),r.bottom-r.top),0xE72C,ink);
        RECT label=r;label.left+=px(33);
        labelLine(dc,label,smallFont,ink,L"换一组",DT_LEFT);
        if(focus) focusOutline(dc,r,focusInk(),2);
        return;
    }
    unsigned slot=item->CtlID-ID_SERIES_FIRST;
    const SeriesInfo *s=seriesEntry(slot);
    if(!s) return;
    unsigned phase=!still&&animateControls&&seriesStarted?
                   easeOut(staggeredPhase(motionPhase(motionNow()-seriesStarted,SERIES_MS),slot*45)):MOTION_FULL;
    int inset=MulDiv(px(2),state.press,100);
    InflateRect(&r,-inset,-inset);
    int w=r.right-r.left,h=r.bottom-r.top;
    int margin=px(w>=px(189)?15:11);
    SkinCard tile={.index=s->art[personalPage]};
    COLORREF night=personalPage?RGB(7,35,40):RGB(13,25,46);
    int saved=clipRounded(dc,r,15);
    fillColor(dc,r,night);
    if(loadCardArt(still?NULL:item->hwndItem,&tile)){
        RECT image=r;
        image.left+=w/5;
        int zoom=1000+MulDiv(70,state.hover,100)+mixPosition(40,0,phase);
        SkinFrame frame=skinFrame(tile.width,tile.height,image,tile.index,frameSeries,zoom);
        paintCardArtwork(dc,&tile,frame);
        RECT shade=image;
        shade.right-=w/16;
        shadeOverlay(dc,shade,night,255,0,FALSE);
        shade.right-=w/8;
        shadeOverlay(dc,shade,night,245,0,FALSE);
        if(phase<MOTION_FULL){
            int tint=mixPosition(145,0,phase);
            shadeOverlay(dc,image,night,tint,tint,TRUE);
        }
    }
    if(saved) RestoreDC(dc,saved);
    int x=r.left+margin+mixPosition(px(4),0,phase)+MulDiv(px(2),state.hover,100);
    int cy=(r.top+r.bottom)/2,offset=clamp(h/7,px(10),px(15));
    RECT title={x,cy-offset-px(12),r.right-px(7),cy-offset+px(12)};
    HFONT face=w<px(165)?boldFont:heroFont;
    labelLine(dc,title,face,RGB(255,255,255),s->name,DT_LEFT);
    wchar_t count[48];
    if(personalPage) swprintf(count,ARRAYSIZE(count),L"%d / %d 款",s->owned,s->total);
    else swprintf(count,ARRAYSIZE(count),L"%d 款",s->total);
    RECT amount=title;
    OffsetRect(&amount,0,offset*2);
    COLORREF tint=personalPage?RGB(155,247,216):RGB(210,230,250);
    labelLine(dc,amount,smallFont,tint,count,DT_LEFT);
    outline(dc,r,blendColor(C_LINE,focusInk(),focus?100:state.hover),15,1);
    if(focus){
        InflateRect(&r,-px(2),-px(2));
        outline(dc,r,tint,12,px(2));
    }
}
static void drawSeriesAction(const DRAWITEMSTRUCT *item) {
    if(item->CtlID!=ID_SERIES_NEXT){
        int slot=(int)item->CtlID-ID_SERIES_FIRST;
        const SeriesInfo *s=seriesEntry((unsigned)slot);
        if(s&&slidePageTile(&seriesTurn,slot,s->art[personalPage],item,
                           seriesStarted,SERIES_MS,paintSeriesAction)) return;
    }
    paintSeriesAction(item,FALSE);
}
#endif
