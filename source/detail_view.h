#ifndef LOL_DETAIL_VIEW_H
#define LOL_DETAIL_VIEW_H

static const int displayFields[]={FIELD_PRICE,FIELD_TIER,FIELD_RARITY,FIELD_DATE,
                                  FIELD_ACCESS,FIELD_LIMITED,FIELD_MYTHIC,FIELD_NOTE};
typedef struct { RECT label,value; } FieldLayout;
static FieldLayout detailFields[DETAIL_COUNT];
static RECT detailTitle,detailMeta,detailAvatar,mythicSource,detailNote;
static HFONT detailTitleFace,detailPriceFace;
static BOOL detailStrip;
static int stripDividers[2],priceBlockTop;
static wchar_t mythicAmount[96],mythicSourceText[128];
static wchar_t detailMetaText[160];
static int detailBreaks[2];
static BOOL measuringDetail;
enum { SCROLL_TIMER=10, CONTENT_TIMER=11, OVERVIEW_MS=430, FIELD_MS=225 };
static Motion scrollMotion;
static BOOL scrollingDetail;
static uint64_t contentStarted;
static unsigned fieldPhase=MOTION_FULL;
static int wheelRemainder;

/* Measure and paint each line with the same font and boundaries. Long tokens can
   wrap within the field; keep UTF-16 surrogate pairs together at a line break. */
static int wrapped(HDC dc,const wchar_t *text,RECT rect,BOOL draw) {
    BOOL title=selected>=0&&text==skins[selected].name;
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
            /* Break before a closing mark first, then keep the preceding ASCII
               token (dates, times and prices) intact whenever it fits a line. */
            if(fit>1&&fit<paragraph&&wcschr(L"，。、；：？！）》」】…",text[fit])){
                int prior=fit-1;
                if(prior>0&&text[prior]>=0xDC00&&text[prior]<=0xDFFF) prior--;
                if(prior>0) fit=prior;
            }
            if(fit<paragraph&&text[fit]<128&&text[fit]>L' '&&text[fit-1]<128){
                int split=fit;
                while(split&&text[split-1]>L' '&&text[split-1]<128) split--;
                if(split) fit=split;
            }
            /* Treat a sale deadline as one unit when the full date and time
               fit on the next line. Leave the copied text unchanged. */
            if(fit>10&&fit<paragraph){
                int space=fit;
                while(space>10&&fit-space<6&&text[space]!=L' ') space--;
                if(space>10&&space+5<paragraph&&text[space]==L' '&&
                   text[space-6]==L'-'&&text[space-3]==L'-'&&text[space+3]==L':'&&
                   GetTextExtentPoint32W(dc,text+space-10,16,&size)&&size.cx<=width)
                    fit=space-10;
            }
            /* Keep short parenthetical price notes together. For a dangling
               word at the end of a sentence, prefer a nearby clause break. */
            if(fit>1&&fit<paragraph){
                const wchar_t *open=wmemchr(text,L'（',(size_t)fit);
                if(open&&open>text&&text[paragraph-1]==L'）'&&
                   GetTextExtentPoint32W(dc,open,(int)(text+paragraph-open),&size)&&size.cx<=width)
                    fit=(int)(open-text);
                else if(paragraph-fit<=3&&fit>7){
                    for(int i=fit;i>fit/2;i--){
                        if(wcschr(L"，。；：、",text[i-1])){fit=i;break;}
                    }
                }
            }
            if(fit<paragraph&&fit>4){
                /* Avoid dangling one or two CJK characters and keep a short
                   name or form after the last space on the same line. */
                if(title){
                    int space=fit;
                    while(space>fit/3&&text[space]!=L' ') space--;
                    if(space>fit/3&&text[space]==L' '&&
                       GetTextExtentPoint32W(dc,text+space+1,paragraph-space-1,&size)&&size.cx<=width)
                        fit=space;
                } else if(paragraph-fit==1&&fit>5&&text[fit]>=0x4E00&&
                          text[fit-1]>=0x4E00&&text[fit-2]>=0x4E00&&
                          !wcschr(L"，。、；：！？）》」】…",text[fit-1])&&
                          !wcschr(L"，。、；：！？）》」】…",text[fit-2])) fit-=2;
            }
            if(draw) ExtTextOutW(dc,rect.left,y,ETO_CLIPPED,&rect,text,fit,NULL);
            text+=fit;
            if(fit<paragraph) while(*text==L' ') text++;
        }
        y+=advance;
        if(*text==L'\r') text++;
        if(*text==L'\n') text++;
    }
    return y>rect.top?y-rect.top:advance;
}

#include "review_view.h"

static HFONT detailValueFont(int field) {
    if(field==FIELD_PRICE) return detailPriceFace;
    if(field==FIELD_MYTHIC) return sectionFont;
    if(field==FIELD_RARITY&&detailStrip) return heroFont;
    return font;
}

static int placeField(HDC dc,int field,int left,int right,int y,BOOL stacked) {
    FieldLayout *box=&detailFields[field];
    int split=left+clamp((right-left)/3,px(78),px(126));
    if(field>=FIELD_DATE&&field<=FIELD_LIMITED){
        split=left+clamp((right-left)/3,px(89),px(126));
        left+=px(24);
    }
    if(field==FIELD_PRICE) split=left+px(118);
    if(field==FIELD_RARITY) split=left+px(84);
    if(field==FIELD_TIER) split=left+clamp((right-left)-px(60),px(68),px(118));
    box->label=(RECT){left,y+px(10),stacked?right:split-px(8),0};
    SelectObject(dc,smallFont);
    box->label.bottom=box->label.top+wrapped(dc,detailFieldName(skins+selected,field),box->label,FALSE);
    box->value=(RECT){stacked?left:split,stacked?box->label.bottom+px(3):box->label.top,right,0};
    SelectObject(dc,detailValueFont(field));
    const wchar_t *text=field==FIELD_MYTHIC?mythicAmount:field==FIELD_PRICE?detailAmount:skins[selected].cells[field];
    int height=field==FIELD_TIER?px(26):wrapped(dc,text,box->value,FALSE);
    box->value.bottom=box->value.top+height;
    if(!stacked){
        int line=max(height,box->label.bottom-box->label.top);
        if(field==FIELD_PRICE||field==FIELD_RARITY||field==FIELD_TIER) line=max(line,px(26));
        if(line<=px(29)){
            OffsetRect(&box->label,0,(line-(box->label.bottom-box->label.top))/2);
            OffsetRect(&box->value,0,(line-height)/2);
            return y+line+px(20);
        }
    }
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
    const Skin *skin=&skins[selected];
    int left=px(18),right=max(rc.right-px(18),left+1);
    int x=left;
    BOOL portrait=detailPortrait>=0&&portraitsDC&&rc.right>=px(320);
    if(portrait) x+=px(54);
    detailTitleFace=rc.right>=px(370)?displayFont:sectionFont;
    detailTitle=(RECT){x,px(12),right,0};
    SelectObject(dc,detailTitleFace);
    detailTitle.bottom=detailTitle.top+wrapped(dc,skin->name,detailTitle,FALSE);
    int titleWidth=labelWidth(dc,detailTitleFace,skin->name);
    detailTitle.right=min(right,x+titleWidth+px(2));
    const wchar_t *alias=championTitle(wcstoul(skin->id,NULL,10)/1000);
    swprintf(detailMetaText,ARRAYSIZE(detailMetaText),L"%ls  ·  %ls    ID %ls",skin->hero,alias,skin->id);
    int space=right-x-(detailOwned?px(21):0);
    if(!alias[0]||labelWidth(dc,smallFont,detailMetaText)>space)
        swprintf(detailMetaText,ARRAYSIZE(detailMetaText),L"%ls  ·  ID %ls",skin->hero,skin->id);
    int w=labelWidth(dc,smallFont,detailMetaText);
    detailMeta=(RECT){x,detailTitle.bottom+px(2),min(right,x+w+px(2)),0};
    SelectObject(dc,smallFont);
    detailMeta.bottom=detailMeta.top+max(px(20),wrapped(dc,detailMetaText,detailMeta,FALSE));
    detailHeadingHeight=detailMeta.bottom+px(11);
    detailAvatar=portrait?boxAt(left,(detailHeadingHeight-px(41))/2,px(41),px(41)):(RECT){0};
    measureCover(rc);
}

static RECT captionRect(RECT slot) {
    OffsetRect(&slot,0,captionOffset());
    return slot;
}

static BOOL onSplash(POINT pt) {
    if(selected<0||!currentSplash||pt.y<0||pt.y>=visibleCoverHeight()) return FALSE;
    RECT title=captionRect(detailTitle),meta=captionRect(detailMeta);
    return !PtInRect(&title,pt)&&!PtInRect(&meta,pt);
}

static COLORREF detailHeadingColor(void) { return RGB(12,24,38); }
static COLORREF detailPriceColor(void) {
    return darkMode?palette->warning:RGB(124,78,14);
}

static void drawDetailHeading(HDC dc,RECT rc) {
    drawCoverArt(dc,rc.right,fieldPhase);
    int hot=motionValue(&coverHover,motionNow());
    int extra=captionOffset();
    COLORREF ink=RGB(254,254,255),muted=RGB(219,230,242);
    if(extra>=px(43)){
        CoverCorners corners=coverCorners(rc.right,detailOwned,coverSubject);
        RECT zoom=corners.zoom;
        COLORREF bg=blendColor(RGB(15,28,46),RGB(55,73,91),hot);
        rounded(dc,zoom,bg,blendColor(RGB(98,119,139),C_GOLD,hot),15);
        symbol(dc,zoom,0xE740,blendColor(ink,C_GOLD,hot));
        if(detailOwned){
            RECT badge=corners.badge;
            rounded(dc,badge,RGB(13,61,57),RGB(77,156,139),15);
            symbol(dc,boxAt(badge.left+px(6),badge.top,px(18),px(26)),0xE73E,RGB(149,248,212));
            badge.left+=px(19);
            labelLine(dc,badge,smallFont,RGB(181,249,220),L"已拥有",DT_CENTER);
        }
    }
    int drift=mixPosition(px(4),0,easeOut(fieldPhase));
    RECT avatar=captionRect(detailAvatar);
    if(!IsRectEmpty(&detailAvatar)){
        OffsetRect(&avatar,0,drift);
        RECT border=avatar;
        InflateRect(&border,px(2),px(2));
        rounded(dc,border,RGB(12,20,33),personalPage?RGB(135,218,194):RGB(229,194,135),11);
        drawPortrait(dc,detailPortrait,avatar);
    }
    RECT title=captionRect(detailTitle),meta=captionRect(detailMeta);
    OffsetRect(&title,0,drift);OffsetRect(&meta,0,drift);
    HGDIOBJ saved=SelectObject(dc,detailTitleFace);
    RECT shadow=title;
    OffsetRect(&shadow,0,px(1));
    SetTextColor(dc,RGB(5,11,17));
    wrapped(dc,skins[selected].name,shadow,TRUE);
    SetTextColor(dc,ink);
    wrapped(dc,skins[selected].name,title,TRUE);
    SelectObject(dc,smallFont);
    SetTextColor(dc,muted);
    wrapped(dc,detailMetaText,meta,TRUE);
    if(detailOwned&&extra<px(43)){
        int start=min(rc.right-px(34),meta.right+px(6));
        symbol(dc,boxAt(start,meta.top,px(18),meta.bottom-meta.top),0xE73E,RGB(160,236,206));
    }
    SelectObject(dc,saved);
    int bottom=visibleCoverHeight();
    COLORREF accent=personalPage?RGB(118,209,181):C_GOLD;
    gradient(dc,boxAt(0,bottom-px(1),rc.right,px(1)),accent,blendColor(C_SURFACE,accent,12),FALSE);
}

/* Short values align as a single summary row. Long historical prices, long
   rarity descriptions and narrow panes fall back to a fully wrapped layout. */
static int layoutPriceAndTier(HDC dc,int left,int right,int y) {
    formatDetailAmount(skins+selected);
    const wchar_t *price=detailAmount;
    const wchar_t *rarity=skins[selected].cells[FIELD_RARITY];
    int width=right-left;
    int amount=max(px(111),labelWidth(dc,displayFont,price));
    int rarityWidth=max(px(70),labelWidth(dc,heroFont,rarity));
    detailStrip=width>=amount+rarityWidth+px(121)&&!wcspbrk(price,L"\r\n");
    detailPriceFace=detailStrip?displayFont:sectionFont;
    priceBlockTop=y;
    if(detailStrip){
        int first=clamp(MulDiv(width,45,100),amount+px(14),width-rarityWidth-px(106));
        int second=clamp(MulDiv(width,68,100),first+px(86),width-rarityWidth-px(16));
        stripDividers[0]=left+first;stripDividers[1]=left+second;
        int a=placeField(dc,FIELD_PRICE,left,stripDividers[0]-px(9),y+px(4),TRUE);
        int b=placeField(dc,FIELD_TIER,stripDividers[0]+px(18),stripDividers[1]-px(8),y+px(4),TRUE);
        int c=placeField(dc,FIELD_RARITY,stripDividers[1]+px(14),right,y+px(4),TRUE);
        int height=detailFields[FIELD_PRICE].value.bottom-detailFields[FIELD_PRICE].value.top;
        for(int i=FIELD_TIER;i<=FIELD_RARITY;i++){
            RECT *v=&detailFields[i].value;
            OffsetRect(v,0,max(0,(height-(v->bottom-v->top))/2));
        }
        y=max(a,max(b,c))+px(6);
        detailBreaks[0]=detailBreaks[1]=y;
    } else {
        int split=(left+right)/2;
        BOOL line=!wcspbrk(price,L"\r\n")&&width>=labelWidth(dc,sectionFont,price)+px(122);
        y=placeField(dc,FIELD_PRICE,left,right,y,!line);
        detailBreaks[0]=y;
        BOOL stackTier=split-left<px(146)||right-split<px(102)+labelWidth(dc,font,rarity);
        int tierEnd=placeField(dc,FIELD_TIER,left,split-px(10),y,stackTier);
        int rarityEnd=placeField(dc,FIELD_RARITY,split+px(14),right,y,stackTier);
        y=max(tierEnd,rarityEnd);
        detailBreaks[1]=y;
    }
    if(*skins[selected].cells[FIELD_MYTHIC])
        y=placeMythicField(dc,left+px(12),right-px(12),y+px(11))+px(7);
    return y+px(3);
}

static void layoutOverviewActions(HWND h) {
    BOOL visible=showLeaders(),patch=featureTotal>0;
    RECT client;GetClientRect(h,&client);
    BOOL steps=layoutDetailSteps(h,client);
    BOOL review=placeReviewActions(h);
    BOOL interactive=visible||patch||overviewTotal>overviewCounts[6]||steps||review;
    if(!interactive && !(GetWindowLongPtrW(h,GWL_EXSTYLE)&WS_EX_CONTROLPARENT)) return;
    LONG_PTR exStyle=GetWindowLongPtrW(h,GWL_EXSTYLE);
    if(((exStyle&WS_EX_CONTROLPARENT)!=0)!=interactive)
        SetWindowLongPtrW(h,GWL_EXSTYLE,interactive?exStyle|WS_EX_CONTROLPARENT:exStyle&~WS_EX_CONTROLPARENT);
    OverviewLayout p=overviewLayout(client.right,client.bottom);
    Placements moves={0};
    if(visible) for(unsigned i=0;i<leaderCount;i++){
        if(!hLeader[i]) continue;
        RECT tile=leaderTile(p,(int)i);
        place(&moves,hLeader[i],tile.left,tile.top-detailScroll,tile.right-tile.left,tile.bottom-tile.top);
    }
    if(patch) placePatchButtons(p,&moves);
    placeChartActions(p,&moves);
    placeSeriesActions(p,&moves);
    applyPlacements(&moves);
    showSeriesActions();
    for(unsigned i=0;i<ARRAYSIZE(hChart);i++) showControl(hChart[i],chartVisible(i));
    refreshChart();
    for(unsigned i=0;i<ARRAYSIZE(hFeatureStep);i++) showControl(hFeatureStep[i],featurePages()>1);
    for(unsigned i=0;i<ARRAYSIZE(hPatch);i++){
        BOOL show=patch&&i<(unsigned)visibleFeatures();
        showControl(hPatch[i],show);
        if(show) InvalidateRect(hPatch[i],NULL,FALSE);
    }
    for(unsigned i=0;i<ARRAYSIZE(hLeader);i++){
        BOOL show=visible&&i<leaderCount;
        showControl(hLeader[i],show);
        if(show&&hLeader[i]) InvalidateRect(hLeader[i],NULL,FALSE);
    }
}

/* Size the cover after measuring the actual note and price. At common
   laptop heights a two-line note can otherwise cost an entire scrollbar.
   Keep a usable picture above the sticky heading even if scrolling is
   unavoidable. All text remains at the chosen font size. */
static int fitDetailCover(RECT rc,int body,int noteLine) {
    if(!currentSplash||!coverExtra) return 0;
    int room=rc.bottom-detailHeadingHeight-body;
    int floor=min(coverExtra,max(px(57),MulDiv(coverExtra,64,100)));
    int height=min(MulDiv(rc.right,57,100),MulDiv(rc.bottom,49,100));
    int limit=max(coverExtra,min(px(420),height)-detailHeadingHeight);
    /* Reserve two lines when possible. A one-line note then starts at
       exactly the same height as a two-line note in the next selection. */
    RECT note=detailFields[FIELD_NOTE].value;
    int spare=max(0,2*noteLine-(note.bottom-note.top));
    return clamp(room-spare,floor,limit);
}

static void layoutSkinDocument(HDC dc,RECT rc) {
    measureDetailHeading(dc,rc);
    int left=px(18),right=max(left+1,rc.right-px(18));
    int y=layoutPriceAndTier(dc,left,right,0);
    for(int i=FIELD_DATE;i<=FIELD_LIMITED;i++) y=placeField(dc,i,left,right,y,FALSE);
    y=layoutLineActions(dc,left,right,y);
    int noteTop=y+px(8);
    int noteEnd=placeField(dc,FIELD_NOTE,left+px(14),right-px(14),noteTop+px(2),TRUE)+px(4);
    noteEnd=layoutReviewNote(dc,left,right,noteTop,noteEnd);
    detailNote=(RECT){left,noteTop,right,noteEnd};
    int body=noteEnd+px(18);
    coverExtra=fitDetailCover(rc,body,cardLineHeight(dc,font)+px(3));
    int page=rc.bottom-detailHeadingHeight;
    /* Recover up to four pixels above and below each metadata line
       before adding a scrollbar. The heading and price do not move. */
    int tighten=clamp((body+coverExtra-page+5)/6,0,px(4));
    priceBlockTop+=coverExtra;
    for(unsigned i=0;i<ARRAYSIZE(detailBreaks);i++) detailBreaks[i]+=coverExtra;
    for(unsigned i=0;i<ARRAYSIZE(displayFields);i++){
        int field=displayFields[i];
        if(field==FIELD_MYTHIC&&!*skins[selected].cells[field]) continue;
        int dy=coverExtra;
        if(field>=FIELD_DATE&&field<=FIELD_LIMITED) dy-=tighten*(1+2*(field-FIELD_DATE));
        if(field==FIELD_NOTE) dy-=tighten*6;
        FieldLayout *box=&detailFields[field];
        OffsetRect(&box->label,0,dy);
        OffsetRect(&box->value,0,dy);
    }
    if(*skins[selected].cells[FIELD_MYTHIC]) OffsetRect(&mythicSource,0,coverExtra);
    OffsetRect(&detailNote,0,coverExtra-tighten*6);
    offsetReviewLayout(coverExtra-tighten*6);
    detailTotal=body+coverExtra-tighten*6;
    if(detailTotal>page&&detailTotal-page<=px(10)) detailTotal=page;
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
        /* Measure the borderless pane at its full width first. Keeping the
           previous scrollbar in this pass can prevent a row of overview
           cards from expanding back to two columns after a resize. */
        RECT window;
        if(!pass&&(GetWindowLongPtrW(h,GWL_STYLE)&WS_VSCROLL)&&GetWindowRect(h,&window))
            rc.right=window.right-window.left;
        if(selected>=0) layoutSkinDocument(dc,rc);
        else if(overviewTotal>0) detailTotal=minimumOverviewHeight(rc.right,rc.bottom);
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
    layoutOverviewActions(h);
}

static void positionDetail(HWND h,int position) {
    SCROLLINFO info={.cbSize=sizeof(info),.fMask=SIF_POS,.nPos=position};
    int previous=detailScroll;
    detailScroll=SetScrollInfo(h,SB_VERT,&info,TRUE);
    if(detailScroll!=previous){
        layoutOverviewActions(h);
        RECT content;GetClientRect(h,&content);
        if(selected>=0&&min(previous,detailScroll)>=coverExtra) content.top=detailHeadingHeight;
        InvalidateRect(h,&content,FALSE);
    }
}

/* Direct manipulation, selection and focus always take priority over easing. */
static void stopDetailScroll(HWND h) {
    if(scrollingDetail) KillTimer(h,SCROLL_TIMER);
    scrollingDetail=FALSE;
}

static void finishContentMotion(HWND h) {
    finishCoverFade();
    stopFeatureMotion(h);
    stopSeriesMotion(h);
    if(fieldPhase!=MOTION_FULL||overviewPhase!=MOTION_FULL){
        KillTimer(h,CONTENT_TIMER);
        fieldPhase=overviewPhase=MOTION_FULL;
        refreshLeaderImages(-1);
        refreshChart();
        InvalidateRect(h,NULL,FALSE);
    }
}

static void resetDetailMotion(HWND h) {
    stopDetailScroll(h);
    finishContentMotion(h);
    wheelRemainder=0;
}

static void beginContentMotion(HWND h) {
    finishContentMotion(h);
    if(!animateControls||!IsWindowVisible(h)||(selected<0&&!overviewTotal)||GetCapture()==hDivider)
        return;
    beginFeatureMotion(h);
    beginSeriesMotion(h);
    contentStarted=motionNow();
    if(SetTimer(h,CONTENT_TIMER,MOTION_FRAME,NULL)){
        if(selected>=0) fieldPhase=0;
        else { overviewPhase=0;refreshChart();refreshLeaderImages(-1); }
        InvalidateRect(h,NULL,FALSE);
    }
}

static void scrollDetail(HWND h,int position) {
    resetDetailMotion(h);
    positionDetail(h,position);
}

static int scrollTarget(void) {
    return scrollingDetail?scrollMotion.to:detailScroll;
}

static void glideDetail(HWND h,int position,unsigned duration) {
    finishContentMotion(h);
    RECT rc;GetClientRect(h,&rc);
    int page=max(1,rc.bottom-detailHeadingHeight);
    int next=clamp(position,0,max(0,detailTotal-page));
    if(next==scrollTarget()) return;
    if(!animateControls||!duration||!IsWindowVisible(h)||next==detailScroll){
        scrollDetail(h,next);
        return;
    }
    /* Accumulate wheel input against the destination and restart at the
       currently painted position, so fast or reversing input never jumps. */
    scrollMotion=(Motion){motionNow(),detailScroll,next,duration};
    if(!scrollingDetail) scrollingDetail=SetTimer(h,SCROLL_TIMER,MOTION_FRAME,NULL)!=0;
    if(!scrollingDetail) positionDetail(h,next);
}

static void revealReviewAction(int index) {
    if(selected<0||index<0||index>=REVIEW_ACTIONS||measuringDetail) return;
    RECT button=reviewLayout.action[index],client;
    if(IsRectEmpty(&button)||!GetClientRect(hDetail,&client)) return;
    int page=client.bottom-detailHeadingHeight;
    if(button.top<detailScroll) scrollDetail(hDetail,max(0,button.top-px(6)));
    else if(button.bottom>detailScroll+page)
        scrollDetail(hDetail,button.bottom+px(6)-page);
}

static void toggleEvidence(void) {
    if(selected<0) return;
    HWND h=hDetail;
    resetDetailMotion(h);
    reviewOpen=!reviewOpen;
    measureDetail(h);
    RECT rc;GetClientRect(h,&rc);
    if(reviewOpen){
        /* Keep both the toggle and as much of its new evidence visible as
           possible. Do not jump past it when the panel exceeds the page. */
        int page=rc.bottom-detailHeadingHeight;
        int floor=detailNote.bottom+px(12)-page;
        glideDetail(h,min(max(detailScroll,floor),max(0,detailNote.top-px(6))),195);
    } else revealReviewAction(2);
    InvalidateRect(h,NULL,FALSE);
}

static void wheelDetail(HWND h,int delta) {
    UINT lines=3;
    SystemParametersInfoW(SPI_GETWHEELSCROLLLINES,0,&lines,0);
    if(!lines) return;
    RECT rc;GetClientRect(h,&rc);
    int page=max(1,rc.bottom-detailHeadingHeight);
    int amount=lines==WHEEL_PAGESCROLL||lines>100?page:min(px((int)lines*20),page);
    int units=delta*amount+wheelRemainder;
    wheelRemainder=units%WHEEL_DELTA;
    if(units/WHEEL_DELTA) glideDetail(h,scrollTarget()-units/WHEEL_DELTA,128);
}

static void tickDetail(HWND h,UINT_PTR timer) {
    uint64_t now=motionNow();
    if(timer==SCROLL_TIMER&&scrollingDetail){
        if(!animateControls||motionDone(&scrollMotion,now)){
            stopDetailScroll(h);
            positionDetail(h,scrollMotion.to);
        } else positionDetail(h,motionValue(&scrollMotion,now));
    } else if(timer==CONTENT_TIMER){
        BOOL fields=fieldPhase<MOTION_FULL;
        if(!fields&&overviewPhase==MOTION_FULL) return;
        unsigned phase=motionPhase(now-contentStarted,fields?FIELD_MS:OVERVIEW_MS);
        if(!animateControls||phase==MOTION_FULL||!IsWindowVisible(h)){
            finishContentMotion(h);
            return;
        }
        if(fields) fieldPhase=phase;
        else { overviewPhase=phase;refreshChart();refreshLeaderImages(-1); }
        InvalidateRect(h,NULL,FALSE);
    }
}

static void drawFields(HDC dc,RECT bounds) {
    int offset=detailHeadingHeight-detailScroll+mixPosition(px(6),0,easeOut(fieldPhase));
    int saved=SaveDC(dc);
    IntersectClipRect(dc,0,detailHeadingHeight,bounds.right,bounds.bottom);
    OffsetViewportOrgEx(dc,0,offset,NULL);
    int left=px(18),right=bounds.right-px(18);
    if(detailStrip){
        int top=priceBlockTop+px(19),bottom=detailBreaks[0]-px(18);
        for(int i=0;i<2;i++)
            fillColor(dc,boxAt(stripDividers[i],top,1,bottom-top),C_LINE);
    } else {
        fillColor(dc,boxAt(left,detailBreaks[0]-1,right-left,1),C_LINE);
        int mid=(left+right)/2;
        fillColor(dc,(RECT){mid,detailBreaks[0]+px(11),mid+1,detailBreaks[1]-px(11)},C_LINE);
    }
    fillColor(dc,boxAt(left,detailBreaks[1]-1,right-left,1),C_LINE);
    if(*skins[selected].cells[FIELD_MYTHIC]){
        FieldLayout card=detailFields[FIELD_MYTHIC];
        RECT box={left,card.label.top-px(10),right,max(card.value.bottom,mythicSource.bottom)+px(10)};
        COLORREF accent=personalPage?collectionInk():palette->warning;
        rounded(dc,box,blendColor(C_SURFACE,accent,8),blendColor(C_LINE,accent,24),12);
    }
    if(detailNote.top+offset<bounds.bottom) paintEvidence(dc,detailNote);
    for(unsigned i=0;i<ARRAYSIZE(displayFields);i++){
        int field=displayFields[i];
        if(!*skins[selected].cells[field]) continue;
        FieldLayout *box=&detailFields[field];
        int bottom=field==FIELD_MYTHIC?max(box->value.bottom,mythicSource.bottom):box->value.bottom;
        if(bottom<detailScroll||box->label.top+offset>bounds.bottom) continue;
        SelectObject(dc,smallFont);
        SetTextColor(dc,C_MUTED);
        if(field>=FIELD_DATE&&field<=FIELD_LIMITED){
            wchar_t glyph=field==FIELD_DATE?0xE787:field==FIELD_ACCESS?0xE7BF:0xE823;
            int cy=(box->label.top+box->label.bottom)/2;
            symbol(dc,boxAt(left-px(1),cy-px(10),px(18),px(20)),glyph,blendColor(C_MUTED,focusInk(),14));
            SetTextColor(dc,C_MUTED);
        }
        if(field==FIELD_NOTE) SetTextColor(dc,lineInk());
        if(field==FIELD_DATE&&*skins[selected].review.dateBasis==L'国') SetTextColor(dc,collectionInk());
        wrapped(dc,detailFieldName(skins+selected,field),box->label,TRUE);
        const wchar_t *value=field==FIELD_MYTHIC?mythicAmount:field==FIELD_PRICE?detailAmount:skins[selected].cells[field];
        if(field==FIELD_TIER) tierPill(dc,value,box->value,FALSE,C_SURFACE,100);
        else{
            SelectObject(dc,detailValueFont(field));
            COLORREF ink=field==FIELD_PRICE?detailPriceColor():C_TEXT;
            if(field==FIELD_LIMITED&&!wcscmp(value,L"是")) ink=focusInk();
            if(field==FIELD_PRICE&&wcsstr(skins[selected].review.priceBasis,L"待核")) ink=palette->warning;
            SetTextColor(dc,wcsstr(value,L"待核")?palette->warning:ink);
            wrapped(dc,value,box->value,TRUE);
        }
    }
    if(*skins[selected].cells[FIELD_MYTHIC]&&!IsRectEmpty(&mythicSource)){
        SelectObject(dc,smallFont);
        SetTextColor(dc,C_MUTED);
        wrapped(dc,mythicSourceText,mythicSource,TRUE);
    }
    RestoreDC(dc,saved);
    drawDetailPosition(dc);
    drawDetailHeading(dc,bounds);
}
#endif
