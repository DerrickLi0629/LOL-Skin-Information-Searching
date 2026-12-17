#ifndef LOL_PATCH_VIEW_H
#define LOL_PATCH_VIEW_H

/* The focal point is normalized to the source art, independent of window DPI. */
typedef struct { unsigned id; int x,y; } PatchSkin;
static const PatchSkin patchSkins[]={
    {267069,44,31}, {92073,52,30}, {83059,49,42}, {106038,44,25}
};
_Static_assert(ARRAYSIZE(patchSkins)==ARRAYSIZE(hPatch),"Check patch button count");
static int patchIndex[ARRAYSIZE(hPatch)];
static HBITMAP patchBitmaps[ARRAYSIZE(hPatch)];

static void createPatchButtons(void) {
    patchReady=TRUE;
    for(int i=0;i<2;i++){
        hFeatureStep[i]=control(hDetail,L"BUTTON",i?L"下一组皮肤":L"上一组皮肤",
                              WS_TABSTOP|BS_NOTIFY,i?ID_FEATURE_NEXT:ID_FEATURE_PREV,0);
        showControl(hFeatureStep[i],FALSE);
    }
    for(unsigned i=0;i<ARRAYSIZE(hPatch);i++){
        patchIndex[i]=-1;
        for(int row=0;row<SKIN_COUNT;row++){
            if(wcstoul(skins[row].id,NULL,10)==patchSkins[i].id){
                patchIndex[i]=row;
                break;
            }
        }
        const wchar_t *name=patchIndex[i]>=0?skins[patchIndex[i]].name:L"";
        hPatch[i]=control(hDetail,L"BUTTON",name,WS_TABSTOP|BS_NOTIFY,ID_PATCH_SKIN+(int)i,0);
        showControl(hPatch[i],FALSE);
        if(patchIndex[i]<0||!hPatch[i]) patchReady=FALSE;
    }
}

static HBITMAP patchArtwork(unsigned slot) {
    if(slot>=ARRAYSIZE(patchBitmaps)) return NULL;
    if(!patchBitmaps[slot]) patchBitmaps[slot]=decodeSplash(findSplash(patchSkins[slot].id));
    return patchBitmaps[slot];
}

static void freePatchArtwork(void) {
    for(unsigned i=0;i<ARRAYSIZE(hPatch);i++){
        if(patchBitmaps[i]) DeleteObject(patchBitmaps[i]);
        patchBitmaps[i]=NULL;
    }
}

static void updateFeatureTitles(void) {
    for(int i=0;i<visibleFeatures();i++){
        int row=featureAt(i);
        if(row>=0) SetWindowTextW(hPatch[i],skins[row].name);
    }
}

static BOOL featureBanner;

static void placePatchButtons(OverviewLayout p,Placements *moves) {
    int top=p.patchTop+px(46)-detailScroll;
    featureBanner=p.bannerHeight>0;
    for(int i=0;i<visibleFeatures();i++){
        RECT box=featureBounds(p,i);
        place(moves,hPatch[i],box.left,box.top-detailScroll,box.right-box.left,box.bottom-box.top);
    }
    if(featurePages()>1){
        for(int i=0;i<2;i++)
            place(moves,hFeatureStep[i],p.right-px(i?29:63),top-px(38),px(29),px(29));
    }
}

static void drawFeatureStep(const DRAWITEMSTRUCT *item) {
    HDC dc=item->hDC;
    RECT box=item->rcItem;
    ButtonState state=buttonState(item->hwndItem,item->itemState&ODS_SELECTED,FALSE);
    fillColor(dc,box,C_SURFACE);
    COLORREF ink=focusInk();
    rounded(dc,box,blendColor(palette->header,ink,(state.hover+state.press)/11),
            blendColor(C_LINE,ink,state.hover/2),13);
    symbol(dc,box,item->CtlID==ID_FEATURE_NEXT?0xE76C:0xE76B,ink);
    if((item->itemState&ODS_FOCUS)&&!(item->itemState&ODS_NOFOCUSRECT)) focusOutline(dc,box,ink,2);
}

/* In a taller overview the first patch action becomes a wide illustrated
   cover. Its left margin is opaque, so even pale artwork keeps the title
   legible. The crop and typography follow the actual control rectangle. */
static void drawPatchBanner(HDC dc,RECT bounds,SkinCard tile) {
    const Skin *skin=&skins[tile.index];
    int inset=MulDiv(px(2),tile.press,100);
    InflateRect(&bounds,-inset,-inset);
    int w=bounds.right-bounds.left,h=bounds.bottom-bounds.top;
    int x=bounds.left+clamp(w/25,px(20),px(44));
    int y=bounds.top+h/2;
    COLORREF shade=RGB(14,30,53),ice=RGB(175,226,250),gold=RGB(255,216,153);
    int clipped=clipRounded(dc,bounds,19);
    fillColor(dc,bounds,shade);
    RECT art=bounds;
    art.left+=w*19/100;
    int zoom=1000+MulDiv(35,tile.hover,100)+mixPosition(35,0,tile.entry);
    if(tile.image&&artCrop(dc,tile.image,tile.width,tile.height,art,patchSkins[0].x,patchSkins[0].y,zoom)){
        RECT fade=art;
        fade.right=art.left+MulDiv(w,34,100);
        shadeOverlay(dc,fade,shade,255,0,FALSE);
        fade.right=art.left+MulDiv(w,24,100);
        shadeOverlay(dc,fade,shade,245,0,FALSE);
        RECT foot=art;
        foot.top=art.bottom-h/3;
        shadeOverlay(dc,foot,shade,0,131,TRUE);
        if(tile.entry<MOTION_FULL){
            int tint=mixPosition(78,0,tile.entry);
            shadeOverlay(dc,art,shade,tint,tint,TRUE);
        }
    } else {
        gradient(dc,bounds,shade,RGB(33,70,94),FALSE);
        int side=min(px(80),h/2);
        drawPortrait(dc,portraitIndex(skin->id),boxAt(bounds.right-2*side,y-side/2,side,side));
    }
    if(clipped) RestoreDC(dc,clipped);
    int rise=mixPosition(px(6),0,tile.entry)-MulDiv(px(2),tile.hover,100);
    int spread=clamp((h-px(158))/5,0,px(18));
    int cy=y-px(15)+rise;
    int end=bounds.left+MulDiv(w,49,100);
    int top=cy-px(32)-spread;
    gleam(dc,x+px(6),top,px(6),px(8),ice);
    labelLine(dc,(RECT){x+px(19),top-px(12),end,top+px(12)},smallFont,ice,L"冰雪节 2026",DT_LEFT);
    labelLine(dc,(RECT){x,cy-px(21),end,cy+px(21)},titleFont,RGB(255,255,255),skin->name,DT_LEFT);
    int line=cy+px(32)+spread/3;
    RECT tier=boxAt(x,line-px(10),px(29),px(20));
    rounded(dc,tier,RGB(25,63,76),RGB(52,100,110),8);
    labelLine(dc,tier,miniFont,RGB(146,248,235),skin->quality,DT_CENTER);
    lozenge(dc,boxAt(tier.right+px(13),line-px(5),px(7),px(10)),gold);
    labelLine(dc,(RECT){tier.right+px(25),line-px(13),end,line+px(13)},heroFont,gold,skin->price,DT_LEFT);
    int bottom=line+px(35)+spread;
    COLORREF call=blendColor(ice,RGB(255,255,255),tile.hover);
    labelLine(dc,(RECT){x,bottom-px(13),end,bottom+px(13)},boldFont,call,L"查看详情",DT_LEFT);
    symbol(dc,boxAt(x+px(64)+MulDiv(px(4),tile.hover,100),bottom-px(12),px(20),px(24)),0xE72A,call);
    if(skinIsOwned(tile.index)){
        RECT owned=boxAt(bounds.right-px(88),bounds.top+px(13),px(75),px(25));
        rounded(dc,owned,RGB(11,63,57),RGB(94,198,168),12);
        symbol(dc,boxAt(owned.left+px(4),owned.top,px(22),px(25)),0xE73E,RGB(179,255,226));
        owned.left+=px(28);
        labelLine(dc,owned,miniFont,RGB(210,255,237),L"已拥有",DT_LEFT);
    }
    COLORREF border=blendColor(C_LINE,focusInk(),tile.focus?100:tile.hover*8/10);
    outline(dc,bounds,border,19,1);
    if(tile.focus){
        InflateRect(&bounds,-px(2),-px(2));
        outline(dc,bounds,gold,16,px(2));
    }
}

static PageTurn featureTurn;

static void paintPatchCard(const DRAWITEMSTRUCT *item,BOOL still) {
    unsigned slot=item->CtlID-ID_PATCH_SKIN;
    int index=featureAt((int)slot);
    if(index<0) return;
    HDC dc=item->hDC;
    RECT card=item->rcItem;
    ButtonState state=buttonState(item->hwndItem,(item->itemState&ODS_SELECTED)!=0,FALSE);
    unsigned entry=!still&&animateControls&&featureStarted?
                   easeOut(staggeredPhase(motionPhase(motionNow()-featureStarted,FEATURE_TIME),slot*94)):MOTION_FULL;
    SkinCard tile={.index=index,.entry=entry,
        .hover=state.hover,.press=state.press,
        .focus=(item->itemState&ODS_FOCUS)&&!(item->itemState&ODS_NOFOCUSRECT)};
    if(showPatchCards()){
        const PatchSkin *key=&patchSkins[slot];
        const Splash *asset=findSplash(key->id);
        if(asset){
            tile.image=patchArtwork(slot);
            tile.width=asset->width;tile.height=asset->height;
        }
    } else loadCardArt(still?NULL:item->hwndItem,&tile);
    fillColor(dc,card,C_SURFACE);
    if(slot==0&&showPatchCards()&&featureBanner) drawPatchBanner(dc,card,tile);
    else drawSkinCard(dc,card,tile);
}

static void drawPatchCard(const DRAWITEMSTRUCT *item) {
    int slot=(int)item->CtlID-ID_PATCH_SKIN;
    if(slidePageTile(&featureTurn,slot,featureAt(slot),item,featureStarted,FEATURE_TIME,paintPatchCard))
        return;
    paintPatchCard(item,FALSE);
}

static void stopFeatureMotion(HWND pane) {
    endPageTurn(&featureTurn);
    if(featureStarted){
        KillTimer(pane,FEATURE_TIMER);
        featureStarted=0;
        for(int i=0;i<visibleFeatures();i++) InvalidateRect(hPatch[i],NULL,FALSE);
    }
}

static void beginFeatureMotion(HWND pane) {
    if(!featureTotal||!animateControls||!IsWindowVisible(pane)||GetCapture()==hDivider) return;
    featureStarted=motionNow();
    if(!SetTimer(pane,FEATURE_TIMER,MOTION_FRAME,NULL)) featureStarted=0;
}

static void tickFeatures(HWND pane) {
    if(!featureStarted) return;
    if(!animateControls||!IsWindowVisible(pane)||motionNow()-featureStarted>=FEATURE_TIME){
        stopFeatureMotion(pane);return;
    }
    for(int i=0;i<visibleFeatures();i++) InvalidateRect(hPatch[i],NULL,FALSE);
}
#endif
