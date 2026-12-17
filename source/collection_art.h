#ifndef LOL_COLLECTION_ART_H
#define LOL_COLLECTION_ART_H

/* A collection album, drawn at the window's DPI in the current palette. */
static void drawCollectionAlbum(HDC dc,RECT box) {
    int w=box.right-box.left,h=box.bottom-box.top;
    COLORREF ink=collectionInk(),tint=collectionTint();
    RECT back={box.left+w/4,box.top+h/10,box.right-w/9,box.bottom-h/4};
    RECT cover={box.left+w/9,box.top+h/4,box.right-w/4,box.bottom-h/10};
    rounded(dc,back,blendColor(C_SURFACE,ink,13),blendColor(C_SURFACE,ink,55),9);
    rounded(dc,cover,tint,ink,9);
    int cx=(cover.right+cover.left)/2,cy=(cover.top+cover.bottom)/2;
    POINT gem[]={{cx,cy-h/7},{cx+w/10,cy},{cx,cy+h/7},{cx-w/10,cy}};
    HGDIOBJ oldPen=SelectObject(dc,GetStockObject(NULL_PEN));
    HGDIOBJ oldBrush=SelectObject(dc,GetStockObject(DC_BRUSH));
    COLORREF saved=SetDCBrushColor(dc,ink);
    Polygon(dc,gem,ARRAYSIZE(gem));
    SetDCBrushColor(dc,saved);SelectObject(dc,oldBrush);SelectObject(dc,oldPen);
}

/* Supersample the arc only. Text is drawn at native resolution for ClearType. */
static void drawCollectionRing(HDC dc,RECT box,int owned,int possible) {
    int size=box.right-box.left,big=size*3;
    HDC buffer=CreateCompatibleDC(dc);
    HBITMAP bitmap=buffer?CreateCompatibleBitmap(dc,big,big):NULL;
    if(bitmap){
        HGDIOBJ oldBitmap=SelectObject(buffer,bitmap);
        fillColor(buffer,(RECT){0,0,big,big},collectionTint());
        int stroke=max(3,px(5)*3),inset=stroke/2+2;
        int center=big/2,radius=center-inset;
        HPEN track=CreatePen(PS_SOLID,stroke,blendColor(collectionTint(),collectionInk(),14));
        HPEN fill=CreatePen(PS_SOLID,stroke,collectionInk());
        HGDIOBJ oldPen=SelectObject(buffer,track),oldBrush=SelectObject(buffer,GetStockObject(NULL_BRUSH));
        Ellipse(buffer,center-radius,center-radius,center+radius,center+radius);
        unsigned progress=barProgress(0);
        if(owned>0&&progress){
            SelectObject(buffer,fill);
            if(owned==possible&&progress==MOTION_FULL) Ellipse(buffer,center-radius,center-radius,center+radius,center+radius);
            else {
                MoveToEx(buffer,center,center-radius,NULL);
                AngleArc(buffer,center,center,(DWORD)radius,90.f,-360.f*owned/possible*progress/MOTION_FULL);
            }
        }
        int saved=SaveDC(dc);
        SetStretchBltMode(dc,HALFTONE);SetBrushOrgEx(dc,0,0,NULL);
        StretchBlt(dc,box.left,box.top,size,size,buffer,0,0,big,big,SRCCOPY);
        RestoreDC(dc,saved);
        SelectObject(buffer,oldPen);SelectObject(buffer,oldBrush);
        DeleteObject(track);DeleteObject(fill);SelectObject(buffer,oldBitmap);DeleteObject(bitmap);
    }
    if(buffer) DeleteDC(buffer);
    int share=MulDiv(owned,1000,possible);
    wchar_t percent[24];
    if(share%10) swprintf(percent,ARRAYSIZE(percent),L"%d.%d%%",share/10,share%10);
    else swprintf(percent,ARRAYSIZE(percent),L"%d%%",share/10);
    HGDIOBJ old=SelectObject(dc,boldFont);
    SetTextColor(dc,collectionInk());SetBkMode(dc,TRANSPARENT);
    DrawTextW(dc,percent,-1,&box,DT_CENTER|DT_SINGLELINE|DT_VCENTER);
    SelectObject(dc,old);
}

static void drawCollectionProgress(HDC dc,int left,int right,int top) {
    int edge=px(70);
    RECT card={left,top,right,top+px(96)};
    COLORREF tint=collectionTint(),accent=collectionInk();
    rounded(dc,card,tint,blendColor(tint,accent,23),19);
    RECT ring=boxAt(left+px(12),top+px(13),edge,edge);
    drawCollectionRing(dc,ring,progressOwned,progressPossible);
    int x=ring.right+px(13),end=right-px(9),space=end-x;
    wchar_t amount[64],extra[76];
    swprintf(amount,ARRAYSIZE(amount),L"%d / %d 款",progressOwned,progressPossible);
    HFONT valueFont=displayFont;
    if(labelWidth(dc,valueFont,amount)>space) valueFont=sectionFont;
    if(labelWidth(dc,valueFont,amount)>space) valueFont=boldFont;
    if(labelWidth(dc,valueFont,amount)>space) valueFont=smallFont;
    labelLine(dc,(RECT){x,top+px(9),end,top+px(30)},smallFont,accent,L"图鉴收集率",DT_LEFT);
    labelLine(dc,(RECT){x,top+px(30),end,top+px(62)},valueFont,C_TEXT,amount,DT_LEFT);
    if(progressUnlisted)
        swprintf(extra,ARRAYSIZE(extra),L"另有 %d 款暂无档案",progressUnlisted);
    else if(progressOwned==progressPossible) wcscpy(extra,L"已全部收集");
    else swprintf(extra,ARRAYSIZE(extra),L"未收集 %d 款",progressPossible-progressOwned);
    labelLine(dc,(RECT){x,top+px(63),end,top+px(85)},miniFont,C_MUTED,extra,DT_LEFT);
    if(space>px(244)){
        int cx=right-px(51),cy=top+px(47);
        COLORREF dim=blendColor(tint,accent,26);
        ringShape(dc,cx,cy,px(34),px(34),dim,1);
        ringShape(dc,cx,cy,px(25),px(25),dim,1);
        gleam(dc,cx,cy,px(18),px(24),blendColor(tint,accent,60));
        lozenge(dc,boxAt(cx-px(3),cy-px(7),px(6),px(14)),tint);
        gleam(dc,cx+px(22),cy-px(20),px(5),px(7),accent);
        lozenge(dc,boxAt(cx-px(26),cy+px(19),px(6),px(8)),accent);
    }
}
#endif
