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
        if(owned>0){
            SelectObject(buffer,fill);
            if(owned==possible) Ellipse(buffer,center-radius,center-radius,center+radius,center+radius);
            else {
                MoveToEx(buffer,center,center-radius,NULL);
                AngleArc(buffer,center,center,(DWORD)radius,90.f,-360.f*owned/possible);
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

static int drawCollectionProgress(HDC dc,int left,int right,int top) {
    int edge=px(66);
    RECT card={left,top,right,top+px(86)};
    COLORREF tint=collectionTint();
    rounded(dc,card,tint,blendColor(tint,collectionInk(),20),14);
    RECT ring={left+px(10),top+px(10),left+px(10)+edge,top+px(10)+edge};
    drawCollectionRing(dc,ring,progressOwned,progressPossible);
    int x=ring.right+px(14),y=top+px(progressUnlisted?10:18);
    RECT label={x,y,right,y+px(21)};
    HGDIOBJ old=SelectObject(dc,smallFont);
    SetTextColor(dc,C_MUTED);
    DrawTextW(dc,L"图鉴收集率",-1,&label,DT_SINGLELINE|DT_VCENTER);
    wchar_t amount[64];
    swprintf(amount,ARRAYSIZE(amount),L"%d / %d 款",progressOwned,progressPossible);
    RECT value={x,label.bottom,right,label.bottom+px(26)};
    SelectObject(dc,sectionFont);SetTextColor(dc,C_TEXT);
    DrawTextW(dc,amount,-1,&value,DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS);
    if(progressUnlisted){
        swprintf(amount,ARRAYSIZE(amount),L"另有 %d 款暂无档案",progressUnlisted);
        RECT extra={x,value.bottom,right,value.bottom+px(21)};
        SelectObject(dc,smallFont);SetTextColor(dc,C_MUTED);
        DrawTextW(dc,amount,-1,&extra,DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS);
    }
    SelectObject(dc,old);
    return card.bottom+px(10);
}

#endif
