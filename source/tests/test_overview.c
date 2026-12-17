/* Exercise the same geometry used to measure, draw and position the native
   child buttons. No window, user data, network or clipboard is needed. */
#define wWinMain catalogMainUnused
#include "../main.c"
#undef wWinMain

static unsigned failures,checks,modeCounts[5],leaderCases,leaderLayouts,turnFrames,stablePages;
static unsigned shortcutLines;
static int mode,width,height;

static void requireLayout(BOOL ok,const char *why) {
    if(!ok&&failures++<10)
        printf("FAIL %s, mode=%d, dpi=%d, width=%d, height=%d\n",why,mode,scale,width,height);
}

static void scenario(int number) {
    mode=number;
    personalPage=mode>=8;
    seriesAvailable[0]=12;
    seriesAvailable[1]=mode==8?12:mode==9?2:mode==10?1:0;
    patchReady=TRUE;
    overviewName=(mode==2||mode==3||mode==11)?L"安妮":NULL;
    overviewHasSnapshot=!personalPage&&mode%2==1;
    leaderCount=mode==8?3:mode==9?2:mode==10?1:0;
    featurePage=0;
    featureTotal=leaderCount?0:mode<=1?4:mode==11?7:mode+3;
    if(featureTotal>4) featurePage=(featureTotal-1)/4;
    progressPossible=personalPage?(leaderCount?SKIN_COUNT:19):0;
    overviewTotal=0;
    for(int i=0;i<7;i++){
        overviewCounts[i]=i<6?(mode==2||mode==3?i>2:mode==5?i==3:i+1):(mode==8);
        overviewTotal+=overviewCounts[i];
    }
    if(mode<=1){
        overviewCounts[3]+=SKIN_COUNT-overviewTotal;
        overviewTotal=SKIN_COUNT;
    }
}

static void checkGeometry(int w,int h) {
    width=w;height=h;
    int document=minimumOverviewHeight(w,h);
    OverviewLayout p=overviewLayout(w,h);
    requireLayout(p.left>0&&p.right<w&&p.right>p.left,"margin");
    requireLayout(p.chartStep>=px(28)&&p.chartBottom<=document-px(13),"chart height");
    requireLayout(p.chartRight-p.left>=px(208),"chart width");
    int y=overviewName?px(62):0;
    if(p.metricHeight&&!showPatchCards()){
        requireLayout(p.metricTop>=y,"metric above title");
        y=p.metricTop+p.metricHeight;
    }
    if(visibleFeatures()){
        requireLayout(p.patchTop>=y&&p.patchColumns>0,"preview heading");
        if(p.bannerHeight){
            requireLayout(showPatchCards()&&p.patchColumns==3,"unexpected banner");
            requireLayout(document<=h,"banner caused scroll");
        }
        if(featurePages()>1){
            int last=featurePage;
            featurePage=0;
            OverviewLayout full=overviewLayout(w,h);
            requireLayout(minimumOverviewHeight(w,h)==document,"scroll range changed on last page");
            requireLayout(full.patchTop==p.patchTop&&full.patchBottom==p.patchBottom&&
                          full.chartTop==p.chartTop&&full.chartBottom==p.chartBottom,"moving chart");
            featurePage=last;
            RECT end=featureBounds(p,visibleFeatures()-1);
            requireLayout(end.bottom==p.patchBottom&&end.right==p.right,"incomplete last row");
            stablePages++;
        }
        if(showPatchCards()) modeCounts[p.patchColumns]++;
        for(int i=0;i<visibleFeatures();i++){
            RECT r=featureBounds(p,i);
            requireLayout(r.top>=p.patchTop+px(46)&&r.left>=p.left&&r.right<=p.right,"image outside");
            requireLayout(r.right-r.left>=px(146)&&r.bottom-r.top>=px(81),"image size");
            for(int j=0;j<i;j++){
                RECT other=featureBounds(p,j),overlap;
                requireLayout(!IntersectRect(&overlap,&r,&other),"overlapping image");
            }
            y=max(y,r.bottom);
        }
    }
    if(p.metricHeight&&showPatchCards()){
        requireLayout(p.metricTop>=y,"summary overlaps cards");
        y=p.metricTop+p.metricHeight;
    }
    if(p.leaderHeight){
        int end=p.leaderTop+px(42)+p.leaderHeight;
        requireLayout(p.leaderTop>=y&&end<=document-px(13),"leader bounds");
        if(p.sideBySide)
            requireLayout(p.leaderLeft>=p.chartRight+px(5),"leader intrudes on chart");
        else y=end;
        for(unsigned i=0;i<leaderCount;i++){
            RECT r=leaderTile(p,(int)i);
            requireLayout(r.left>=p.leaderLeft&&r.right<=p.right&&r.top>=p.leaderTop+px(42)&&
                          r.bottom<=end+1,"collection shortcut bounds");
            for(unsigned j=0;j<i;j++){
                RECT other=leaderTile(p,(int)j),overlap;
                requireLayout(!IntersectRect(&overlap,&r,&other),"overlapping collection shortcuts");
            }
        }
    }
    requireLayout(p.chartTop>=y,"top of chart");
    y=p.chartTop+px(42);
    for(unsigned i=0;i<ARRAYSIZE(overviewCounts);i++){
        if(!overviewCounts[i]) continue;
        RECT row=chartRow(p,i);
        requireLayout(row.left>=0&&row.right<=w&&row.top==y&&row.bottom>y,"chart action");
        y=row.bottom;
    }
    requireLayout(y==p.chartBottom,"chart bottom");
    if(p.seriesRows){
        int slots=p.seriesRows*p.seriesColumns;
        requireLayout(showPatchCards()||showLeaders(),"suggestion outside home");
        requireLayout(p.seriesTop>=p.chartBottom&&document<=h,"series forced scroll");
        requireLayout(slots>0&&slots<=seriesAvailable[personalPage]&&
                      slots<=(int)ARRAYSIZE(hSeries),"series count");
        for(int i=0;i<slots;i++){
            RECT r=seriesBounds(p,i);
            requireLayout(r.top>=p.seriesTop+px(42)&&r.bottom<=h-px(13),"series height");
            requireLayout(r.right-r.left>=px(138)&&r.left>=p.left&&r.right<=p.right,"series width");
            for(int j=0;j<i;j++){
                RECT other=seriesBounds(p,j),overlap;
                requireLayout(!IntersectRect(&overlap,&r,&other),"overlapping searches");
            }
        }
    }
    checks++;
}

static void checkSeries(void) {
    for(int step=0;step<=9;step++){
        for(int i=0;i<SKIN_COUNT;i++) ownedCatalog[i]=step&&!(i%step);
        indexSeries();
        requireLayout(seriesAvailable[0]==(int)ARRAYSIZE(seriesKeys),"empty series");
        if(!step) requireLayout(seriesAvailable[1]==0,"unowned series");
        for(int page=0;page<2;page++){
            personalPage=page;
            int count=seriesAvailable[page],previous=INT_MAX;
            seriesSlots=min((int)ARRAYSIZE(hSeries),count);
            for(int start=0;start<count;start++){
                seriesStart[page]=start;
                const SeriesInfo *s=seriesEntry(0);
                requireLayout(s&&s->art[page]>=0,"missing cover");
                if(!s||s->art[page]<0) continue;
                if(page) requireLayout(s->owned<=previous&&skinIsOwned(s->art[page]),"collection order");
                previous=s->owned;
                SkinQuery q=prepareSkinQuery(s->name);
                requireLayout(matchesPreparedQuery(&skins[s->art[page]],&q),"unrelated cover");
                int matches=0;
                for(int j=0;j<SKIN_COUNT;j++)
                    if((!page||ownedCatalog[j])&&matchesPreparedQuery(&skins[j],&q)) matches++;
                requireLayout(matches>0&&matches==(page?s->owned:s->total),"incorrect result count");
                for(int i=1;i<seriesSlots;i++) requireLayout(seriesEntry(i)!=s,"duplicated query");
            }
        }
    }
}

static void checkLeaders(void) {
    groupCatalog();
    for(int step=0;step<=15;step++){
        for(int i=0;i<SKIN_COUNT;i++) ownedCatalog[i]=step&&(i+step/2)%step==0;
        for(int group=0;group<groupCount;group++){
            HeroGroup *g=&groups[group];
            int matched=0,total=0;
            for(int i=g->head;i>=0;i=nextSkin[i]){
                total++;
                if(ownedCatalog[i]) matched++;
            }
            g->owned=matched;
            CollectionLeader hero=collectionLeader(group);
            requireLayout(hero.owned==matched&&hero.total==total,"collection count");
            if(!matched) requireLayout(hero.art==-1,"unexpected unowned art");
            else if(hero.art<0||!skinIsOwned(hero.art)||skinGroup[hero.art]!=group)
                requireLayout(FALSE,"wrong hero's artwork or unowned skin");
            else {
                const Skin *cover=&skins[hero.art];
                for(int i=g->head;i>=0;i=nextSkin[i]){
                    if(!ownedCatalog[i]) continue;
                    int order=wcscmp(cover->quality,skins[i].quality);
                    requireLayout(order<0||(order==0&&_wtoi(cover->id)>=_wtoi(skins[i].id)),
                                  "inconsistent collection artwork");
                }
            }
            leaderCases++;
        }
    }
}

static void checkLeaderText(HDC dc) {
    scenario(8);
    height=px(600);
    for(int g=0;g<groupCount;g++){
        const wchar_t *hero=groups[g].name;
        for(unsigned n=0;n<leaderCount;n++) leaders[n].name=n==1?hero:groups[0].name;
        measureLeaderCaptions();
        int threshold=3*leaderTileMinimum+2*(px(17)+px(6));
        int widths[]={px(250),px(339),px(340),threshold-1,threshold,threshold+1,px(559),px(560),px(870)};
        for(unsigned w=0;w<ARRAYSIZE(widths);w++){
            width=widths[w];
            OverviewLayout p=overviewLayout(width,height);
            if(width==threshold) requireLayout(!p.leaderRows,"unused room for portraits");
            if(width==threshold-1) requireLayout(p.leaderRows,"insufficient room for portraits");
            for(int i=0;i<3;i++) for(int pressed=0;pressed<2;pressed++){
                RECT tile=leaderTile(p,i);
                if(pressed) InflateRect(&tile,-px(1),-px(1));
                LeaderBox b=leaderBounds(tile);
                requireLayout(b.row==p.leaderRows&&b.track.right-b.track.left>=px(19),"progress track");
                requireLayout(b.title.bottom<=b.count.top&&
                              (b.row?b.count.right<b.track.left:b.count.bottom<b.track.top),"overlapping text");
                HFONT face=leaderTitleFace(dc,b.title,hero);
                requireLayout(labelWidth(dc,face,hero)<=b.title.right-b.title.left,"truncated hero");
                requireLayout(cardLineHeight(dc,face)<=b.title.bottom-b.title.top,"cropped hero");
                wchar_t label[48];
                swprintf(label,ARRAYSIZE(label),b.row?L"%d / %d":L"%d / %d 款",
                         groups[g].available,groups[g].available);
                requireLayout(labelWidth(dc,miniFont,label)<=b.count.right-b.count.left,"truncated count");
                requireLayout(cardLineHeight(dc,miniFont)<=b.count.bottom-b.count.top,"cropped count");
                leaderLayouts++;
            }
        }
    }
}

/* Every layer must preserve the destination outside its dirty rectangle.
   Exercise both the usual shared target and a nested direct repaint. */
static void checkPaintLayers(HDC dc) {
    width=585;height=421;mode=-2;
    HBITMAP image=artSurface(dc,width,height);
    HGDIOBJ saved=image?SelectObject(dc,image):NULL;
    requireLayout(saved!=NULL,"missing layer test surface");
    if(!saved){if(image) DeleteObject(image);return;}
    RECT screen=boxAt(0,0,width,height);
    const COLORREF base=RGB(32,42,61),edge=RGB(69,119,145);
    GdiFlush();
    DWORD before=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
    for(int i=0;i<140;i++){
        int dx=(i*41)%97+1,dy=(i*43)%103+1;
        int w=(i*121)%471+4,h=(i*29)%299+4;
        RECT dirty=boxAt(dx,dy,w,h);
        fillColor(dc,screen,base);
        PaintLayer outer=beginLayer(dc,dirty);
        requireLayout(outer.dc!=dc&&paintStore.active,"layer unavailable");
        fillColor(outer.dc,dirty,edge);
        COLORREF accent=RGB(i+80,184,94);
        SetPixelV(outer.dc,dx+1,dy+1,accent);
        PaintLayer nested=beginLayer(dc,boxAt(0,0,1,1));
        requireLayout(nested.dc==dc,"nested paint reused busy storage");
        fillColor(nested.dc,screen,accent);
        endLayer(nested);
        OffsetViewportOrgEx(outer.dc,0,dy,NULL);
        SetPixelV(outer.dc,dx+w-1,h-1,accent);
        if(i%19==0) clearPaintStore();
        endLayer(outer);
        requireLayout(!paintStore.active,"paint store remained locked");
        requireLayout(GetPixel(dc,0,0)==accent&&GetPixel(dc,dx-1,dy)==base&&
                      GetPixel(dc,dx+w,dy+h-1)==base&&GetPixel(dc,dx,dy)==edge&&
                      GetPixel(dc,dx+1,dy+1)==accent&&GetPixel(dc,dx+w-1,dy+h-1)==accent,
                      "dirty rectangle or viewport");
    }
    clearPaintStore();
    GdiFlush();
    requireLayout(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)<=before,"leaked paint layers");
    SelectObject(dc,saved);
    DeleteObject(image);
}

static unsigned settingCount;
static void checkSettingsLayout(HDC dc) {
    const int widths[]={620,640,701,702,703,840,1140};
    const int heights[]={420,421,435,448,459,460,461,463,476,477,480,540,920};
    mode=-2;
    for(unsigned a=0;a<ARRAYSIZE(widths);a++) for(unsigned b=0;b<ARRAYSIZE(heights);b++){
        width=px(widths[a]);height=px(heights[b]);
        SettingsLayout p=settingsLayout(boxAt(0,0,width,height));
        requireLayout(p.card.left>=0&&p.card.right<=width&&p.card.top>px(64)&&
                      p.card.bottom<height&&p.title.top>p.card.top,"settings panel");
        requireLayout(p.title.bottom<=p.summary.top&&p.summary.bottom<p.caption.top&&
                      p.caption.bottom<=p.field.top&&p.field.bottom<=p.hint.top&&
                      p.hint.bottom<p.note.top&&p.note.bottom<p.actions&&
                      p.actions+px(38)<p.card.bottom,"overlapping update controls");
        requireLayout(p.field.right-p.field.left>px(112)+px(272)&&
                      p.field.bottom-p.field.top>px(11)+px(25),"update controls clipped");
        requireLayout(p.note.bottom-p.note.top>=px(25)+cardLineHeight(dc,smallFont)&&
                      p.note.right-p.note.left-px(62)>=labelWidth(dc,smallFont,
                         L"请填写仓库所有者和项目名，例如 owner/repository。当前设置未改变。"),
                      "update status message clipped");
        requireLayout(p.hint.right-p.hint.left>=labelWidth(dc,smallFont,
                      L"支持 owner/repository 或完整的 GitHub 仓库链接。留空可暂停检查。"),
                      "update guidance clipped");
        settingCount++;
    }
}

static void checkContentDpi(void) {
    for(int native=96;native<=300;native+=12){
        for(int w=620;w<2500;w+=17) for(int h=420;h<1700;h+=29){
            int dpi=contentDpi(native,w,h);
            requireLayout(dpi>=96&&dpi<=native&&MulDiv(620,dpi,96)<=w&&
                          MulDiv(420,dpi,96)<=h,"content does not fit work area");
            if(w*96>=620*native&&h*96>=420*native)
                requireLayout(dpi==native,"unexpected change to monitor DPI");
        }
        requireLayout(contentDpi(native,0,0)==native,"minimizing changed DPI");
    }
}

static void checkShortcuts(HDC dc) {
    const int widths[]={536,610,624,680,724,760,780,810,813,820,840,940,1060,1350,1660};
    const int heights[]={420,421,435,459,484,500,509,523,540,546,569,586,587,588,600,640,720,840,1140};
    mode=-1;
    for(unsigned a=0;a<ARRAYSIZE(widths);a++) for(unsigned b=0;b<ARRAYSIZE(heights);b++){
        width=px(widths[a]);height=px(heights[b]);
        ShortcutLayout p=shortcutLayout(boxAt(0,0,width,height));
        requireLayout(p.group[0].right<p.group[1].left&&p.group[1].right<=width&&
                      p.group[0].top>=px(64)&&p.group[1].bottom<p.group[3].top&&
                      p.group[2].bottom<=height,"shortcut panels");
        requireLayout(p.footer.bottom-p.footer.top>=cardLineHeight(dc,smallFont),"cropped footer");
        for(int i=0;i<4;i++){
            RECT box=p.group[i];
            const ShortcutGroup *g=&shortcutGroups[i];
            for(int row=0;row<g->rows;row++){
                ShortcutLine l=shortcutLine(dc,p,i,row);
                requireLayout(l.action.left>=box.left&&l.cap.right<=box.right&&
                              l.action.top>=box.top&&l.action.bottom<=box.bottom&&
                              l.cap.top>=l.action.top&&l.cap.bottom<=l.action.bottom&&
                              l.action.right<l.cap.left,"overlapping shortcut");
                requireLayout(labelWidth(dc,l.face,g->items[row].name)<=l.action.right-l.action.left&&
                              cardLineHeight(dc,l.face)<=l.action.bottom-l.action.top,"cropped shortcut label");
                requireLayout(labelWidth(dc,l.keyFace,l.keys)<l.cap.right-l.cap.left&&
                              cardLineHeight(dc,l.keyFace)<=l.cap.bottom-l.cap.top,"cropped shortcut key");
                shortcutLines++;
            }
        }
    }
}

static void checkPageTurns(void) {
    const int widths[]={145,182,231,399,827,1133,1919,4512};
    for(unsigned i=0;i<ARRAYSIZE(widths);i++){
        int w=widths[i],gap=clamp(w/24,px(6),px(12));
        int outgoing=w,incoming=0;
        for(unsigned t=0;t<=MOTION_FULL;t++){
            unsigned progress=easeInOut(t);
            PageSlices a=pageSlices(w,gap,progress,1),b=pageSlices(w,gap,progress,-1);
            requireLayout(a.oldWidth<=outgoing&&a.newWidth>=incoming&&
                          a.oldWidth>=0&&a.newWidth<=w,"non-monotone slide");
            requireLayout(a.oldX==0&&a.oldSource+a.oldWidth==w&&
                          a.newSource==0&&a.newX+a.newWidth==w,"forward slice");
            requireLayout(b.oldSource==0&&b.oldX+b.oldWidth==w&&
                          b.newX==0&&b.newSource+b.newWidth==w,"backward slice");
            requireLayout(a.oldWidth==b.oldWidth&&a.newWidth==b.newWidth&&
                          a.oldWidth+a.newWidth<=w&&a.oldWidth+a.newWidth>=w-gap,
                          "overlap or gap");
            if(!t) requireLayout(a.oldWidth==w&&!a.newWidth,"incomplete first frame");
            outgoing=a.oldWidth;
            incoming=a.newWidth;
            turnFrames+=2;
        }
        requireLayout(!outgoing&&incoming==w,"incomplete final frame");
    }
    GdiFlush();
    DWORD before=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
    PageTurn page={.direction=1};
    for(unsigned i=0;i<PAGE_TILES;i++){
        page.tile[i].outgoing=CreateBitmap(3,2,1,1,NULL);
        page.tile[i].incoming=CreateBitmap(4,3,1,1,NULL);
        requireLayout(page.tile[i].outgoing&&page.tile[i].incoming,"page allocation");
    }
    GdiFlush();
    DWORD used=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
    dropPageTile(page.tile);
    endPageTurn(&page);
    endPageTurn(&page);
    GdiFlush();
    DWORD after=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
    requireLayout(!page.direction&&!page.tile[0].outgoing&&!page.tile[PAGE_TILES-1].incoming,
                  "stale page handles");
    requireLayout(used>=before+2*PAGE_TILES&&after<=before,"leaked page images");
}

int main(void) {
    HDC dc=CreateCompatibleDC(NULL);
    if(!dc) return 2;
    checkContentDpi();
    checkPaintLayers(dc);
    checkSeries();
    checkLeaders();
    const int dpis[]={96,120,144,168,192,216,240,288};
    const int widths[]={250,270,319,320,339,340,349,350,351,352,434,515,516,544,
                        545,559,560,653,654,720,787,788,850,1000,1258,1680};
    const int heights[]={236,320,380,419,460,495,510,530,540,553,568,574,579,580,
                         600,615,640,662,677,713,756,800,865,920,1000,1192,1550};
    for(unsigned d=0;d<ARRAYSIZE(dpis);d++){
        scale=dpis[d];
        if(!createUiFonts(NULL)) return 3;
        checkShortcuts(dc);
        checkSettingsLayout(dc);
        checkPageTurns();
        checkLeaderText(dc);
        for(int s=0;s<12;s++){
            scenario(s);
            for(unsigned w=0;w<ARRAYSIZE(widths);w++)
                for(unsigned h=0;h<ARRAYSIZE(heights);h++)
                    for(int edge=-1;edge<=1;edge++)
                        checkGeometry(px(widths[w])+edge,px(heights[h])-edge);
        }
    }
    for(int i=1;i<=4;i++) requireLayout(modeCounts[i]>0,"missing card mode");
    DeleteDC(dc);
    printf("Checked %u update panel layouts\n",settingCount);
    printf("Checked %u shortcut labels and keycaps\n",shortcutLines);
    printf("Checked %u page frames, %u stable page layouts\n",turnFrames,stablePages);
    printf("Checked %u representative covers, %u collection shortcut layouts\n",leaderCases,leaderLayouts);
    printf("%s %u overview layouts, %u featured covers, %u issues\n",
           failures?"FAIL":"PASS",checks,modeCounts[3],failures);
    return failures>0;
}
