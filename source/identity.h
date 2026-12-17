#ifndef LOL_IDENTITY_H
#define LOL_IDENTITY_H

static void inkPolygon(HDC dc,const POINT *points,int count,COLORREF color) {
    HGDIOBJ savedBrush=SelectObject(dc,GetStockObject(DC_BRUSH));
    HGDIOBJ savedPen=SelectObject(dc,GetStockObject(NULL_PEN));
    COLORREF previous=SetDCBrushColor(dc,color);
    Polygon(dc,points,count);
    SetDCBrushColor(dc,previous);
    SelectObject(dc,savedPen);SelectObject(dc,savedBrush);
}

static void linePath(HDC dc,const POINT *points,int count,COLORREF color,int width) {
    HPEN pen=CreatePen(PS_SOLID,max(1,width),color);
    if(!pen) return;
    HGDIOBJ saved=SelectObject(dc,pen);
    Polyline(dc,points,count);
    SelectObject(dc,saved);DeleteObject(pen);
}

static void ringShape(HDC dc,int x,int y,int rx,int ry,COLORREF ink,int thickness) {
    HPEN pen=CreatePen(PS_SOLID,max(1,thickness),ink);
    if(!pen) return;
    HGDIOBJ op=SelectObject(dc,pen),ob=SelectObject(dc,GetStockObject(NULL_BRUSH));
    Ellipse(dc,x-rx,y-ry,x+rx+1,y+ry+1);
    SelectObject(dc,ob);SelectObject(dc,op);DeleteObject(pen);
}

/* Four tapered rays around a cut stone, in integer device coordinates. */
static void gleam(HDC dc,int x,int y,int rx,int ry,COLORREF ink) {
    int dx=max(1,rx/5),dy=max(1,ry/5);
    POINT ray[]={{x,y-ry},{x+dx,y-dy},{x+rx,y},{x+dx,y+dy},
                 {x,y+ry},{x-dx,y+dy},{x-rx,y},{x-dx,y-dy}};
    inkPolygon(dc,ray,ARRAYSIZE(ray),ink);
}

static void drawCrest(HDC dc,int cx,int cy,int size,COLORREF surface,unsigned hover) {
    /* Supersample only the small emblem. All type remains native ClearType. */
    int dim=144;
    HDC stamp=CreateCompatibleDC(dc);
    if(!stamp) return;
    HBITMAP image=CreateCompatibleBitmap(dc,dim,dim);
    if(!image){DeleteDC(stamp);return;}
    HGDIOBJ old=SelectObject(stamp,image);
    fillColor(stamp,boxAt(0,0,dim,dim),surface);
    COLORREF edge=blendColor(RGB(190,139,70),RGB(255,221,150),hover);
    COLORREF dawn=RGB(255,231,171),sea=RGB(94,211,200);
    ringShape(stamp,72,72,50,50,edge,4);
    ringShape(stamp,72,72,40,40,blendColor(surface,edge,36),2);
    POINT cut[]={{72,0},{98,50},{144,72},{98,93},{72,144},{46,93},{0,72},{46,50}};
    inkPolygon(stamp,cut,ARRAYSIZE(cut),surface);
    POINT north[]={{72,3},{92,52},{136,72},{85,80},{72,141},{54,88},{8,72},{56,58}};
    inkPolygon(stamp,north,ARRAYSIZE(north),edge);
    POINT cap[]={{72,3},{72,72},{8,72},{56,58}};
    inkPolygon(stamp,cap,ARRAYSIZE(cap),dawn);
    POINT lower[]={{72,72},{136,72},{85,80},{72,141}};
    inkPolygon(stamp,lower,ARRAYSIZE(lower),RGB(246,197,107));
    lozenge(stamp,(RECT){49,34,95,110},surface);
    lozenge(stamp,(RECT){60,49,84,95},sea);
    gleam(stamp,115,24,10,14,dawn);
    int saved=SaveDC(dc);
    SetStretchBltMode(dc,HALFTONE);SetBrushOrgEx(dc,0,0,NULL);
    StretchBlt(dc,cx-size/2,cy-size/2,size,size,stamp,0,0,dim,dim,SRCCOPY);
    RestoreDC(dc,saved);
    SelectObject(stamp,old);DeleteObject(image);DeleteDC(stamp);
}

static void drawEditionButton(const DRAWITEMSTRUCT *item,unsigned hover,unsigned press) {
    HDC dc=item->hDC;
    RECT r=item->rcItem;
    BOOL small=railIsCollapsed();
    fillColor(dc,r,C_NAVY);
    int down=MulDiv(px(2),press,100);
    InflateRect(&r,-down,-down);
    int cy=(r.top+r.bottom)/2,cx=small?(r.left+r.right)/2:r.right-px(24);
    COLORREF blue=RGB(141,197,230),tint=RGB(246,210,145);
    COLORREF left=blendColor(C_NAVY,RGB(52,75,104),small?hover/2:33+hover/5);
    COLORREF right=blendColor(C_NAVY,RGB(50,92,113),small?hover/2:38+hover/4);
    int clip=clipRounded(dc,r,18);
    gradient(dc,r,left,right,FALSE);
    if(!small){
        int radius=px(26)+MulDiv(px(3),hover,100);
        COLORREF ink=blendColor(right,blue,25+hover/6);
        ringShape(dc,cx,cy,radius,radius,ink,1);
        ringShape(dc,cx,cy,radius+px(11),radius+px(11),blendColor(right,blue,16),1);
        POINT chord[]={{cx-px(43),cy+px(40)},{cx+px(42),cy-px(40)}};
        linePath(dc,chord,2,ink,1);
        int step=MulDiv(radius,707,1000);
        lozenge(dc,boxAt(cx-step-px(2),cy+step-px(2),px(4),px(4)),blue);
        lozenge(dc,boxAt(cx-px(2),cy-radius-px(2),px(4),px(4)),blue);
    }
    int size=px(small?10:13)+MulDiv(px(3),hover,100);
    gleam(dc,cx,cy,size,size*4/3,tint);
    lozenge(dc,boxAt(cx-px(2),cy-px(4),px(4),px(8)),right);
    gleam(dc,cx-px(11),cy-px(12),px(4),px(6),blue);
    if(clip) RestoreDC(dc,clip);
    if(!small){
        outline(dc,r,blendColor(right,blue,20+hover/4),18,1);
        labelLine(dc,(RECT){r.left+px(13),cy-px(27),cx-px(16),cy+px(2)},displayFont,tint,PATCH_LABEL,DT_LEFT);
        labelLine(dc,(RECT){r.left+px(13),cy+px(3),cx-px(14),cy+px(24)},smallFont,
                  RGB(205,225,238),L"查看新皮肤",DT_LEFT);
    }
    if((item->itemState&ODS_FOCUS)&&!(item->itemState&ODS_NOFOCUSRECT)) focusOutline(dc,r,tint,3);
}

static void railMark(HDC dc,int x,int y,BOOL personal,COLORREF ink,COLORREF bg) {
    if(personal){
        RECT back=boxAt(x-px(5),y-px(9),px(12),px(15));
        RECT front=boxAt(x-px(8),y-px(5),px(13),px(15));
        outline(dc,back,ink,4,px(1));
        rounded(dc,front,bg,ink,4);
        lozenge(dc,boxAt(x-px(4),y-px(2),px(5),px(8)),ink);
    } else {
        for(int i=0;i<4;i++){
            int a=x+(i%2?px(1):-px(9)),b=y+(i/2?px(1):-px(9));
            RECT tile=boxAt(a,b,px(8),px(8));
            if(i==1) lozenge(dc,tile,ink);
            else outline(dc,tile,ink,4,px(1));
        }
    }
}

#endif
