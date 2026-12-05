#ifndef LOL_SKIN_THEME_H
#define LOL_SKIN_THEME_H
#define C_NAVY (darkMode?RGB(14,19,25):RGB(21,32,49))
#define C_GOLD RGB(203,167,102)
typedef struct {
    COLORREF page,surface,text,muted,line,stripe,header,selected,flash,soft,warning,disabled;
} Palette;

static const Palette lightPalette = {
    RGB(245,246,249),RGB(255,255,255),RGB(31,43,61),RGB(90,104,123),
    RGB(224,229,237),RGB(249,250,252),RGB(243,246,251),RGB(235,241,250),
    RGB(220,232,248),RGB(231,237,245),RGB(133,91,34),RGB(241,243,247)
};
static const Palette darkPalette = {
    RGB(17,22,29),RGB(25,32,41),RGB(236,241,246),RGB(177,192,205),
    RGB(59,73,86),RGB(29,37,47),RGB(33,43,54),RGB(47,65,85),
    RGB(55,75,96),RGB(50,64,78),RGB(246,208,137),RGB(37,46,57)
};
static const Palette *palette=&lightPalette;
#define C_PAGE (palette->page)
#define C_SURFACE (palette->surface)
#define C_TEXT (palette->text)
#define C_MUTED (palette->muted)
#define C_LINE (palette->line)
#define C_STRIPE (palette->stripe)

static COLORREF blendColor(COLORREF start, COLORREF end, unsigned amount);
static void themeCaption(HWND window) {
    DwmSetWindowAttribute(window,DWMWA_USE_IMMERSIVE_DARK_MODE,&darkMode,sizeof(darkMode));
    COLORREF caption=darkMode?C_PAGE:0xFFFFFFFF,ink=darkMode?C_TEXT:0xFFFFFFFF;
    DwmSetWindowAttribute(window,DWMWA_CAPTION_COLOR,&caption,sizeof(caption));
    DwmSetWindowAttribute(window,DWMWA_TEXT_COLOR,&ink,sizeof(ink));
}

static void rounded(HDC dc,RECT r,COLORREF bg,COLORREF stroke,int radius){
 HBRUSH brush=CreateSolidBrush(bg);HPEN pen=CreatePen(PS_SOLID,1,stroke);HGDIOBJ ob=SelectObject(dc,brush),op=SelectObject(dc,pen);
 RoundRect(dc,r.left,r.top,r.right,r.bottom,px(radius),px(radius));SelectObject(dc,op);SelectObject(dc,ob);DeleteObject(pen);DeleteObject(brush);
}
static void fillColor(HDC dc, RECT r, COLORREF color) {
    HBRUSH brush=CreateSolidBrush(color);
    FillRect(dc,&r,brush);
    DeleteObject(brush);
}

static void focusOutline(HDC dc,RECT box,COLORREF ink,int inset) {
    InflateRect(&box,-px(inset),-px(inset));
    HPEN pen=CreatePen(PS_SOLID,max(1,px(1)),ink);
    if(!pen) return;
    HGDIOBJ oldPen=SelectObject(dc,pen),oldBrush=SelectObject(dc,GetStockObject(NULL_BRUSH));
    RoundRect(dc,box.left,box.top,box.right,box.bottom,px(7),px(7));
    SelectObject(dc,oldBrush);SelectObject(dc,oldPen);DeleteObject(pen);
}

static COLORREF focusInk(void) {
    if(personalPage) return darkMode?RGB(151,233,206):RGB(22,105,84);
    return darkMode?RGB(240,211,156):RGB(127,85,26);
}

static void symbol(HDC dc,RECT cell,wchar_t glyph,COLORREF color) {
    HGDIOBJ old=SelectObject(dc,iconFont);
    SetBkMode(dc,TRANSPARENT);
    SetTextColor(dc,color);
    DrawTextW(dc,&glyph,1,&cell,DT_SINGLELINE|DT_VCENTER|DT_CENTER|DT_NOPREFIX);
    SelectObject(dc,old);
}

static void icon(HDC dc,int x,int y,BOOL search,COLORREF color) {
    RECT cell={x-px(2),y-px(2),x+px(18),y+px(18)};
    symbol(dc,cell,search?0xE721:0xE977,color);
}

static void drawEmptyDetail(HDC dc, RECT r, const wchar_t *message) {
    int center=r.right/2, top=r.bottom/4;
    RECT badge={center-px(23),top,center+px(23),top+px(46)};
    rounded(dc,badge,palette->soft,palette->soft,16);
    icon(dc,center-px(8),top+px(14),FALSE,C_MUTED);
    RECT text={px(22),top+px(59),r.right-px(22),r.bottom-px(14)};
    SetTextColor(dc,C_MUTED);
    HGDIOBJ previous=SelectObject(dc,font);
    DrawTextW(dc,message,-1,&text,DT_CENTER|DT_WORDBREAK|DT_EDITCONTROL|DT_NOPREFIX|DT_END_ELLIPSIS);
    SelectObject(dc,previous);
}
static COLORREF collectionInk(void) { return darkMode?RGB(124,217,191):RGB(22,112,91); }
static COLORREF collectionTint(void) { return darkMode?RGB(35,61,56):RGB(229,243,237); }

static COLORREF tierColor(const wchar_t *tier){
 if(darkMode){
  static const COLORREF night[]={RGB(241,160,195),RGB(237,198,126),RGB(190,166,241),
    RGB(115,205,199),RGB(146,186,232),RGB(170,183,196)};
  if(tier[0]==L'T'&&tier[1]>=L'0'&&tier[1]<=L'5'&&!tier[2]) return night[tier[1]-L'0'];
  return palette->warning;
 }
 if(!wcscmp(tier,L"T0"))return RGB(116,54,147);
 if(!wcscmp(tier,L"T1"))return RGB(132,94,29);
 if(!wcscmp(tier,L"T2"))return RGB(120,83,174);
 if(!wcscmp(tier,L"T3"))return RGB(25,106,118);
 if(!wcscmp(tier,L"T4"))return RGB(74,106,144);
 if(!wcscmp(tier,L"T5"))return RGB(92,105,123);
 return RGB(143,94,20);
}
#include "collection_art.h"

static BOOL showLeaders(void) {
    return personalPage && progressPossible==SKIN_COUNT && !overviewName && overviewTotal>0 && leaderCount>0;
}

typedef struct {
    int left,right,chartRight,chartTop,chartBottom,leaderLeft,leaderTop,leaderHeight;
    BOOL sideBySide,leaderRows;
} OverviewLayout;

static OverviewLayout overviewLayout(int width) {
    OverviewLayout p={.left=px(18),.right=width-px(18)};
    p.chartTop=px(12)+(overviewName?px(overviewPortrait>=0?42:28):0)
               +(progressPossible?px(86)+px(10):px(38)+px(10))
               +(overviewHasSnapshot?px(20)+px(9)+px(15):0);
    int rows=0;
    for(int i=0;i<7;i++) rows+=overviewCounts[i]!=0;
    p.chartBottom=p.chartTop+px(10)+px(26)+px(2)+rows*px(29);
    p.sideBySide=showLeaders()&&width>=px(560);
    p.chartRight=p.sideBySide?p.right-px(210):p.right;
    if(showLeaders()){
        p.leaderLeft=p.sideBySide?p.chartRight+px(20):p.left;
        p.leaderTop=p.sideBySide?p.chartTop:p.chartBottom+px(10);
        p.leaderRows=p.sideBySide||width<px(336)||leaderCount<3;
        p.leaderHeight=p.leaderRows?(int)leaderCount*(px(43)+px(5))-px(5):px(99);
    }
    return p;
}

static int minimumOverviewHeight(int width) {
    OverviewLayout p=overviewLayout(width);
    int bottom=p.chartBottom;
    if(p.leaderHeight) bottom=max(bottom,p.leaderTop+px(38)+p.leaderHeight);
    return bottom+px(10);
}

static void drawOverview(HDC dc,RECT bounds) {
    OverviewLayout p=overviewLayout(bounds.right);
    int margin=p.left,right=p.right;
    int y=px(12);
    HGDIOBJ saved=SelectObject(dc,sectionFont);
    if(overviewName){
        RECT title={margin,y,right,y+px(overviewPortrait>=0?42:28)};
        RECT portrait={margin,y+px(1),margin+px(34),y+px(35)};
        if(drawPortrait(dc,overviewPortrait,portrait)) title.left=portrait.right+px(10);
        SetTextColor(dc,C_TEXT);
        DrawTextW(dc,overviewName,-1,&title,DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|DT_NOPREFIX);
        y=title.bottom;
    }
    wchar_t number[40];
    if(progressPossible) y=drawCollectionProgress(dc,margin,right,y);
    else {
        swprintf(number,ARRAYSIZE(number),L"%d",overviewTotal);
        SelectObject(dc,titleFont);
        SIZE numberSize;
        GetTextExtentPoint32W(dc,number,(int)wcslen(number),&numberSize);
        RECT amount={margin,y,right,y+px(38)};
        SetTextColor(dc,C_TEXT);
        DrawTextW(dc,number,-1,&amount,DT_SINGLELINE|DT_VCENTER);
        RECT unit={margin+numberSize.cx+px(8),y+px(5),right,amount.bottom};
        SetTextColor(dc,C_MUTED);
        SelectObject(dc,font);
        DrawTextW(dc,L"款皮肤",-1,&unit,DT_SINGLELINE|DT_VCENTER);
        y=amount.bottom+px(10);
    }
    if(overviewHasSnapshot){
        swprintf(number,ARRAYSIZE(number),L"已拥有 %d / %d",overviewOwned,overviewTotal);
        RECT label={margin,y,right,y+px(20)};
        SelectObject(dc,smallFont);
        DrawTextW(dc,number,-1,&label,DT_SINGLELINE|DT_VCENTER);
        RECT track={margin,label.bottom+px(5),right,label.bottom+px(9)};
        rounded(dc,track,palette->soft,palette->soft,4);
        if(overviewOwned){
            track.right=track.left+max(1,MulDiv(track.right-track.left,overviewOwned,overviewTotal));
            COLORREF green=collectionInk();
            rounded(dc,track,green,green,4);
        }
        y=track.bottom+px(15);
    }
    right=p.chartRight;
    y=p.chartTop;
    fillColor(dc,(RECT){margin,y,right,y+1},C_LINE);
    y+=px(10);
    RECT label={margin,y,right,y+px(26)};
    SelectObject(dc,boldFont);
    SetTextColor(dc,C_TEXT);
    DrawTextW(dc,L"品质分布",-1,&label,DT_SINGLELINE|DT_VCENTER);
    SelectObject(dc,smallFont);
    SetTextColor(dc,C_MUTED);
    DrawTextW(dc,L"款数",-1,&label,DT_SINGLELINE|DT_VCENTER|DT_RIGHT);
    y=label.bottom+px(2);
    int height=px(29);
    for(int i=0;i<7;i++){
        int count=overviewCounts[i];
        if(!count) continue;
        wchar_t tier[]={L'T',(wchar_t)(L'0'+i),0};
        const wchar_t *name=i==6?(personalPage?L"未分级":L"待核实"):tier;
        RECT key={margin,y,margin+px(45),y+height};
        RECT amountCell={right-px(39),y,right,y+height};
        RECT share={amountCell.left-px(57),y,amountCell.left-px(4),y+height};
        RECT track={key.right,y+height/2-px(2),share.left-px(5),y+height/2+px(3)};
        SelectObject(dc,smallFont);
        SetTextColor(dc,C_TEXT);
        DrawTextW(dc,name,-1,&key,DT_SINGLELINE|DT_VCENTER);
        int perMille=MulDiv(count,1000,overviewTotal);
        swprintf(number,ARRAYSIZE(number),L"%d.%d%%",perMille/10,perMille%10);
        SetTextColor(dc,C_MUTED);
        DrawTextW(dc,number,-1,&share,DT_SINGLELINE|DT_VCENTER|DT_RIGHT);
        swprintf(number,ARRAYSIZE(number),L"%d",count);
        SetTextColor(dc,C_TEXT);
        DrawTextW(dc,number,-1,&amountCell,DT_SINGLELINE|DT_VCENTER|DT_RIGHT);
        if(track.right>track.left){
            rounded(dc,track,palette->soft,palette->soft,5);
            track.right=track.left+max(1,MulDiv(track.right-track.left,count,overviewTotal));
            COLORREF ink=tierColor(tier);
            rounded(dc,track,ink,ink,5);
        }
        y+=height;
    }
    if(p.leaderHeight){
        y=p.leaderTop;
        fillColor(dc,(RECT){p.leaderLeft,y,p.right,y+1},C_LINE);
        RECT title={p.leaderLeft,y+px(10),p.right,y+px(36)};
        SelectObject(dc,boldFont);SetTextColor(dc,C_TEXT);
        DrawTextW(dc,L"收藏最多的英雄",-1,&title,DT_SINGLELINE|DT_VCENTER);
    }
    SelectObject(dc,saved);
}
static void tierPill(HDC dc,const wchar_t *tier,RECT cell,BOOL centered){
 HGDIOBJ old=SelectObject(dc,boldFont);SIZE sz={0};GetTextExtentPoint32W(dc,tier,(int)wcslen(tier),&sz);
 COLORREF col=tierColor(tier);
 COLORREF bg=blendColor(C_SURFACE,col,darkMode?14:10);
 int width=clamp(sz.cx+px(20),0,cell.right-cell.left);
 int x=centered?cell.left+(cell.right-cell.left-width)/2:cell.left;
 int y=cell.top+(cell.bottom-cell.top-px(26))/2;
 RECT pill={x,y,x+width,y+px(26)};
 rounded(dc,pill,bg,bg,10);SetTextColor(dc,col);SetBkMode(dc,TRANSPARENT);DrawTextW(dc,tier,-1,&pill,DT_SINGLELINE|DT_CENTER|DT_VCENTER|DT_END_ELLIPSIS|DT_NOPREFIX);SelectObject(dc,old);
}
enum { MOTION_FRAME=16, MOTION_DURATION=140, BUTTON_MOTION_TIMER=1 };

typedef struct {
    ULONGLONG started;
    unsigned from,to;
} Motion;

typedef struct {
    Motion hover,press;
    BOOL tracking;
} ButtonMotion;

static BOOL animateControls;
static int animatedRow=-1, animatedValue;
static ULONGLONG rowStarted;

static unsigned motionValue(const Motion *motion, ULONGLONG now) {
    ULONGLONG elapsed=now-motion->started;
    if(elapsed>=MOTION_DURATION) return motion->to;
    unsigned remaining=MOTION_DURATION-(unsigned)elapsed;
    return (motion->from*remaining*remaining+
            motion->to*(MOTION_DURATION*MOTION_DURATION-remaining*remaining))/
           (MOTION_DURATION*MOTION_DURATION);
}

static void moveMotion(Motion *motion, BOOL on, ULONGLONG now, BOOL press) {
    unsigned target=on?100:0;
    if(motion->to==target) return;
    motion->from=motionValue(motion,now);
    if(press&&on&&motion->from<38) motion->from=38;
    motion->to=target;
    motion->started=now;
}

static COLORREF blendColor(COLORREF start, COLORREF end, unsigned amount) {
    unsigned left=100-amount;
    return RGB((GetRValue(start)*left+GetRValue(end)*amount)/100,
               (GetGValue(start)*left+GetGValue(end)*amount)/100,
               (GetBValue(start)*left+GetBValue(end)*amount)/100);
}

static void motionPreference(void) {
    BOOL enabled=TRUE;
    SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&enabled,0);
    animateControls=enabled;
}

static BOOL cursorInside(HWND button) {
    POINT point;
    RECT rect;
    return GetCursorPos(&point)&&ScreenToClient(button,&point)&&
           GetClientRect(button,&rect)&&PtInRect(&rect,point);
}

static LRESULT CALLBACK buttonSubclass(HWND h,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR data) {
    ButtonMotion *motion=(ButtonMotion *)data;
    switch(msg){
    case WM_NCDESTROY:
        KillTimer(h,BUTTON_MOTION_TIMER);
        RemoveWindowSubclass(h,buttonSubclass,id);
        break;
    case WM_TIMER:
        if(wp==BUTTON_MOTION_TIMER) {
            ULONGLONG now=GetTickCount64();
            if(!animateControls||(now-motion->hover.started>=MOTION_DURATION&&
                                  now-motion->press.started>=MOTION_DURATION))
                KillTimer(h,BUTTON_MOTION_TIMER);
            InvalidateRect(h,NULL,FALSE);
            return 0;
        }
        break;
    case WM_MOUSEMOVE:
        if(!motion->tracking) {
            TRACKMOUSEEVENT leave={sizeof(leave),TME_LEAVE,h,0};
            motion->tracking=TrackMouseEvent(&leave);
        }
        break;
    case WM_MOUSELEAVE:
        motion->tracking=FALSE;
        break;
    }
    LRESULT result=DefSubclassProc(h,msg,wp,lp);
    switch(msg){
    case WM_MOUSEMOVE: case WM_MOUSELEAVE: case WM_LBUTTONDOWN: case WM_LBUTTONUP:
    case WM_KEYDOWN: case WM_KEYUP: case WM_CAPTURECHANGED: case WM_CANCELMODE:
    case WM_ENABLE: case WM_SETFOCUS: case WM_KILLFOCUS: case BM_SETSTATE: {
        if(!IsWindow(h)) break;
        BOOL enabled=IsWindowEnabled(h);
        BOOL hover=enabled&&msg!=WM_MOUSELEAVE&&cursorInside(h);
        BOOL press=enabled&&(SendMessageW(h,BM_GETSTATE,0,0)&BST_PUSHED)!=0;
        BOOL changed=motion->hover.to!=(hover?100u:0u)||motion->press.to!=(press?100u:0u);
        if(changed) {
            ULONGLONG now=GetTickCount64();
            moveMotion(&motion->hover,hover,now,FALSE);
            moveMotion(&motion->press,press,now,TRUE);
            if(animateControls) SetTimer(h,BUTTON_MOTION_TIMER,MOTION_FRAME,NULL);
        }
        if(changed||msg==WM_SETFOCUS||msg==WM_KILLFOCUS||msg==WM_ENABLE)
            InvalidateRect(h,NULL,FALSE);
        break;
    }
    }
    return result;
}

static void selectionFeedback(HWND window) {
    if(!animateControls) return;
    animatedRow=ListView_GetNextItem(hList,-1,LVNI_SELECTED);
    animatedValue=rowValue(animatedRow);
    if(animatedRow<0) return;
    rowStarted=GetTickCount64();
    ListView_RedrawItems(hList,animatedRow,animatedRow);
    SetTimer(window,7,MOTION_FRAME,NULL);
}

static void redrawSelectionFeedback(HWND window) {
    if(animatedRow>=0) ListView_RedrawItems(hList,animatedRow,animatedRow);
    if(!animateControls||GetTickCount64()-rowStarted>=MOTION_DURATION||animatedRow<0) {
        animatedRow=-1;
        KillTimer(window,7);
    }
}

static void drawRailButton(DRAWITEMSTRUCT *di, const wchar_t *text, unsigned hover, unsigned pressed) {
    HDC dc = di->hDC;
    RECT r = di->rcItem;
    BOOL page = di->CtlID == ID_ARCHIVE || di->CtlID == ID_PERSONAL;
    BOOL active = page && (personalPage == (di->CtlID == ID_PERSONAL));
    BOOL disabled = (di->itemState & ODS_DISABLED) != 0;
    HBRUSH background = CreateSolidBrush(C_NAVY);
    FillRect(dc, &r, background);
    DeleteObject(background);
    COLORREF activeFill=di->CtlID==ID_PERSONAL?RGB(35,64,59):RGB(42,63,83);
    COLORREF fill = blendColor(active?activeFill:C_NAVY,
                                active?blendColor(activeFill,RGB(130,155,167),18):RGB(34,46,57),hover);
    fill=blendColor(fill,RGB(61,83,110),pressed);
    if(animateControls) InflateRect(&r,-(px(2)*(int)pressed+50)/100,-(px(2)*(int)pressed+50)/100);
    COLORREF ink = disabled ? RGB(152,166,184) : active ? RGB(244,249,247) : RGB(207,218,226);
    rounded(dc, r, fill, fill, 10);
    if (active) {
        RECT indicator = {r.left + px(4), r.top + px(10), r.left + px(7), r.bottom - px(10)};
        COLORREF marker=di->CtlID==ID_PERSONAL?RGB(127,218,190):C_GOLD;
        rounded(dc, indicator, marker, marker, 3);
    }
    if(di->CtlID==ID_THEME_OPTIONS){
        symbol(dc,r,0xE96E,ink);
        if((di->itemState&ODS_FOCUS)&&!(di->itemState&ODS_NOFOCUSRECT)){
            focusOutline(dc,r,RGB(219,231,241),3);
        }
        return;
    }
    int x = railIsCollapsed() ? (r.left + r.right) / 2 - px(8) : r.left + px(16);
    int y = (r.top + r.bottom) / 2;
    if(di->CtlID==ID_CLIENT_LINK){
        RECT dot={x+px(4),y-px(4),x+px(12),y+px(4)};
        rounded(dc,dot,clientIndicator,clientIndicator,8);
    } else {
        wchar_t glyph=0xE713;
        switch(di->CtlID){
        case ID_RAIL_TOGGLE: glyph=railIsCollapsed()?0xE700:0xE76B;break;
        case ID_ARCHIVE: glyph=0xE8FD;break;
        case ID_PERSONAL: glyph=0xE8F1;break;
        case ID_APPEARANCE: glyph=darkMode?0xE706:0xE708;break;
        }
        RECT cell={x-px(3),y-px(12),x+px(19),y+px(12)};
        symbol(dc,cell,glyph,ink);
    }
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, ink);
    if (!railIsCollapsed()) {
        HFONT labelFont=di->CtlID==ID_CLIENT_LINK?smallFont:active?boldFont:font;
        HGDIOBJ oldFont = SelectObject(dc,labelFont);
        RECT label = r;
        label.left += px(40);
        label.right -= px(6);
        DrawTextW(dc, text, -1, &label, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
        SelectObject(dc, oldFont);
    }
    if ((di->itemState & ODS_FOCUS) && !(di->itemState & ODS_NOFOCUSRECT)) {
        focusOutline(dc,r,active?(di->CtlID==ID_PERSONAL?RGB(151,233,206):C_GOLD):RGB(219,231,241),3);
    }
}

static void drawButton(DRAWITEMSTRUCT *di){
 HDC dc=di->hDC;RECT r=di->rcItem;wchar_t text[100];GetWindowTextW(di->hwndItem,text,100);
 BOOL disabled=(di->itemState&ODS_DISABLED)!=0;
 unsigned hover=!disabled&&cursorInside(di->hwndItem)?100:0;
 unsigned pressed=!disabled&&(di->itemState&ODS_SELECTED)!=0?100:0;
 DWORD_PTR data;
 if(!disabled&&animateControls&&GetWindowSubclass(di->hwndItem,buttonSubclass,1,&data)){
  const ButtonMotion *motion=(const ButtonMotion *)data;
  ULONGLONG now=GetTickCount64();
  hover=motionValue(&motion->hover,now);
  pressed=motionValue(&motion->press,now);
 }
 if(di->CtlID==ID_ARCHIVE||di->CtlID==ID_PERSONAL||di->CtlID==ID_UPDATE||
    di->CtlID==ID_RAIL_TOGGLE||di->CtlID==ID_CLIENT_LINK||di->CtlID==ID_APPEARANCE||di->CtlID==ID_THEME_OPTIONS){
  drawRailButton(di,text,hover,pressed);
  return;
 }
 COLORREF bg=C_SURFACE,fg=C_TEXT,border=C_LINE;
 if(di->CtlID==ID_SPLASH){
  fg=personalPage?collectionInk():darkMode?palette->warning:RGB(107,74,28);
  bg=blendColor(C_SURFACE,fg,(darkMode?12:8)+hover/10+pressed/10);
  border=blendColor(C_LINE,fg,27);
 }
 else if(di->CtlID==ID_SEARCH_FOCUS||di->CtlID==ID_CLEAR){
  bg=blendColor(C_SURFACE,palette->soft,di->CtlID==ID_SEARCH_FOCUS?40+hover/2:hover);
  border=di->CtlID==ID_SEARCH_FOCUS?C_LINE:bg; fg=C_MUTED;
 }
 else if(di->CtlID==ID_FILTER&&!filtersActive){
  bg=blendColor(C_SURFACE,palette->soft,hover);border=bg;
 }
 else if(di->CtlID==ID_IMPORT){
  fg=darkMode?RGB(12,43,35):RGB(255,255,255);
  bg=darkMode?RGB(140,220,195):RGB(23,111,89);
  bg=blendColor(bg,darkMode?RGB(172,235,215):RGB(18,92,75),hover);
  bg=blendColor(bg,darkMode?RGB(114,194,170):RGB(13,77,63),pressed);border=bg;
 }
 else if(di->CtlID==ID_EMPTY_ACTION&&personalPage&&emptyState==EMPTY_QUERY){
  fg=collectionInk();
  bg=blendColor(C_SURFACE,fg,(darkMode?15:10)+hover/8+pressed/8);
  border=blendColor(C_LINE,fg,35);
 }
 else if(di->CtlID==ID_FILTER&&filtersActive){
  fg=darkMode?palette->warning:RGB(108,72,25);
  bg=blendColor(C_SURFACE,C_GOLD,darkMode?13:21);
  bg=blendColor(bg,C_GOLD,hover/10+pressed/10);
  border=blendColor(C_LINE,C_GOLD,72);
 }
 else {bg=blendColor(bg,palette->soft,hover);bg=blendColor(bg,palette->selected,pressed);border=blendColor(border,palette->soft,hover);}
 if(disabled){bg=palette->disabled;fg=C_MUTED;border=bg;}
 HBRUSH parent=CreateSolidBrush(di->CtlID==ID_CLEAR||di->CtlID==ID_IMPORT||di->CtlID==ID_FILTER||di->CtlID==ID_EMPTY_ACTION||di->CtlID==ID_COLLECTION_OVERVIEW||di->CtlID==ID_RESET_FILTERS||di->CtlID==ID_SEARCH_FOCUS?C_SURFACE:C_PAGE);FillRect(dc,&r,parent);DeleteObject(parent);
 if(animateControls) InflateRect(&r,-(px(2)*(int)pressed+50)/100,-(px(2)*(int)pressed+50)/100);
 r.right--;r.bottom--;rounded(dc,r,bg,border,12);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,fg);HGDIOBJ old=SelectObject(dc,di->CtlID==ID_SEARCH_FOCUS?smallFont:boldFont);
 if(di->CtlID==ID_IMPORT){
  SIZE size;GetTextExtentPoint32W(dc,text,(int)wcslen(text),&size);
  int left=(r.left+r.right-size.cx-px(24))/2;
  RECT glyph={left,r.top,left+px(18),r.bottom};
  symbol(dc,glyph,0xE896,fg);
  RECT label={glyph.right+px(6),r.top,r.right,r.bottom};
  DrawTextW(dc,text,-1,&label,DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX);
 } else if(di->CtlID==ID_CLEAR&&di->rcItem.right-di->rcItem.left<px(48)){
  symbol(dc,r,0xE711,fg);
 } else DrawTextW(dc,di->CtlID==ID_SEARCH_FOCUS?L"Ctrl + F":text,-1,&r,DT_SINGLELINE|DT_CENTER|DT_VCENTER|DT_NOPREFIX);
 if((di->itemState&ODS_FOCUS)&&!(di->itemState&ODS_NOFOCUSRECT)){focusOutline(dc,r,di->CtlID==ID_IMPORT?fg:focusInk(),3);}SelectObject(dc,old);
}
static void drawPopupItem(const DRAWITEMSTRUCT *item) {
    const MSAAMENUINFO *entry=(const MSAAMENUINFO*)item->itemData;
    if(!entry) return;
    HDC dc=item->hDC;RECT cell=item->rcItem;
    fillColor(dc,cell,C_SURFACE);
    if(item->itemState&ODS_SELECTED){
        InflateRect(&cell,-px(3),-px(2));
        rounded(dc,cell,palette->selected,palette->selected,7);
    }
    RECT glyph=item->rcItem;
    glyph.left+=px(9);glyph.right=glyph.left+px(21);
    if(item->itemID==ID_COPY||item->itemID==ID_COPY_ID)
        symbol(dc,glyph,item->itemID==ID_COPY?0xE8C8:0xE943,C_MUTED);
    else if(item->itemState&ODS_CHECKED) symbol(dc,glyph,0xE73E,C_TEXT);
    RECT text=item->rcItem;text.left=glyph.right+px(8);
    HGDIOBJ old=SelectObject(dc,font);
    SetBkMode(dc,TRANSPARENT);SetTextColor(dc,C_TEXT);
    DrawTextW(dc,entry->pszWText,-1,&text,DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX);
    SelectObject(dc,old);
}

static void drawLeaderButton(const DRAWITEMSTRUCT *item) {
    unsigned slot=item->CtlID-ID_HERO_SHORTCUT;
    if(slot>=leaderCount) return;
    HDC dc=item->hDC;
    RECT box=item->rcItem;
    BOOL hot=cursorInside(item->hwndItem),pressed=(item->itemState&ODS_SELECTED)!=0;
    BOOL focus=(item->itemState&ODS_FOCUS)&&!(item->itemState&ODS_NOFOCUSRECT);
    COLORREF bg=pressed?collectionTint():hot?palette->soft:palette->header;
    fillColor(dc,box,C_SURFACE);
    rounded(dc,box,bg,focus?collectionInk():hot?C_MUTED:C_LINE,12);
    BOOL row=box.bottom-box.top<px(60);
    int side=px(row?31:39);
    int x=row?box.left+px(8):(box.left+box.right-side)/2;
    int y=row?(box.top+box.bottom-side)/2:box.top+px(9);
    RECT portrait={x,y,x+side,y+side};
    if(!drawPortrait(dc,leaders[slot].portrait,portrait)) drawCollectionAlbum(dc,portrait);
    RECT name={box.left+px(3),portrait.bottom+px(4),box.right-px(3),portrait.bottom+px(26)};
    if(row) name=(RECT){portrait.right+px(9),box.top,box.right-px(62),box.bottom};
    SetBkMode(dc,TRANSPARENT);SetTextColor(dc,C_TEXT);
    HGDIOBJ old=SelectObject(dc,boldFont);
    DrawTextW(dc,leaders[slot].name,-1,&name,(row?DT_LEFT:DT_CENTER)|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX);
    wchar_t count[20];swprintf(count,ARRAYSIZE(count),L"%d 款",leaders[slot].owned);
    RECT amount={name.left,name.bottom,name.right,name.bottom+px(20)};
    if(row) amount=(RECT){name.right+px(2),box.top,box.right-px(12),box.bottom};
    SelectObject(dc,smallFont);SetTextColor(dc,C_MUTED);
    DrawTextW(dc,count,-1,&amount,(row?DT_RIGHT:DT_CENTER)|DT_SINGLELINE|DT_VCENTER);
    SelectObject(dc,old);
}

static LRESULT CALLBACK profileFrameProc(HWND h,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR user) {
    (void)user;
    if(msg==WM_NCDESTROY) RemoveWindowSubclass(h,profileFrameProc,id);
    LRESULT result=DefSubclassProc(h,msg,wp,lp);
    if(msg==WM_SETFOCUS||msg==WM_KILLFOCUS||msg==CB_SHOWDROPDOWN)
        InvalidateRect(h,NULL,FALSE);
    if(msg==WM_PAINT||msg==WM_PRINTCLIENT){
        HDC dc=msg==WM_PAINT?GetDC(h):(HDC)wp;
        COMBOBOXINFO info={.cbSize=sizeof(info)};
        if(dc&&GetComboBoxInfo(h,&info)){
            RECT bounds;GetClientRect(h,&bounds);
            BOOL open=SendMessageW(h,CB_GETDROPPEDSTATE,0,0)!=0;
            COLORREF border=GetFocus()==h?focusInk():C_LINE;
            fillColor(dc,bounds,C_SURFACE);
            rounded(dc,bounds,open?palette->header:C_SURFACE,border,8);
            RECT label={px(9),0,info.rcButton.left-px(4),bounds.bottom};
            wchar_t name[PROFILE_NAME]={0};
            GetWindowTextW(h,name,ARRAYSIZE(name));
            HGDIOBJ old=SelectObject(dc,font);
            SetBkMode(dc,TRANSPARENT);
            SetTextColor(dc,GetDlgCtrlID(h)==ID_PROFILES&&SendMessageW(h,CB_GETCURSEL,0,0)<=0?C_MUTED:C_TEXT);
            DrawTextW(dc,name,-1,&label,DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|DT_NOPREFIX);
            SelectObject(dc,old);
            symbol(dc,info.rcButton,open?0xE96D:0xE96E,C_MUTED);
        }
        if(msg==WM_PAINT&&dc) ReleaseDC(h,dc);
    }
    return result;
}

static void drawProfileItem(const DRAWITEMSTRUCT *item) {
    RECT rect=item->rcItem;
    HDC dc=item->hDC;
    BOOL highlighted=(item->itemState&ODS_SELECTED)!=0&&(item->itemState&ODS_COMBOBOXEDIT)==0;
    BOOL dropdown=(item->itemState&ODS_COMBOBOXEDIT)==0;
    BOOL current=dropdown&&(LRESULT)item->itemID==SendMessageW(item->hwndItem,CB_GETCURSEL,0,0);
    COLORREF active=item->CtlID==ID_PROFILES?collectionTint():palette->selected;
    fillColor(dc,rect,highlighted?active:C_SURFACE);
    if(item->itemID==(UINT)-1) return;
    HWND combo=item->hwndItem;
    LRESULT length=SendMessageW(combo,CB_GETLBTEXTLEN,item->itemID,0);
    wchar_t name[PROFILE_NAME];
    if(length<0||length>=(LRESULT)ARRAYSIZE(name)||
       SendMessageW(combo,CB_GETLBTEXT,item->itemID,(LPARAM)name)==CB_ERR) return;
    SetBkMode(dc,TRANSPARENT);
    SetTextColor(dc,item->CtlID==ID_PROFILES&&item->itemID==0?C_MUTED:C_TEXT);
    HGDIOBJ old=SelectObject(dc,font);
    rect.left+=px(8);
    rect.right-=px(dropdown?29:5);
    DrawTextW(dc,name,-1,&rect,DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|DT_NOPREFIX);
    SelectObject(dc,old);
    if(current){
        RECT mark=item->rcItem;mark.left=mark.right-px(27);
        symbol(dc,mark,0xE73E,focusInk());
    }
    if(item->itemState&ODS_FOCUS) focusOutline(dc,item->rcItem,focusInk(),1);
}

static UINT catalogColumnFormat(int column, RECT *cell) {
    cell->left+=px(column<2?14:6);
    cell->right-=px(column==3?14:column==2?6:8);
    return column==3?DT_RIGHT:column==2?DT_CENTER:DT_LEFT;
}

static LRESULT CALLBACK headerSubclass(HWND h,UINT m,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR data){
 (void)id;(void)data;
 if(m==HDM_LAYOUT){LRESULT result=DefSubclassProc(h,m,w,l);HDLAYOUT *p=(HDLAYOUT*)l;int old=p->pwpos->cy;p->pwpos->cy=px(36);p->prc->top+=px(36)-old;return result;}
 if(m==WM_ERASEBKGND)return 1;
 if(m==WM_PAINT){
  PAINTSTRUCT ps;HDC dc=BeginPaint(h,&ps);RECT rc;GetClientRect(h,&rc);HBRUSH brush=CreateSolidBrush(palette->header);FillRect(dc,&rc,brush);DeleteObject(brush);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,C_MUTED);HGDIOBJ old=SelectObject(dc,smallFont);
  for(int i=0;i<Header_GetItemCount(h);i++){
   RECT r;
   wchar_t text[100]={0};
   HDITEMW item={.mask=HDI_TEXT,.pszText=text,.cchTextMax=ARRAYSIZE(text)};
   if(!Header_GetItemRect(h,i,&r)||r.right<=r.left||!Header_GetItem(h,i,&item)) continue;
   UINT align=catalogColumnFormat(i,&r);
   DrawTextW(dc,text,-1,&r,align|DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX|DT_END_ELLIPSIS);
  }
  HPEN pen=CreatePen(PS_SOLID,1,C_LINE);HGDIOBJ op=SelectObject(dc,pen);MoveToEx(dc,0,rc.bottom-1,NULL);LineTo(dc,rc.right,rc.bottom-1);SelectObject(dc,op);DeleteObject(pen);SelectObject(dc,old);EndPaint(h,&ps);return 0;
 }
 return DefSubclassProc(h,m,w,l);
}
enum { GROUP_MOTION_TIMER=8, GROUP_DURATION=215, GROUP_OPEN=1000 };

static struct {
    int value,first,last;
    unsigned from,to,frame,duration;
    ULONGLONG started;
} groupMotion={.first=-1};

static unsigned groupOpenness(ULONGLONG now) {
    ULONGLONG elapsed=now-groupMotion.started;
    if(elapsed>=groupMotion.duration) return groupMotion.to;
    unsigned t=(unsigned)elapsed*GROUP_OPEN/groupMotion.duration;
    unsigned eased=t*t*(3*GROUP_OPEN-2*t)/(GROUP_OPEN*GROUP_OPEN);
    return (groupMotion.from*(GROUP_OPEN-eased)+groupMotion.to*eased)/GROUP_OPEN;
}

static unsigned skinReveal(unsigned openness, int distance) {
    unsigned delay=(distance>8?8:distance-1)*37;
    return openness<=delay?0:(openness-delay)*GROUP_OPEN/(GROUP_OPEN-delay);
}

static void drawSearchLabel(HDC dc,RECT rect,const wchar_t *text,int length) {
    const UINT flags=DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|DT_NOPREFIX;
    DrawTextW(dc,text,length,&rect,flags);
    unsigned char marks[MAX_MATCH_LABEL]={0};
    if(!labelMatchSpans(text,length,&displayedQuery,marks)) return;
    int extents[MAX_MATCH_LABEL];
    SIZE size;
    if(!GetTextExtentExPointW(dc,text,length,INT_MAX,NULL,extents,&size)) return;
    int lastPixel=rect.right;
    if(size.cx>rect.right-rect.left){
        SIZE dots;
        GetTextExtentPoint32W(dc,L"...",3,&dots);
        lastPixel-=dots.cx;
    }
    int y=(rect.top+rect.bottom-size.cy)/2;
    for(int start=0;start<length;){
        if(!marks[start]){start++;continue;}
        int end=start+1;
        while(end<length&&marks[end]) end++;
        int x=rect.left+(start?extents[start-1]:0);
        if(x>=lastPixel) break;
        RECT hit={x,y,min(lastPixel,rect.left+extents[end-1]),y+size.cy};
        int saved=SaveDC(dc);
        IntersectClipRect(dc,hit.left,hit.top,hit.right,hit.bottom);
        fillColor(dc,hit,darkMode?RGB(83,68,43):RGB(255,237,194));
        SetTextColor(dc,darkMode?RGB(255,228,175):RGB(76,55,20));
        DrawTextW(dc,text,length,&rect,flags);
        RestoreDC(dc,saved);
        start=end;
    }
}

static void drawGroupCell(HDC dc, RECT r, const wchar_t *label, int row,int value) {
    r.left+=px(14);
    r.right-=px(14);
    const wchar_t *divider=wcsstr(label,L"   ·   ");
    if(!divider) return;
    HGDIOBJ badgeFont=SelectObject(dc,smallFont);
    int owned=0,total=collectionGroupProgress(value,&owned);
    if(total){
        wchar_t ratio[36];swprintf(ratio,ARRAYSIZE(ratio),L"%d / %d",owned,total);
        RECT number={r.right-px(53),r.top,r.right,r.bottom};
        SetBkMode(dc,TRANSPARENT);SetTextColor(dc,owned==total?collectionInk():C_TEXT);
        DrawTextW(dc,ratio,-1,&number,DT_RIGHT|DT_SINGLELINE|DT_VCENTER);
        int cy=(r.top+r.bottom)/2;
        RECT track={number.left-px(76),cy-px(2),number.left-px(6),cy+px(2)};
        rounded(dc,track,palette->soft,palette->soft,4);
        track.right=track.left+max(1,MulDiv(track.right-track.left,owned,total));
        rounded(dc,track,collectionInk(),collectionInk(),4);
        r.right=track.left-px(12);
    } else {
        SIZE badgeSize={0};
        GetTextExtentPoint32W(dc,divider+7,(int)wcslen(divider+7),&badgeSize);
        RECT badge={r.right-badgeSize.cx-px(18),r.top+(r.bottom-r.top-px(22))/2,
                    r.right,r.top+(r.bottom-r.top+px(22))/2};
        rounded(dc,badge,palette->soft,palette->soft,12);
        SetBkMode(dc,TRANSPARENT);
        SetTextColor(dc,C_MUTED);
        DrawTextW(dc,divider+7,-1,&badge,DT_SINGLELINE|DT_VCENTER|DT_CENTER|DT_NOPREFIX);
        r.right=badge.left-px(8);
    }
    SelectObject(dc,badgeFont);
    int x=r.left+px(4), y=(r.top+r.bottom)/2;
    int open=row==groupMotion.first?(int)groupMotion.frame:label[0]==L'▾'?GROUP_OPEN:0;
    POINT arrow[]={
        {x-px(2)-MulDiv(px(2),open,GROUP_OPEN),y-px(4)+MulDiv(px(2),open,GROUP_OPEN)},
        {x+px(2)-MulDiv(px(2),open,GROUP_OPEN),y+MulDiv(px(2),open,GROUP_OPEN)},
        {x-px(2)+MulDiv(px(6),open,GROUP_OPEN),y+px(4)-MulDiv(px(6),open,GROUP_OPEN)}
    };
    HPEN pen=CreatePen(PS_SOLID,px(1),C_MUTED);
    HGDIOBJ oldPen=SelectObject(dc,pen);
    Polyline(dc,arrow,ARRAYSIZE(arrow));
    SelectObject(dc,oldPen);
    DeleteObject(pen);
    r.left+=px(18);
    int side=px(27);
    RECT portrait={r.left,y-side/2,r.left+side,y-side/2+side};
    if(drawPortrait(dc,groupPortrait(value),portrait)) r.left=portrait.right+px(10);
    HGDIOBJ old=SelectObject(dc,boldFont);
    SetBkMode(dc,TRANSPARENT);
    SetTextColor(dc,C_TEXT);
    drawSearchLabel(dc,r,label+3,(int)(divider-label)-3);
    SelectObject(dc,old);
}

static int hotCatalogRow=-1;

static void setCatalogHover(HWND list, int row) {
    if(row==hotCatalogRow) return;
    int previous=hotCatalogRow;
    hotCatalogRow=row;
    if(previous>=0) ListView_RedrawItems(list,previous,previous);
    if(row>=0) ListView_RedrawItems(list,row,row);
}

static LRESULT CALLBACK catalogHoverProc(HWND list, UINT msg, WPARAM wp, LPARAM lp,
                                        UINT_PTR id, DWORD_PTR tracking) {
    if(msg==WM_MOUSEMOVE) {
        if(!tracking) {
            TRACKMOUSEEVENT leave={sizeof(leave),TME_LEAVE,list,0};
            if(TrackMouseEvent(&leave)) SetWindowSubclass(list,catalogHoverProc,id,1);
        }
        LVHITTESTINFO hit={.pt={GET_X_LPARAM(lp),GET_Y_LPARAM(lp)}};
        setCatalogHover(list,ListView_SubItemHitTest(list,&hit));
    } else if(msg==WM_MOUSELEAVE) {
        SetWindowSubclass(list,catalogHoverProc,id,0);
        setCatalogHover(list,-1);
    } else if(msg==WM_MOUSEWHEEL||msg==WM_VSCROLL||msg==WM_HSCROLL||msg==WM_SIZE) {
        setCatalogHover(list,-1);
    } else if(msg==WM_SETFOCUS||msg==WM_KILLFOCUS) {
        int row=ListView_GetNextItem(list,-1,LVNI_SELECTED);
        if(row>=0) ListView_RedrawItems(list,row,row);
    } else if(msg==WM_NCDESTROY) {
        RemoveWindowSubclass(list,catalogHoverProc,id);
    }
    LRESULT result=DefSubclassProc(list,msg,wp,lp);
    if(msg==WM_VSCROLL||msg==WM_MOUSEWHEEL||msg==WM_KEYDOWN||msg==LVM_SCROLL||msg==LVM_ENSUREVISIBLE)
        updateScrollHeading();
    return result;
}

static void catalogNameTip(NMLVGETINFOTIPW *tip) {
    if(!tip->pszText||tip->cchTextMax<=0) return;
    tip->pszText[0]=0;
    if(tip->iItem<0||tip->iSubItem!=0||rowValue(tip->iItem)<0) return;
    wchar_t name[256]={0};
    ListView_GetItemText(hList,tip->iItem,0,name,ARRAYSIZE(name));
    HDC dc=GetDC(hList);
    if(!dc) return;
    HGDIOBJ previous=SelectObject(dc,font);
    SIZE size={0};
    GetTextExtentPoint32W(dc,name,(int)wcslen(name),&size);
    SelectObject(dc,previous);
    ReleaseDC(hList,dc);
    int labelWidth=ListView_GetColumnWidth(hList,0)-px(14)-px(20)-px(8);
    if(showOwnedMarker(rowValue(tip->iItem))||size.cx>labelWidth) lstrcpynW(tip->pszText,name,tip->cchTextMax);
}

static LRESULT drawResult(NMLVCUSTOMDRAW *drawing) {
    DWORD stage=drawing->nmcd.dwDrawStage;
    if(stage==CDDS_PREPAINT) return CDRF_NOTIFYITEMDRAW|CDRF_NOTIFYPOSTPAINT;
    if(stage==CDDS_POSTPAINT){
        RECT last,client;
        int count=ListView_GetItemCount(hList);
        GetClientRect(hList,&client);
        if(count&&ListView_GetItemRect(hList,count-1,&last,LVIR_BOUNDS)&&last.bottom<client.bottom){
            client.top=last.bottom;
            fillColor(drawing->nmcd.hdc,client,C_SURFACE);
        }
        return CDRF_DODEFAULT;
    }
    BOOL group=(int)drawing->nmcd.lItemlParam<0;
    if(stage==CDDS_ITEMPREPAINT&&!group) return CDRF_NOTIFYSUBITEMDRAW;
    if(stage!=CDDS_ITEMPREPAINT&&stage!=(CDDS_ITEMPREPAINT|CDDS_SUBITEM)) return CDRF_DODEFAULT;

    HDC dc=drawing->nmcd.hdc;
    int row=(int)drawing->nmcd.dwItemSpec, col=drawing->iSubItem;
    int value=(int)drawing->nmcd.lItemlParam;
    BOOL chosen=(ListView_GetItemState(hList,row,LVIS_SELECTED)&LVIS_SELECTED)!=0;
    RECT r;
    if(group){
        if(!ListView_GetItemRect(hList,row,&r,LVIR_BOUNDS)) return CDRF_DODEFAULT;
        RECT client; GetClientRect(hList,&client);
        r.left=0; r.right=client.right;
    } else {
        if(!ListView_GetSubItemRect(hList,row,col,LVIR_BOUNDS,&r)) return CDRF_DODEFAULT;
        if(col==0) r.right=r.left+ListView_GetColumnWidth(hList,0);
    }
    COLORREF selection=personalPage?collectionTint():palette->selected;
    COLORREF background=chosen?selection:group?(directoryOnly?C_SURFACE:palette->header):C_SURFACE;
    if(!chosen&&row==hotCatalogRow) background=blendColor(background,selection,66);
    if(chosen&&animateControls&&animatedRow==row&&animatedValue==value) {
        Motion fade={rowStarted,100,0};
        background=blendColor(background,palette->flash,motionValue(&fade,GetTickCount64()));
    }
    unsigned reveal=GROUP_OPEN;
    if(!group&&groupMotion.first>=0&&row>groupMotion.first&&row<=groupMotion.last) {
        reveal=skinReveal(groupMotion.frame,row-groupMotion.first);
        background=blendColor(C_SURFACE,background,reveal/10);
    }
    fillColor(dc,r,background);
    if(reveal==0) return CDRF_SKIPDEFAULT;
    if(group||chosen) {
        RECT line={r.left,r.bottom-1,r.right,r.bottom};
        fillColor(dc,line,directoryOnly?blendColor(C_SURFACE,C_LINE,68):C_LINE);
    }
    if(chosen&&(group||col==0)) {
        RECT mark={r.left,r.top+px(4),r.left+px(3),r.bottom-px(4)};
        COLORREF markColor=personalPage?collectionInk():darkMode?C_GOLD:RGB(143,98,32);
        rounded(dc,mark,markColor,markColor,4);
        if(GetFocus()==hList&&!(SendMessageW(hList,WM_QUERYUISTATE,0,0)&UISF_HIDEFOCUS)) {
            RECT focus={r.left+px(5),r.top+px(3),r.right-px(2),r.bottom-px(3)};
            focusOutline(dc,focus,focusInk(),1);
        }
    }

    wchar_t label[1024]={0};
    if(group) {
        ListView_GetItemText(hList,row,0,label,ARRAYSIZE(label));
        drawGroupCell(dc,r,label,row,value);
        return CDRF_SKIPDEFAULT;
    }
    UINT align=catalogColumnFormat(col,&r);
    ListView_GetItemText(hList,row,col,label,ARRAYSIZE(label));
    if(col==0){
        RECT guide={r.left+px(4),r.top,r.left+px(5),r.bottom};
        fillColor(dc,guide,blendColor(background,C_MUTED,25));
        r.left+=px(20);
    }
    int saved=0;
    if(reveal<GROUP_OPEN) {
        saved=SaveDC(dc);
        if(saved) {
            IntersectClipRect(dc,r.left,r.top,r.right,r.top+MulDiv(r.bottom-r.top,(int)reveal,GROUP_OPEN));
            OffsetRect(&r,0,-MulDiv(px(7),GROUP_OPEN-(int)reveal,GROUP_OPEN));
        }
    }
    if(col==0&&showOwnedMarker(value)){
        RECT badge={r.right-px(21),r.top,r.right,r.bottom};
        COLORREF color=darkMode?RGB(153,222,188):RGB(24,111,75);
        symbol(dc,badge,0xE73E,blendColor(background,color,reveal/10));
        r.right=badge.left-px(4);
        lstrcpynW(label,skins[value].name,ARRAYSIZE(label));
    }
    if(col==2&&label[0]) tierPill(dc,label,r,TRUE);
    else {
        SetBkMode(dc,TRANSPARENT);
        COLORREF ink=wcsstr(label,L"待核实")?palette->warning:col==1&&!chosen?C_MUTED:C_TEXT;
        SetTextColor(dc,blendColor(background,ink,reveal/10));
        HGDIOBJ old=SelectObject(dc,font);
        if(col<2&&reveal==GROUP_OPEN) drawSearchLabel(dc,r,label,(int)wcslen(label));
        else DrawTextW(dc,label,-1,&r,align|DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|DT_NOPREFIX);
        SelectObject(dc,old);
    }
    if(saved) RestoreDC(dc,saved);
    return CDRF_SKIPDEFAULT;
}
static void paintWindow(HWND window){
 PAINTSTRUCT ps;HDC target=BeginPaint(window,&ps);RECT rc;GetClientRect(window,&rc);if(rc.right<=0||rc.bottom<=0){EndPaint(window,&ps);return;}
 HDC dc=CreateCompatibleDC(target);HBITMAP bitmap=CreateCompatibleBitmap(target,rc.right,rc.bottom);HGDIOBJ ob=SelectObject(dc,bitmap);HBRUSH brush=CreateSolidBrush(C_PAGE);FillRect(dc,&rc,brush);DeleteObject(brush);
 RECT rail={0,0,railWidth(),rc.bottom};
 fillColor(dc,rail,C_NAVY);
 RECT divider={px(14),px(62),rail.right-px(14),px(63)};
 fillColor(dc,divider,RGB(48,61,81));
 OffsetRect(&divider,0,rc.bottom-px(214));
 fillColor(dc,divider,RGB(48,61,81));

 PageLayout p=pageLayout(rc);
 RECT searchBox={p.searchLeft,p.searchTop,p.end,p.searchTop+px(48)};
 BOOL searchFocused=GetFocus()==hQuery;
 COLORREF accent=personalPage?collectionInk():darkMode?C_GOLD:RGB(145,101,37);
 if(!showImportWelcome()&&!compactDetail()){
  rounded(dc,searchBox,C_SURFACE,searchFocused?accent:C_LINE,12);
  icon(dc,p.searchLeft+px(14),p.searchTop+px(16),TRUE,searchFocused?accent:C_MUTED);
  RECT filterDivider={p.end-px(116),p.searchTop+px(13),p.end-px(116)+1,p.searchTop+px(35)};
  fillColor(dc,filterDivider,C_LINE);
  if(filtersOpen){
   RECT filters={p.left,p.searchTop+px(56),p.end,p.accountTop-px(8)};
   rounded(dc,filters,C_SURFACE,C_LINE,12);
  }
 }
 if(personalPage&&!showImportWelcome()&&!compactDetail()){
  RECT account={p.left,p.accountTop,p.end,p.accountTop+px(stackedAccount(p.end-p.left)?86:68)};
  rounded(dc,account,C_SURFACE,C_LINE,12);
  RECT tile={p.left+px(14),p.accountTop+px(12),p.left+px(56),p.accountTop+px(54)};
  rounded(dc,tile,collectionTint(),collectionTint(),12);
  drawCollectionAlbum(dc,tile);
  RECT status;GetWindowRect(hClientStatus,&status);MapWindowPoints(NULL,window,(POINT*)&status,2);
  if(status.right>status.left){
   int center=(status.top+status.bottom)/2;
   COLORREF ink=C_MUTED;
   if(collectionTone==STATUS_OK||collectionTone==STATUS_BUSY) ink=collectionInk();
   if(collectionTone==STATUS_WARNING) ink=palette->warning;
   rounded(dc,(RECT){status.left-px(12),center-px(3),status.left-px(6),center+px(3)},ink,ink,6);
  }
 }
 RECT results={p.left,p.top,p.split,p.bottom},detail={p.right,p.top,p.end,p.bottom};
 if(emptyState==RESULTS_AVAILABLE){
  if(!compactDetail()) rounded(dc,results,C_SURFACE,C_LINE,14);
  if(!compactWindow||compactDetail()) rounded(dc,detail,C_SURFACE,C_LINE,14);
 } else {
  RECT panel={p.left,p.top-px(40),p.end,p.bottom};
  rounded(dc,panel,C_SURFACE,C_LINE,14);
  int mid=(panel.left+panel.right)/2;
  int top=emptyBadgeTop(p);
  if(showImportWelcome()){
   RECT album={mid-px(40),top,mid+px(40),top+px(76)};
   drawCollectionAlbum(dc,album);
  }else{
   RECT badge={mid-px(23),top,mid+px(23),top+px(46)};
   rounded(dc,badge,palette->soft,palette->soft,16);
   icon(dc,mid-px(8),top+px(15),emptyState==EMPTY_QUERY||emptyState==EMPTY_FILTER,C_MUTED);
  }
 }
 BitBlt(target,0,0,rc.right,rc.bottom,dc,0,0,SRCCOPY);SelectObject(dc,ob);DeleteObject(bitmap);DeleteDC(dc);EndPaint(window,&ps);
}
#endif
