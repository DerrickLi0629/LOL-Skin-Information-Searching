#ifndef LOL_DETAIL_VIEW_H
#define LOL_DETAIL_VIEW_H

enum { FIELD_TIER=3, FIELD_RARITY=4, FIELD_PRICE=5, FIELD_DATE=6,
       FIELD_ACCESS=7, FIELD_LIMITED=8, FIELD_NOTE=9, FIELD_MYTHIC=10 };
static const int displayFields[]={FIELD_PRICE,FIELD_TIER,FIELD_RARITY,FIELD_DATE,
                                  FIELD_ACCESS,FIELD_LIMITED,FIELD_MYTHIC,FIELD_NOTE};
typedef struct { RECT label,value; } FieldLayout;
static FieldLayout detailFields[DETAIL_COUNT];
static RECT detailTitle,detailMeta,detailBadge,mythicSource;
static wchar_t mythicAmount[96],mythicSourceText[128];
static wchar_t detailMetaText[160];
static int detailBreaks[2];
static BOOL measuringDetail;

/* Measure and paint each line with the same font and boundaries. Long tokens can
   wrap within the field; keep UTF-16 surrogate pairs together at a line break. */
static int wrapped(HDC dc,const wchar_t *text,RECT rect,BOOL draw) {
    TEXTMETRICW metrics;
    GetTextMetricsW(dc,&metrics);
    int advance=metrics.tmHeight+px(3), y=rect.top;
    int width=clamp(rect.right-rect.left,1,INT_MAX);
    while(*text){
        int paragraph=(int)wcscspn(text,L"\r\n"),fit=paragraph;
        if(paragraph){
            SIZE size;
            if(!GetTextExtentExPointW(dc,text,paragraph,width,&fit,NULL,&size)) fit=1;
            if(fit<1) fit=1;
            if(fit<paragraph&&text[fit]>=0xDC00&&text[fit]<=0xDFFF&&
               text[fit-1]>=0xD800&&text[fit-1]<=0xDBFF) fit=fit==1?2:fit-1;
            if(fit<paragraph&&text[fit]<128&&text[fit]>L' '&&text[fit-1]<128){
                int split=fit;
                while(split&&text[split-1]>L' '&&text[split-1]<128) split--;
                if(split) fit=split;
            }
            if(draw) ExtTextOutW(dc,rect.left,y,ETO_CLIPPED,&rect,text,fit,NULL);
            text+=fit;
        }
        y+=advance;
        if(*text==L'\r') text++;
        if(*text==L'\n') text++;
    }
    return y>rect.top?y-rect.top:advance;
}

static HFONT detailValueFont(int field) {
    return (field==FIELD_PRICE||field==FIELD_MYTHIC)?sectionFont:font;
}

static int placeField(HDC dc,int field,int left,int right,int y,BOOL stacked) {
    FieldLayout *box=&detailFields[field];
    int split=left+clamp((right-left)/3,px(50),px(110));
    box->label=(RECT){left,y+px(10),stacked?right:split-px(8),0};
    SelectObject(dc,smallFont);
    box->label.bottom=box->label.top+wrapped(dc,detailLabels[field],box->label,FALSE);
    box->value=(RECT){stacked?left:split,stacked?box->label.bottom+px(3):box->label.top,right,0};
    SelectObject(dc,detailValueFont(field));
    const wchar_t *text=field==FIELD_MYTHIC?mythicAmount:skins[selected].cells[field];
    int height=field==FIELD_TIER?px(26):wrapped(dc,text,box->value,FALSE);
    box->value.bottom=box->value.top+height;
    return max(box->value.bottom,box->label.bottom)+px(10);
}

static int placeMythicField(HDC dc,int left,int right,int y) {
    const wchar_t *text=skins[selected].cells[FIELD_MYTHIC];
    const wchar_t *source=wcschr(text,L'（');
    int length=source?(int)(source-text):(int)wcslen(text);
    lstrcpynW(mythicAmount,text,min(length+1,(int)ARRAYSIZE(mythicAmount)));
    SetRectEmpty(&mythicSource);
    int end=placeField(dc,FIELD_MYTHIC,left,right,y,TRUE);
    if(source&&source[1]){
        lstrcpynW(mythicSourceText,source+1,ARRAYSIZE(mythicSourceText));
        wchar_t *closing=wcsrchr(mythicSourceText,L'）');
        if(closing) *closing=0;
        SelectObject(dc,smallFont);
        mythicSource=(RECT){left,end-px(6),right,0};
        mythicSource.bottom=mythicSource.top+wrapped(dc,mythicSourceText,mythicSource,FALSE);
        end=mythicSource.bottom+px(10);
    }
    return end;
}

static void measureDetailHeading(HDC dc,RECT rc) {
    const int left=px(18),right=rc.right-px(18);
    int textX=detailPortrait>=0&&portraitsDC?left+px(52):left;
    detailTitle=(RECT){textX,px(14),max(textX+1,right),0};
    SelectObject(dc,sectionFont);
    detailTitle.bottom=detailTitle.top+wrapped(dc,skins[selected].name,detailTitle,FALSE);
    swprintf(detailMetaText,ARRAYSIZE(detailMetaText),L"%ls  ·  ID %ls",skins[selected].hero,skins[selected].id);
    SelectObject(dc,smallFont);
    detailMeta=(RECT){textX,detailTitle.bottom+px(5),right,0};
    SIZE size;
    GetTextExtentPoint32W(dc,detailMetaText,(int)wcslen(detailMetaText),&size);
    if(size.cx>right-textX && textX>left){
        detailMeta.left=left;
        detailMeta.top=max(detailMeta.top,px(62));
    }
    int metaWidth=right-detailMeta.left;
    int metaHeight=size.cx<=metaWidth?size.cy:wrapped(dc,detailMetaText,detailMeta,FALSE);
    detailMeta.bottom=detailMeta.top+max(metaHeight,px(20));
    SetRectEmpty(&detailBadge);
    if(detailOwned){
        BOOL fits=size.cx+px(70)<=metaWidth;
        int x=fits?right-px(58):detailMeta.left;
        int y=fits?detailMeta.top:detailMeta.bottom+px(5);
        detailBadge=(RECT){x,y,x+px(58),y+px(20)};
        if(fits) detailMeta.right=x-px(8);
    }
    int portraitBottom=detailPortrait>=0&&portraitsDC?px(56):0;
    detailHeadingHeight=max(portraitBottom,max(detailMeta.bottom,detailBadge.bottom))+px(13);
}

static void drawDetailHeading(HDC dc,RECT rc) {
    RECT bg={0,0,rc.right,detailHeadingHeight};
    fillColor(dc,bg,palette->header);
    if(detailPortrait>=0) drawPortrait(dc,detailPortrait,(RECT){px(18),px(15),px(59),px(56)});
    HGDIOBJ saved=SelectObject(dc,sectionFont);
    SetTextColor(dc,C_TEXT);
    wrapped(dc,skins[selected].name,detailTitle,TRUE);
    SelectObject(dc,smallFont);
    SetTextColor(dc,C_MUTED);
    SIZE metaSize;GetTextExtentPoint32W(dc,detailMetaText,(int)wcslen(detailMetaText),&metaSize);
    if(metaSize.cx>detailMeta.right-detailMeta.left) wrapped(dc,detailMetaText,detailMeta,TRUE);
    else DrawTextW(dc,detailMetaText,-1,&detailMeta,DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX);
    if(detailOwned){
        COLORREF surface=darkMode?RGB(38,77,63):RGB(224,244,234);
        rounded(dc,detailBadge,surface,surface,8);
        SetTextColor(dc,darkMode?RGB(169,231,198):RGB(20,97,70));
        DrawTextW(dc,L"已拥有",-1,&detailBadge,DT_SINGLELINE|DT_CENTER|DT_VCENTER);
    }
    fillColor(dc,(RECT){0,detailHeadingHeight-1,rc.right,detailHeadingHeight},C_LINE);
    SelectObject(dc,saved);
}

static void layoutLeaders(HWND h) {
    BOOL visible=showLeaders();
    if(!visible && !(GetWindowLongPtrW(h,GWL_EXSTYLE)&WS_EX_CONTROLPARENT)) return;
    LONG_PTR exStyle=GetWindowLongPtrW(h,GWL_EXSTYLE);
    if(((exStyle&WS_EX_CONTROLPARENT)!=0)!=visible)
        SetWindowLongPtrW(h,GWL_EXSTYLE,visible?exStyle|WS_EX_CONTROLPARENT:exStyle&~WS_EX_CONTROLPARENT);
    RECT client;GetClientRect(h,&client);
    OverviewLayout p=overviewLayout(client.right);
    int gap=px(6),width=max(0,p.right-p.leaderLeft-2*gap);
    int top=p.leaderTop+px(38)-detailScroll;
    for(unsigned i=0;i<ARRAYSIZE(hLeader);i++){
        if(!hLeader[i]) continue;
        BOOL show=visible&&i<leaderCount;
        if(show){
            if(p.leaderRows){
                int y=top+(int)i*(px(43)+px(5));
                MoveWindow(hLeader[i],p.leaderLeft,y,p.right-p.leaderLeft,px(43),FALSE);
            } else {
                int x=p.leaderLeft+(int)i*gap+MulDiv(width,(int)i,3);
                int right=p.leaderLeft+(int)i*gap+MulDiv(width,(int)i+1,3);
                MoveWindow(hLeader[i],x,top,right-x,px(99),FALSE);
            }
        }
        showControl(hLeader[i],show);
        if(show) InvalidateRect(hLeader[i],NULL,FALSE);
    }
}

static void measureDetail(HWND h) {
    /* Showing a scrollbar can synchronously change the client width. */
    if(measuringDetail) return;
    measuringDetail=TRUE;
    HDC dc=GetDC(h);
    HGDIOBJ old=SelectObject(dc,font);
    for(int pass=0;pass<3;pass++){
        RECT rc;
        GetClientRect(h,&rc);
        detailTotal=detailHeadingHeight=0;
        if(selected>=0){
            measureDetailHeading(dc,rc);
            int left=px(18),right=rc.right-px(18),split=(left+right)/2;
            int y=placeField(dc,FIELD_PRICE,left,right,0,TRUE);
            if(*skins[selected].cells[FIELD_MYTHIC])
                y=placeMythicField(dc,left+px(12),right-px(12),y+px(3))+px(9);
            detailBreaks[0]=y;
            int tierEnd=placeField(dc,FIELD_TIER,left,split-px(8),y,TRUE);
            int rarityEnd=placeField(dc,FIELD_RARITY,split+px(8),right,y,TRUE);
            y=max(tierEnd,rarityEnd);
            detailBreaks[1]=y;
            for(int i=FIELD_DATE;i<=FIELD_LIMITED;i++) y=placeField(dc,i,left,right,y,FALSE);
            int noteEnd=placeField(dc,FIELD_NOTE,left,right,y,TRUE);
            detailTotal=measureSplash(left,right,noteEnd);
        } else if(overviewTotal>0) detailTotal=minimumOverviewHeight(rc.right);
        int page=max(1,rc.bottom-detailHeadingHeight);
        detailScroll=clamp(detailScroll,0,max(0,detailTotal-page));
        SCROLLINFO si={.cbSize=sizeof(si),.fMask=SIF_RANGE|SIF_PAGE|SIF_POS,
                       .nMax=max(0,detailTotal-1),.nPage=(UINT)page,.nPos=detailScroll};
        SetScrollInfo(h,SB_VERT,&si,TRUE);
        RECT after;
        GetClientRect(h,&after);
        if(after.right==rc.right) break;
    }
    SelectObject(dc,old);
    ReleaseDC(h,dc);
    measuringDetail=FALSE;
    layoutLeaders(h);
}

static void scrollDetail(HWND h,int position) {
    SCROLLINFO info={.cbSize=sizeof(info),.fMask=SIF_POS,.nPos=position};
    int previous=detailScroll;
    detailScroll=SetScrollInfo(h,SB_VERT,&info,TRUE);
    if(detailScroll!=previous){
        layoutLeaders(h);
        RECT content;GetClientRect(h,&content);
        content.top=detailHeadingHeight;
        InvalidateRect(h,&content,FALSE);
    }
}

static void drawFields(HDC dc,RECT bounds) {
    int offset=detailHeadingHeight-detailScroll;
    int saved=SaveDC(dc);
    IntersectClipRect(dc,0,detailHeadingHeight,bounds.right,bounds.bottom);
    SetViewportOrgEx(dc,0,offset,NULL);
    int left=px(18),right=bounds.right-px(18);
    for(unsigned i=0;i<ARRAYSIZE(detailBreaks);i++){
        int y=detailBreaks[i];
        fillColor(dc,(RECT){left,y-1,right,y},C_LINE);
    }
    if(*skins[selected].cells[FIELD_MYTHIC]){
        FieldLayout card=detailFields[FIELD_MYTHIC];
        RECT box={left,card.label.top-px(10),right,max(card.value.bottom,mythicSource.bottom)+px(10)};
        COLORREF accent=personalPage?collectionInk():palette->warning;
        rounded(dc,box,blendColor(C_SURFACE,accent,8),blendColor(C_LINE,accent,24),12);
    }
    RECT note={0,detailFields[FIELD_NOTE].label.top-px(10),bounds.right,splashNoteEnd};
    fillColor(dc,note,palette->header);
    for(unsigned i=0;i<ARRAYSIZE(displayFields);i++){
        int field=displayFields[i];
        if(!*skins[selected].cells[field]) continue;
        FieldLayout *box=&detailFields[field];
        int bottom=field==FIELD_MYTHIC?max(box->value.bottom,mythicSource.bottom):box->value.bottom;
        if(bottom<detailScroll||box->label.top+offset>bounds.bottom) continue;
        SelectObject(dc,smallFont);
        SetTextColor(dc,C_MUTED);
        wrapped(dc,detailLabels[field],box->label,TRUE);
        const wchar_t *value=field==FIELD_MYTHIC?mythicAmount:skins[selected].cells[field];
        if(field==FIELD_TIER) tierPill(dc,value,box->value,FALSE);
        else{
            SelectObject(dc,detailValueFont(field));
            SetTextColor(dc,wcsstr(value,L"待核实")?palette->warning:C_TEXT);
            wrapped(dc,value,box->value,TRUE);
        }
    }
    if(*skins[selected].cells[FIELD_MYTHIC]&&!IsRectEmpty(&mythicSource)){
        SelectObject(dc,smallFont);
        SetTextColor(dc,C_MUTED);
        wrapped(dc,mythicSourceText,mythicSource,TRUE);
    }
    drawSplash(dc,bounds.bottom-offset);
    RestoreDC(dc,saved);
    drawDetailHeading(dc,bounds);
}
#endif
