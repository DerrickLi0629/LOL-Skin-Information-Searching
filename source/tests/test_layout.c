/* All-skin layout test. A memory DC is enough for text metrics. This entry
   point does not create windows, open the clipboard or read client data. */
#define wWinMain catalogMainUnused
#include "../main.c"
#undef wWinMain

static int failures;
static unsigned routes,navLayouts,notesInView;

static void checkStep(BOOL ok,const char *problem) {
    if(!ok&&failures++<12) printf("FAIL %s, dpi=%d\n",problem,scale);
}
static void reportFailure(const char *why,int field,RECT r,int width) {
    if(failures++<12)
        printf("FAIL %s id=%ls dpi=%d width=%d field=%d [%ld,%ld,%ld,%ld]\n",
               why,skins[selected].id,scale,width,field,r.left,r.top,r.right,r.bottom);
}

static void checkTarget(RECT r,const wchar_t *value,int field,RECT bounds) {
    if(IsRectEmpty(&r)||r.left<0||r.top<0||r.right>bounds.right||r.bottom>detailTotal){
        reportFailure("outside document",field,r,(int)bounds.right);
        return;
    }
    int page=max(1,(int)bounds.bottom-detailHeadingHeight);
    detailScroll=clamp((r.top+r.bottom-page)/2,0,max(0,detailTotal-page));
    int x=(r.left+r.right)/2,y=(r.top+r.bottom)/2+detailHeadingHeight-detailScroll;
    POINT point={x,y};
    SelectionField target;
    if(y<visibleCoverHeight()||y>=bounds.bottom||!selectionAt(point,&target)||
       wcscmp(value,target.text)||onSplash(point))
        reportFailure("cannot select",field,r,(int)bounds.right);
}

static void checkDocument(HDC dc,RECT bounds) {
    detailScroll=0;
    detailPortrait=portraitIndex(skins[selected].id);
    detailOwned=TRUE;
    layoutSkinDocument(dc,bounds);
    int noteBottom=detailNote.bottom+detailHeadingHeight;
    int document=detailTotal+detailHeadingHeight;
    if(document<=bounds.bottom) notesInView++;
    checkStep(document>=noteBottom+px(7),"clipped bottom margin");
    checkStep(priceBlockTop==coverExtra&&detailBreaks[0]>=priceBlockTop,"wrong price offset");
    checkStep(coverExtra>=px(57),"insufficient artwork");
    for(int n=0;n<=3;n++){
        DetailSteps controls=detailStepBounds(bounds,document,n);
        for(int i=0;i<2;i++){
            RECT button=controls.button[i],overlap;
            if(IsRectEmpty(&button)) continue;
            checkStep(button.top>=noteBottom+px(8)&&button.bottom<=bounds.bottom-px(8)&&
                      button.left>=0&&button.right<=bounds.right,"navigation outside free space");
            checkStep(n>1&&(n>2||i==1),"duplicate step");
            checkStep(!IntersectRect(&overlap,&controls.caption,&button)&&
                      !IntersectRect(&overlap,&button,&controls.button[1-i]),"overlapping steps");
        }
        navLayouts++;
    }
    if(!currentSplash||visibleCoverHeight()>=bounds.bottom||!championTitle(wcstoul(skins[selected].id,NULL,10)/1000)[0])
        reportFailure("invalid heading",1,detailTitle,(int)bounds.right);
    RECT targets[DETAIL_COUNT*2+1+REVIEW_ROWS*2+REVIEW_ACTIONS];
    int count=0;
    for(size_t i=0;i<ARRAYSIZE(displayFields);i++){
        int field=displayFields[i];
        const wchar_t *value=skins[selected].cells[field];
        if(!*value) continue;
        FieldLayout box=detailFields[field];
        targets[count++]=box.label;
        targets[count++]=box.value;
        checkTarget(box.label,detailFieldName(skins+selected,field),field,bounds);
        checkTarget(box.value,field==FIELD_MYTHIC?mythicAmount:field==FIELD_PRICE?detailAmount:value,field,bounds);
        if(field==FIELD_MYTHIC&&!IsRectEmpty(&mythicSource)){
            targets[count++]=mythicSource;
            checkTarget(mythicSource,mythicSourceText,field,bounds);
        }
    }
    for(int i=0;i<REVIEW_ACTIONS;i++){
        RECT r=reviewLayout.action[i];
        BOOL show=i==2||skins[selected].review.lines[i]!=NULL;
        if(!show&&IsRectEmpty(&r)) continue;
        if(!show||IsRectEmpty(&r)||r.left<0||r.top<coverExtra||r.right>bounds.right||r.bottom>detailTotal)
            reportFailure("review action",i,r,(int)bounds.right);
        const wchar_t *name=i==2?reviewLayout.button:skins[selected].review.lines[i]->name;
        if(labelWidth(dc,miniFont,name)+px(20)>r.right-r.left)
            reportFailure("review caption",i,r,(int)bounds.right);
        targets[count++]=r;
    }
    for(int i=0;i<reviewLayout.count;i++){
        EvidenceRow row=reviewLayout.row[i];
        targets[count++]=row.name;
        targets[count++]=row.value;
        checkTarget(row.name,row.label,20+i,bounds);
        checkTarget(row.value,row.text,20+i,bounds);
    }
    for(int i=0;i<count;i++){
        for(int j=0;j<i;j++){
            RECT overlap;
            if(IntersectRect(&overlap,&targets[i],&targets[j]))
                reportFailure("overlap",i,overlap,(int)bounds.right);
        }
    }
    for(int scrolled=0;scrolled<=1;scrolled++){
        detailScroll=scrolled?max(0,detailTotal+detailHeadingHeight-(int)bounds.bottom):0;
        RECT title=captionRect(detailTitle),meta=captionRect(detailMeta);
        SelectionField target;
        POINT name={title.left+1,title.top+1},id={meta.left+1,meta.top+1};
        if(title.right>bounds.right||title.bottom>meta.top||meta.bottom>visibleCoverHeight()||
           onSplash(name)||onSplash(id)||!selectionAt(name,&target)||wcscmp(target.text,skins[selected].name)||
           !selectionAt(id,&target)||!wcsstr(target.text,skins[selected].id))
            reportFailure("title or ID",1,title,(int)bounds.right);
    }
}

static void checkRoutes(void) {
    groupCatalog();
    for(int stride=1;stride<=9;stride++) for(int reverse=0;reverse<=1;reverse++){
        resultTotal=0;
        memset(resultSlots,0xff,sizeof(resultSlots));
        int first[SKIN_COUNT]={0},limit[SKIN_COUNT]={0};
        for(int step=0;step<groupCount;step++){
            int g=reverse?groupCount-1-step:step;
            first[g]=resultTotal;
            for(int j=groups[g].head;j>=0;j=nextSkin[j]) if(j%stride==0) appendResult(j);
            limit[g]=resultTotal;
        }
        int known=resultTotal;
        appendResult(SKIN_COUNT);
        appendResult(SKIN_COUNT+1);
        for(int mode=0;mode<3;mode++){
            filtersActive=mode==1;
            displayedQuery=prepareSkinQuery(mode==2?L"关键词":L"");
            for(int j=0;j<SKIN_COUNT;j++){
                int at=resultSlots[j];
                DetailRoute r=adjacentSkins(j);
                if(at<0){
                    checkStep(!r.count&&r.target[0]<0&&r.target[1]<0,"hidden skin");
                    continue;
                }
                int g=skinGroup[j],start=mode?0:first[g],end=mode?known:limit[g];
                checkStep(r.count==end-start&&r.at==at-start,"incorrect step range");
                if(r.count<2) checkStep(r.target[0]<0&&r.target[1]<0,"single result");
                else {
                    int prev=at==start?end-1:at-1,next=at+1==end?start:at+1;
                    checkStep(r.target[0]==resultOrder[prev]&&r.target[1]==resultOrder[next],
                              "incorrect previous or next result");
                    checkStep(r.singleHero==!mode,"incorrect hero scope");
                }
                routes++;
            }
            checkStep(!adjacentSkins(-1).count&&!adjacentSkins(SKIN_COUNT).count,"unlisted route");
        }
    }
    filtersActive=FALSE;
    displayedQuery=prepareSkinQuery(L"");
}

int main(void) {
    SetErrorMode(SEM_NOGPFAULTERRORBOX|SEM_FAILCRITICALERRORS);
    setvbuf(stdout,NULL,_IONBF,0);
    const int dpis[]={96,120,144,168,192};
    const int widths[]={248,269,318,344,375,460,630,952};
    HDC dc=CreateCompatibleDC(NULL);
    if(!dc) return 2;
    /* Use the portrait branch of the layout code. No resource decode is required. */
    portraitsDC=dc;
    checkRoutes();
    unsigned checked=0;
    for(size_t d=0;d<ARRAYSIZE(dpis);d++){
        scale=dpis[d];
        printf("Measuring %d DPI\n",scale);
        SelectObject(dc,GetStockObject(SYSTEM_FONT));
        if(!createUiFonts(NULL)) return 3;
        for(size_t w=0;w<ARRAYSIZE(widths);w++){
            RECT bounds=boxAt(0,0,px(widths[w]),px(w%2?620:304));
            for(selected=0;selected<SKIN_COUNT;selected++){
                reviewOpen=FALSE;
                checkDocument(dc,bounds);
                reviewOpen=TRUE;
                checkDocument(dc,bounds);
                checked+=2;
            }
        }
    }
    DeleteDC(dc);
    printf("Checked %u detail routes and %u navigation layouts, %u notes in initial view\n",
           routes,navLayouts,notesInView);
    printf("%s %u skin layouts, %u DPI levels, %d errors\n",failures?"FAIL":"PASS",
           checked,(unsigned)ARRAYSIZE(dpis),failures);
    return failures?1:0;
}
