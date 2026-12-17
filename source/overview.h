#ifndef LOL_OVERVIEW_H
#define LOL_OVERVIEW_H

static BOOL patchReady;
static int featureRows[SKIN_COUNT],featureTotal,featurePage;
static uint64_t featureStarted;
enum { FEATURE_TIME=245,FEATURE_TIMER=21,CHART_ROW=33 };

static BOOL showPatchCards(void) {
    return patchReady&&!personalPage&&!overviewName&&overviewTotal==SKIN_COUNT&&
           !filtersActive&&!*displayedQuery.words;
}

static BOOL showLeaders(void) {
    return personalPage&&progressPossible==SKIN_COUNT&&!overviewName&&overviewTotal>0&&leaderCount>0;
}

static int featurePages(void) {
    return (featureTotal+(int)ARRAYSIZE(hPatch)-1)/(int)ARRAYSIZE(hPatch);
}

static int visibleFeatures(void) {
    return clamp(featureTotal-featurePage*(int)ARRAYSIZE(hPatch),0,(int)ARRAYSIZE(hPatch));
}

static int featureAt(int slot) {
    if(slot<0||slot>=visibleFeatures()) return -1;
    return featureRows[(int)ARRAYSIZE(hPatch)*featurePage+slot];
}

typedef struct {
    int left,right,chartRight,chartTop,chartBottom,chartStep,leaderLeft,leaderTop,leaderHeight;
    int metricTop,metricHeight,patchTop,patchColumns,patchHeight,patchBottom,bannerHeight;
    int seriesTop,seriesColumns,seriesRows,seriesHeight;
    BOOL sideBySide,leaderRows;
} OverviewLayout;

/* A full name must fit in each poster even in the pressed state. Measure
   only when the current account or monitor changes, never during a drag. */
static int leaderTileMinimum;
static void measureLeaderCaptions(void) {
    leaderTileMinimum=px(98);
    if(leaderCount!=ARRAYSIZE(leaders)||!miniFont) return;
    HDC dc=GetDC(hDetail);
    if(!dc) return;
    for(unsigned i=0;i<leaderCount;i++){
        if(!leaders[i].name) continue;
        int width=labelWidth(dc,miniFont,leaders[i].name)+2*(px(6)+px(1));
        leaderTileMinimum=max(leaderTileMinimum,width);
    }
    ReleaseDC(hDetail,dc);
}

static OverviewLayout overviewLayout(int width,int height) {
    int margin=px(width<px(320)?13:17);
    OverviewLayout p={.left=margin,.right=max(margin+1,width-margin)};
    int y=px(5);
    if(overviewName) y+=px(62);
    int rows=0;
    for(int i=0;i<7;i++) rows+=overviewCounts[i]!=0;
    p.chartStep=px(CHART_ROW);
    int chartHeight=px(42)+rows*p.chartStep;
    BOOL patch=showPatchCards();
    if(patch&&overviewHasSnapshot) p.metricHeight=width<px(350)?px(90):px(65);
    if(!patch){
        p.metricTop=y+px(9);
        p.metricHeight=progressPossible?px(96):overviewHasSnapshot&&width<px(350)?px(92):px(64);
        y=p.metricTop+p.metricHeight+px(6);
    }
    int tileCount=visibleFeatures();
    if(tileCount){
        p.patchTop=y;
        /* Reserve one full page before laying out the final partial page.
           The chart and scroll position then stay put even in a short pane. */
        int slots=min(featureTotal,(int)ARRAYSIZE(hPatch));
        p.patchColumns=min(slots,width>=px(788)?4:width<px(352)?1:2);
        if(slots==3&&width>=px(545)) p.patchColumns=3;
        /* Allocate space after reserving the summary and chart. A featured
           cover should never push an otherwise visible tier below the fold. */
        int room=height-y-px(46)-px(14)-chartHeight-px(13);
        if(patch&&p.metricHeight) room-=p.metricHeight+px(10);
        int span=p.right-p.left,gap=px(10);
        if(patch&&width>=px(654)&&room<2*px(104)+gap) p.patchColumns=4;
        int minBanner=max(px(158),MulDiv(span,21,100));
        if(patch&&slots==4&&width>=px(516)&&room>=minBanner+gap+px(115)){
            p.patchColumns=3;
            int tile=(span-2*gap)/3;
            int row=clamp(MulDiv(tile,62,100),px(115),px(204));
            int cover=max(minBanner,clamp(MulDiv(span,37,100),px(178),px(367)));
            int available=room-gap;
            p.patchHeight=clamp(MulDiv(available,row,cover+row),px(115),min(row,available-minBanner));
            p.bannerHeight=min(cover,available-p.patchHeight);
            y+=px(46)+p.bannerHeight+gap+p.patchHeight+px(14);
        } else {
            int lines=(slots+p.patchColumns-1)/p.patchColumns;
            int tile=(span-(p.patchColumns-1)*gap)/p.patchColumns;
            int available=(room-(lines-1)*gap)/lines;
            if(p.patchColumns==1&&slots>1) p.patchHeight=px(81);
            else {
                int ideal=slots==1?clamp(MulDiv(tile,49,100),px(138),px(233)):
                                   clamp(MulDiv(tile,63,100),px(120),px(192));
                p.patchHeight=clamp(available,px(patch?104:115),ideal);
            }
            int block=lines*p.patchHeight+(lines-1)*gap;
            if(tileCount<slots){
                p.patchColumns=min(tileCount,p.patchColumns);
                lines=(tileCount+p.patchColumns-1)/p.patchColumns;
                p.patchHeight=(block+gap)/lines-gap;
            }
            p.patchBottom=y+px(46)+block;
            y=p.patchBottom+px(14);
        }
    }
    if(patch&&overviewHasSnapshot){
        p.metricTop=y;
        if(p.metricHeight<=px(65))
            p.metricHeight=clamp(height-y-px(10)-chartHeight-px(13),px(54),p.metricHeight);
        y+=p.metricHeight+px(10);
    }
    p.sideBySide=showLeaders()&&width>=px(560);
    p.chartRight=p.sideBySide?p.right-px(214):p.right;
    if(showLeaders()){
        p.leaderLeft=p.sideBySide?p.chartRight+px(22):p.left;
        p.leaderTop=y+px(4);
        p.leaderRows=p.sideBySide||leaderCount<3||p.right-p.left-2*px(6)<3*leaderTileMinimum;
        p.leaderHeight=p.leaderRows?(int)leaderCount*px(55)-px(7):px(113);
        if(!p.sideBySide) y=p.leaderTop+px(42)+p.leaderHeight+px(15);
    }
    p.chartTop=y;
    if(rows) p.chartStep=clamp((height-y-px(42)-px(13))/rows,px(28),p.chartStep);
    p.chartBottom=p.chartTop+px(42)+rows*p.chartStep;
    /* Optional searches use spare room on the two unfiltered home pages.
       They never add a scrollbar or move a quality action. */
    int available=seriesAvailable[personalPage];
    if((patch||showLeaders())&&available>0){
        int bottom=max(p.chartBottom,p.leaderHeight?p.leaderTop+px(42)+p.leaderHeight:0);
        int room=height-bottom-px(13)-px(8)-px(42);
        if(room>=px(60)){
            p.seriesTop=bottom+px(8);
            int cols=width>=px(656)?4:width>=px(482)?3:width>=px(327)?2:1;
            p.seriesColumns=min(cols,available);
            p.seriesRows=room>=2*px(79)+px(10)&&available>=2*cols?2:1;
            int span=p.right-p.left-(p.seriesColumns-1)*px(10);
            int desired=clamp(MulDiv(span,48,100*p.seriesColumns),px(72),px(141));
            p.seriesHeight=min(desired,(room-(p.seriesRows-1)*px(10))/p.seriesRows);
        }
    }
    return p;
}

static RECT leaderTile(OverviewLayout p,int slot) {
    int top=p.leaderTop+px(42);
    if(p.leaderRows)
        return boxAt(p.leaderLeft,top+slot*px(55),p.right-p.leaderLeft,px(48));
    int gap=px(6),width=max(0,p.right-p.leaderLeft-2*gap);
    int x=p.leaderLeft+slot*gap+MulDiv(width,slot,3);
    int right=p.leaderLeft+slot*gap+MulDiv(width,slot+1,3);
    return boxAt(x,top,right-x,px(113));
}

static RECT featureBounds(OverviewLayout p,int slot) {
    int gap=px(10),top=p.patchTop+px(46);
    if(p.bannerHeight){
        if(slot==0) return boxAt(p.left,top,p.right-p.left,p.bannerHeight);
        top+=p.bannerHeight+gap;
        slot--;
    }
    int col=slot%p.patchColumns;
    int width=p.right-p.left-(p.patchColumns-1)*gap;
    int left=p.left+col*gap+MulDiv(width,col,p.patchColumns);
    int right=p.left+col*gap+MulDiv(width,col+1,p.patchColumns);
    int y=top+(slot/p.patchColumns)*(p.patchHeight+gap);
    int bottom=y+p.patchHeight;
    if(!p.bannerHeight&&slot+1==visibleFeatures()){
        if(col==0&&p.patchColumns==2) right=p.right;
        bottom=p.patchBottom; /* Include any fractional pixel from the split. */
    }
    return boxAt(left,y,right-left,bottom-y);
}

static RECT seriesBounds(OverviewLayout p,int slot) {
    int col=slot%p.seriesColumns,gap=px(10);
    int span=p.right-p.left-(p.seriesColumns-1)*gap;
    int x=p.left+col*gap+MulDiv(span,col,p.seriesColumns);
    int right=p.left+col*gap+MulDiv(span,col+1,p.seriesColumns);
    int y=p.seriesTop+px(42)+(slot/p.seriesColumns)*(p.seriesHeight+gap);
    return boxAt(x,y,right-x,p.seriesHeight);
}

static int minimumOverviewHeight(int width,int height) {
    OverviewLayout p=overviewLayout(width,height);
    int bottom=p.chartBottom;
    if(p.leaderHeight) bottom=max(bottom,p.leaderTop+px(42)+p.leaderHeight);
    if(p.seriesRows) bottom=seriesBounds(p,p.seriesRows*p.seriesColumns-1).bottom;
    return bottom+px(13);
}

static void overviewAmount(HDC dc,OverviewLayout p) {
    int top=p.metricTop,bottom=top+p.metricHeight;
    if(progressPossible){
        drawCollectionProgress(dc,p.left,p.right,top);
        return;
    }
    wchar_t count[84];
    COLORREF tint=blendColor(C_SURFACE,palette->header,76);
    RECT block={p.left,top,p.right,bottom};
    rounded(dc,block,tint,blendColor(C_LINE,C_SURFACE,33),17);
    int start=p.left+px(14),end=p.right-px(14);
    int y=(top+bottom)/2;
    BOOL stacked=overviewHasSnapshot&&p.metricHeight>px(72);
    if(stacked) y=top+px(22);
    swprintf(count,ARRAYSIZE(count),L"%d",overviewTotal);
    int numberWidth=labelWidth(dc,numberFont,count);
    labelLine(dc,boxAt(start,y-px(19),numberWidth+px(2),px(38)),numberFont,C_TEXT,count,DT_LEFT);
    int unitLeft=start+numberWidth+px(6);
    labelLine(dc,boxAt(unitLeft,y-px(10),px(59),px(26)),smallFont,C_MUTED,L"款皮肤",DT_LEFT);
    if(!overviewHasSnapshot) return;
    int barLeft=stacked?start:unitLeft+px(65),cy=stacked?bottom-px(28):y;
    swprintf(count,ARRAYSIZE(count),L"已拥有 %d",overviewOwned);
    RECT meta={barLeft,cy-px(16),end,cy+px(6)};
    labelLine(dc,meta,smallFont,C_MUTED,count,DT_LEFT);
    int perMille=MulDiv(overviewOwned,1000,overviewTotal);
    swprintf(count,ARRAYSIZE(count),L"%d.%d%%",perMille/10,perMille%10);
    labelLine(dc,meta,boldFont,collectionInk(),count,DT_RIGHT);
    RECT track={barLeft,cy+px(10),end,cy+px(15)};
    rounded(dc,track,palette->soft,palette->soft,6);
    if(overviewOwned&&barProgress(0)){
        int w=MulDiv(end-barLeft,overviewOwned,overviewTotal);
        track.right=barLeft+max(1,MulDiv(w,(int)barProgress(0),MOTION_FULL));
        gradientPanel(dc,track,blendColor(collectionInk(),tint,28),collectionInk(),6);
    }
}

/* Chart cells are native buttons. Keep these coordinates common to painting,
   scrolling, keyboard focus and the non-interactive unlisted row. */
static BOOL chartTierChosen(unsigned i) {
    return tierFilters[personalPage]==(int)i+1;
}

static RECT chartRow(OverviewLayout p,unsigned i) {
    int y=p.chartTop+px(42);
    for(unsigned k=0;k<i;k++) if(overviewCounts[k]) y+=p.chartStep;
    return (RECT){p.left-px(5),y,p.chartRight+px(5),y+p.chartStep};
}

static void drawTierRow(HDC dc,RECT row,unsigned i,unsigned hover,unsigned press,BOOL focus) {
    if(!overviewTotal||!overviewCounts[i]) return;
    int count=overviewCounts[i],mid=(row.top+row.bottom)/2;
    int left=row.left+px(5),end=row.right-px(24);
    wchar_t tier[]={L'T',(wchar_t)(L'0'+i),0},number[32];
    const wchar_t *name=i==6?(personalPage?L"未分级":L"待核实"):tier;
    COLORREF color=tierColor(tier);
    BOOL chosen=i<6&&chartTierChosen(i);
    COLORREF surface=blendColor(C_SURFACE,color,(chosen?6:0)+hover/11+press/14);
    RECT body=row;
    InflateRect(&body,0,-px(1));
    if(hover||press||chosen) rounded(dc,body,surface,surface,12);
    RECT tag=boxAt(left,mid-px(11),px(overviewCounts[6]?46:34),px(22));
    COLORREF chip=blendColor(C_SURFACE,color,darkMode?12:9);
    rounded(dc,tag,chip,chosen?blendColor(chip,color,56):chip,9);
    labelLine(dc,tag,miniFont,color,name,DT_CENTER);
    RECT amountCell={end-px(40),row.top,end,row.bottom};
    RECT fraction={amountCell.left-px(57),row.top,amountCell.left-px(5),row.bottom};
    swprintf(number,ARRAYSIZE(number),L"%d",count);
    labelLine(dc,amountCell,smallFont,C_TEXT,number,DT_RIGHT);
    int ratio=MulDiv(count,1000,overviewTotal);
    swprintf(number,ARRAYSIZE(number),L"%d.%d%%",ratio/10,ratio%10);
    COLORREF muted=blendColor(C_MUTED,C_TEXT,(chosen?9:0)+(hover+press)/9);
    labelLine(dc,fraction,smallFont,muted,number,DT_RIGHT);
    int radius=px(3)+MulDiv(px(1),(int)hover,100);
    RECT track={tag.right+px(11),mid-radius,fraction.left-px(8),mid+radius};
    if(track.right>track.left){
        COLORREF back=blendColor(surface,palette->soft,73);
        rounded(dc,track,back,back,7);
        int span=MulDiv(track.right-track.left,count,overviewTotal);
        unsigned progress=barProgress(i+1);
        if(progress){
            track.right=track.left+max(1,MulDiv(span,(int)progress,MOTION_FULL));
            if(track.right-track.left<=px(5)) fillColor(dc,track,color);
            else gradientPanel(dc,track,blendColor(color,surface,25),color,7);
        }
    }
    if(i<6){
        int x=end+px(13)+MulDiv(px(2),(int)hover,100);
        COLORREF ink=chosen?color:blendColor(C_MUTED,color,hover);
        HPEN pen=CreatePen(PS_SOLID,max(1,px(1)),ink);
        HGDIOBJ old=SelectObject(dc,pen);
        if(chosen){
            int r=px(4);
            MoveToEx(dc,x-r,mid-r,NULL);LineTo(dc,x+r,mid+r);
            MoveToEx(dc,x-r,mid+r,NULL);LineTo(dc,x+r,mid-r);
        } else {
            POINT angle[]={{x-px(2),mid-px(4)},{x+px(2),mid},{x-px(2),mid+px(4)}};
            Polyline(dc,angle,ARRAYSIZE(angle));
        }
        SelectObject(dc,old);DeleteObject(pen);
    }
    if(focus) focusOutline(dc,body,focusInk(),1);
}

static void drawTierChart(HDC dc,OverviewLayout p) {
    int left=p.left,end=p.chartRight,top=p.chartTop;
    if(!showLeaders()||!p.sideBySide) fillColor(dc,boxAt(left,top,end-left,1),C_LINE);
    labelLine(dc,(RECT){left,top+px(7),end,top+px(37)},heroFont,C_TEXT,L"品质分布",DT_LEFT);
    if(!p.metricHeight){
        wchar_t number[48];
        swprintf(number,ARRAYSIZE(number),L"共 %d 款皮肤",overviewTotal);
        labelLine(dc,(RECT){left+px(74),top+px(8),end,top+px(37)},smallFont,C_MUTED,number,DT_RIGHT);
    } else {
        int right=end-px(19);
        labelLine(dc,(RECT){right-px(97),top+px(8),right-px(45),top+px(37)},smallFont,C_MUTED,L"占比",DT_RIGHT);
        labelLine(dc,(RECT){right-px(40),top+px(8),right,top+px(37)},smallFont,C_MUTED,L"款数",DT_RIGHT);
    }
    if(end-left>=px(290)&&overviewTotal>overviewCounts[6]){
        const wchar_t *hint=tierFilters[personalPage]?L"点击取消筛选":L"点击筛选";
        labelLine(dc,(RECT){left+px(73),top+px(9),end-px(122),top+px(37)},miniFont,C_MUTED,hint,DT_LEFT);
    }
    for(unsigned i=0;i<ARRAYSIZE(overviewCounts);i++)
        if(overviewCounts[i]&&(i==6||!hChart[i])) drawTierRow(dc,chartRow(p,i),i,0,0,FALSE);
}

static void drawOverview(HDC dc,RECT bounds) {
    OverviewLayout p=overviewLayout(bounds.right,bounds.bottom);
    int left=p.left,right=p.right;
    if(overviewName){
        int x=left;
        RECT portrait=boxAt(x,px(15),px(44),px(44));
        if(drawPortrait(dc,overviewPortrait,portrait)){
            outline(dc,portrait,focusInk(),10,1);
            x=portrait.right+px(13);
        }
        const wchar_t *alias=overviewPortrait>=0?championTitle(portraitHeroIds[overviewPortrait]):L"";
        labelLine(dc,(RECT){x,px(10),right,px(39)},sectionFont,C_TEXT,overviewName,DT_LEFT);
        labelLine(dc,(RECT){x,px(38),right,px(61)},smallFont,C_MUTED,alias,DT_LEFT);
    }
    if(p.metricHeight) overviewAmount(dc,p);
    if(p.patchColumns){
        int y=p.patchTop;
        BOOL patch=showPatchCards();
        COLORREF accent=focusInk();
        gleam(dc,left+px(7),y+px(23),px(7),px(10),accent);
        labelLine(dc,(RECT){left+px(21),y+px(2),right-px(patch?48:94),y+px(44)},
                  patch?sectionFont:heroFont,C_TEXT,patch?PATCH_LABEL L" 新皮肤":overviewName?L"英雄皮肤":L"结果预览",DT_LEFT);
        if(featurePages()>1){
            wchar_t step[36];
            swprintf(step,ARRAYSIZE(step),L"%d / %d",featurePage+1,featurePages());
            labelLine(dc,(RECT){left+px(84),y,right-px(72),y+px(46)},smallFont,C_MUTED,step,DT_RIGHT);
        } else {
            wchar_t count[36];
            swprintf(count,ARRAYSIZE(count),L"%d 款",featureTotal);
            labelLine(dc,(RECT){right-px(65),y,right,y+px(46)},smallFont,C_MUTED,count,DT_RIGHT);
        }
    }
    drawTierChart(dc,p);
    if(p.seriesRows){
        int y=p.seriesTop;
        fillColor(dc,boxAt(left,y,right-left,1),C_LINE);
        labelLine(dc,(RECT){left,y,right-px(85),y+px(42)},heroFont,C_TEXT,
                  personalPage?L"收藏中的系列":L"按系列搜索",DT_LEFT);
    }
    if(p.leaderHeight){
        int y=p.leaderTop;
        labelLine(dc,(RECT){p.leaderLeft,y,p.right,y+px(40)},heroFont,C_TEXT,L"收藏最多的英雄",DT_LEFT);
    }
}
#endif
