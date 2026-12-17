#ifndef LOL_SKIN_THEME_H
#define LOL_SKIN_THEME_H
#define C_NAVY (darkMode?RGB(8,16,28):RGB(18,34,53))
#define C_GOLD RGB(238,199,130)
typedef struct {
    COLORREF page,surface,text,muted,line,stripe,header,selected,flash,soft,warning,disabled;
} Palette;

static const Palette lightPalette = {
    RGB(241,245,249),RGB(255,255,255),RGB(23,40,61),RGB(77,99,124),
    RGB(210,222,234),RGB(248,250,253),RGB(241,246,251),RGB(255,246,226),
    RGB(248,226,183),RGB(226,235,244),RGB(130,80,12),RGB(239,243,247)
};
static const Palette darkPalette = {
    RGB(13,23,36),RGB(21,33,49),RGB(239,245,251),RGB(165,186,207),
    RGB(46,65,87),RGB(24,37,54),RGB(28,44,63),RGB(59,52,43),
    RGB(91,75,51),RGB(46,65,87),RGB(249,208,142),RGB(32,44,60)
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
 if(r.left>=r.right||r.top>=r.bottom) return;
 HGDIOBJ ob=SelectObject(dc,GetStockObject(DC_BRUSH)),op=SelectObject(dc,GetStockObject(DC_PEN));
 COLORREF brush=SetDCBrushColor(dc,bg),pen=SetDCPenColor(dc,stroke);
 RoundRect(dc,r.left,r.top,r.right,r.bottom,px(radius),px(radius));
 SetDCBrushColor(dc,brush);SetDCPenColor(dc,pen);SelectObject(dc,op);SelectObject(dc,ob);
}
static void fillColor(HDC dc, RECT r, COLORREF color) {
    if(r.left>=r.right||r.top>=r.bottom) return;
    COLORREF previous=SetDCBrushColor(dc,color);
    FillRect(dc,&r,(HBRUSH)GetStockObject(DC_BRUSH));
    SetDCBrushColor(dc,previous);
}

#include "drawing.h"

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
static COLORREF collectionInk(void) { return darkMode?RGB(117,224,194):RGB(22,112,91); }
static COLORREF collectionTint(void) { return darkMode?RGB(27,62,61):RGB(229,243,237); }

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
#include "motion.h"
enum { MOTION_FRAME=15, MOTION_DURATION=155, BUTTON_MOTION_TIMER=1 };

static uint64_t motionNow(void) {
    static LARGE_INTEGER frequency;
    LARGE_INTEGER ticks;
    if(!frequency.QuadPart) QueryPerformanceFrequency(&frequency);
    if(!frequency.QuadPart||!QueryPerformanceCounter(&ticks)) return GetTickCount64();
    return (uint64_t)(ticks.QuadPart/frequency.QuadPart)*1000+
           (uint64_t)(ticks.QuadPart%frequency.QuadPart)*1000/(uint64_t)frequency.QuadPart;
}

typedef struct {
    Motion hover,press,check;
    int sampleKey; /* 1 + skin index only while this button shows a preview */
    BOOL tracking;
} ButtonMotion;

static BOOL animateControls;
static int animatedRow=-1, animatedValue;
static ULONGLONG rowStarted;

static void moveMotion(Motion *motion,BOOL on,uint64_t now,BOOL press) {
    int target=on?100:0;
    if(motion->to==target) return;
    retarget(motion,target,now,press&&on?78:MOTION_DURATION);
    if(press&&on&&motion->from<38) motion->from=38;
}

static unsigned overviewPhase=MOTION_FULL;

static unsigned barProgress(unsigned row) {
    if(!animateControls||overviewPhase==MOTION_FULL) return MOTION_FULL;
    return easeOut(staggeredPhase(overviewPhase,row*42));
}

#define PATCH_LABEL L"26.24"
#include "identity.h"
#include "collection_art.h"
#include "overview.h"

static void tierPill(HDC dc,const wchar_t *tier,RECT cell,BOOL centered,COLORREF surface,unsigned opacity){
 HGDIOBJ old=SelectObject(dc,boldFont);SIZE sz={0};GetTextExtentPoint32W(dc,tier,(int)wcslen(tier),&sz);
 COLORREF col=tierColor(tier);
 COLORREF bg=blendColor(surface,blendColor(C_SURFACE,col,darkMode?14:10),opacity);
 col=blendColor(surface,col,opacity);
 int width=clamp(sz.cx+px(20),0,cell.right-cell.left);
 int x=centered?cell.left+(cell.right-cell.left-width)/2:cell.left;
 int y=cell.top+(cell.bottom-cell.top-px(26))/2;
 RECT pill={x,y,x+width,y+px(26)};
 rounded(dc,pill,bg,bg,10);SetTextColor(dc,col);SetBkMode(dc,TRANSPARENT);DrawTextW(dc,tier,-1,&pill,DT_SINGLELINE|DT_CENTER|DT_VCENTER|DT_END_ELLIPSIS|DT_NOPREFIX);SelectObject(dc,old);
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

/* BS_OWNERDRAW normally reports the second press as BN_DOUBLECLICKED.
   Navigation buttons need two ordinary press/release cycles, including
   dragging outside to cancel the second one. */
static LRESULT CALLBACK rapidClickProc(HWND h,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR data) {
    (void)data;
    if(msg==WM_NCDESTROY) RemoveWindowSubclass(h,rapidClickProc,id);
    return DefSubclassProc(h,msg==WM_LBUTTONDBLCLK?WM_LBUTTONDOWN:msg,wp,lp);
}

static void enableRapidClicks(HWND button) {
    if(button) SetWindowSubclass(button,rapidClickProc,1,0);
}

static LRESULT CALLBACK buttonSubclass(HWND h,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR data) {
    ButtonMotion *motion=(ButtonMotion *)data;
    switch(msg){
    case WM_ERASEBKGND: return 1; /* Owner drawing covers the entire button. */
    case WM_SHOWWINDOW:
        if(!wp){
            KillTimer(h,BUTTON_MOTION_TIMER);
            motion->hover=motion->press=(Motion){0};
            motion->check.duration=0;
            motion->sampleKey=0;
            motion->tracking=FALSE;
        }
        break;
    case WM_NCDESTROY:
        KillTimer(h,BUTTON_MOTION_TIMER);
        RemoveWindowSubclass(h,buttonSubclass,id);
        break;
    case WM_TIMER:
        if(wp==BUTTON_MOTION_TIMER) {
            ULONGLONG now=motionNow();
            if(!animateControls||(motionDone(&motion->hover,now)&&motionDone(&motion->press,now)&&motionDone(&motion->check,now)))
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
    case BM_SETCHECK:{
        int target=wp==BST_CHECKED?100:0;
        if(motion->check.to!=target){
            BOOL run=animateControls&&IsWindowVisible(h);
            retarget(&motion->check,target,motionNow(),run?150:0);
            if(run&&!SetTimer(h,BUTTON_MOTION_TIMER,MOTION_FRAME,NULL)) motion->check.duration=0;
            InvalidateRect(h,NULL,FALSE);
        }
        break;
    }
    case WM_MOUSEMOVE: case WM_MOUSELEAVE: case WM_LBUTTONDOWN: case WM_LBUTTONUP:
    case WM_KEYDOWN: case WM_KEYUP: case WM_CAPTURECHANGED: case WM_CANCELMODE:
    case WM_ENABLE: case WM_SETFOCUS: case WM_KILLFOCUS: case BM_SETSTATE: {
        if(!IsWindow(h)) break;
        BOOL enabled=IsWindowEnabled(h);
        BOOL hover=enabled&&msg!=WM_MOUSELEAVE&&cursorInside(h);
        BOOL press=enabled&&(SendMessageW(h,BM_GETSTATE,0,0)&BST_PUSHED)!=0;
        BOOL changed=motion->hover.to!=(hover?100:0)||motion->press.to!=(press?100:0);
        if(changed) {
            ULONGLONG now=motionNow();
            moveMotion(&motion->hover,hover,now,FALSE);
            moveMotion(&motion->press,press,now,TRUE);
            if(!animateControls||!SetTimer(h,BUTTON_MOTION_TIMER,MOTION_FRAME,NULL))
                motion->hover.duration=motion->press.duration=0;
        }
        if(changed||msg==WM_SETFOCUS||msg==WM_KILLFOCUS||msg==WM_ENABLE)
            InvalidateRect(h,NULL,FALSE);
        break;
    }
    }
    return result;
}

typedef struct { unsigned hover,press,check; } ButtonState;

static ButtonState buttonState(HWND h,BOOL pressed,BOOL checked) {
    DWORD_PTR data;
    if(!IsWindowEnabled(h)) return (ButtonState){0,0,checked?100u:0u};
    if(animateControls&&GetWindowSubclass(h,buttonSubclass,1,&data)){
        const ButtonMotion *motion=(const ButtonMotion *)data;
        uint64_t now=motionNow();
        return (ButtonState){motionValue(&motion->hover,now),motionValue(&motion->press,now),
                             motionValue(&motion->check,now)};
    }
    return (ButtonState){cursorInside(h)?100u:0u,pressed?100u:0u,checked?100u:0u};
}

enum { NAV_TIMER=12, FILTER_TIMER=13, SEARCH_TIMER=15 };
static Motion navigation,filterArrow,searchFocus;

static Motion *controlMotion(UINT_PTR id) {
    if(id==SEARCH_TIMER) return &searchFocus;
    return id==NAV_TIMER?&navigation:&filterArrow;
}

static void tickNavigation(HWND window,UINT_PTR id) {
    Motion *track=controlMotion(id);
    if(!animateControls||motionDone(track,motionNow())){
        track->duration=0;
        KillTimer(window,id);
    }
    if(id==NAV_TIMER){
        InvalidateRect(hArchive,NULL,FALSE);
        InvalidateRect(hPersonal,NULL,FALSE);
    } else if(id==SEARCH_TIMER){
        if(!showImportWelcome()&&!compactDetail()){
            RECT client;GetClientRect(window,&client);
            PageLayout page=pageLayout(client);
            RECT search={page.searchLeft,page.searchTop,page.end,page.searchTop+px(48)};
            InflateRect(&search,px(3),px(3));
            InvalidateRect(window,&search,FALSE);
        }
    } else InvalidateRect(hFilter,NULL,FALSE);
}

static void animateToggle(HWND window,UINT_PTR id,BOOL open) {
    Motion *track=controlMotion(id);
    unsigned duration=id==SEARCH_TIMER?135:185;
    retarget(track,open?100:0,motionNow(),animateControls?duration:0);
    if(track->duration&&!SetTimer(window,id,MOTION_FRAME,NULL)) track->duration=0;
    tickNavigation(window,id);
}

static void selectionFeedback(HWND window) {
    if(!animateControls) return;
    animatedRow=ListView_GetNextItem(hList,-1,LVNI_SELECTED);
    animatedValue=rowValue(animatedRow);
    if(animatedRow<0) return;
    rowStarted=motionNow();
    ListView_RedrawItems(hList,animatedRow,animatedRow);
    SetTimer(window,7,MOTION_FRAME,NULL);
}

static void redrawSelectionFeedback(HWND window) {
    if(animatedRow>=0) ListView_RedrawItems(hList,animatedRow,animatedRow);
    if(!animateControls||motionNow()-rowStarted>=MOTION_DURATION||animatedRow<0) {
        animatedRow=-1;
        KillTimer(window,7);
    }
}

static void drawRailButton(const DRAWITEMSTRUCT *di,const wchar_t *text,unsigned hover,unsigned pressed) {
    HDC dc=di->hDC;
    RECT r=di->rcItem;
    int id=di->CtlID;
    if(id==ID_PATCH_FEED){drawEditionButton(di,hover,pressed);return;}
    BOOL page=id==ID_ARCHIVE||id==ID_PERSONAL;
    BOOL active=page&&(personalPage==(id==ID_PERSONAL));
    BOOL disabled=(di->itemState&ODS_DISABLED)!=0;
    BOOL compact=railIsCollapsed();
    COLORREF accent=id==ID_PERSONAL?RGB(134,235,208):RGB(250,215,152);
    COLORREF shadow=id==ID_PERSONAL?RGB(18,64,62):RGB(61,49,34);
    int nav=animateControls?motionValue(&navigation,motionNow()):(personalPage?100:0);
    int weight=page?(id==ID_PERSONAL?nav:100-nav):0;
    COLORREF idle=blendColor(C_NAVY,shadow,weight);
    COLORREF fill=blendColor(idle,blendColor(idle,RGB(120,162,195),16),hover);
    fill=blendColor(fill,RGB(53,73,94),pressed*3/4);
    COLORREF ink=disabled?RGB(157,176,192):
                 blendColor((page||id==ID_LINE_INDEX)?RGB(209,224,241):RGB(185,206,226),accent,weight);
    if(!disabled) ink=blendColor(ink,RGB(251,253,255),hover/2);
    fillColor(dc,r,C_NAVY);
    int push=animateControls?MulDiv(px(2),pressed,100):0;
    InflateRect(&r,-push,-push);
    int y=(r.top+r.bottom)/2;
    int x=compact?(r.left+r.right)/2:r.left+px(24);
    if(page&&weight){
        COLORREF end=blendColor(fill,C_NAVY,weight*4/10);
        gradientPanel(dc,r,fill,end,18);
        outline(dc,r,blendColor(fill,accent,20*weight/100),18,1);
        int center=y+(id==ID_PERSONAL?-1:1)*MulDiv(px(14),100-weight,100);
        int half=max(1,MulDiv(px(9),weight,100));
        RECT indicator=boxAt(r.left+px(1),center-half,px(3),half*2);
        COLORREF mark=blendColor(fill,accent,weight);
        rounded(dc,indicator,mark,mark,4);
    } else if(hover||pressed) rounded(dc,r,fill,fill,16);
    if(id==ID_RAIL_TOGGLE){
        if(!compact){
            labelLine(dc,(RECT){r.left+px(4),y-px(21),r.right-px(26),y+px(3)},
                      heroFont,RGB(245,246,249),L"皮肤档案",DT_LEFT);
            labelLine(dc,(RECT){r.left+px(5),y+px(1),r.right-px(24),y+px(20)},
                      miniFont,RGB(162,186,210),L"图鉴  v" APP_VERSION_W,DT_LEFT);
        }
        RECT menu=compact?r:(RECT){r.right-px(28),r.top,r.right,r.bottom};
        symbol(dc,menu,0xE700,blendColor(RGB(157,183,209),ink,hover));
    } else if(id==ID_THEME_OPTIONS){
        symbol(dc,r,0xE96E,ink);
    } else {
        if(id==ID_CLIENT_LINK){
            COLORREF halo=blendColor(fill,clientIndicator,20);
            rounded(dc,boxAt(x-px(7),y-px(7),px(14),px(14)),halo,halo,14);
            rounded(dc,boxAt(x-px(4),y-px(4),px(8),px(8)),clientIndicator,clientIndicator,8);
        } else if(page) {
            railMark(dc,x,y,id==ID_PERSONAL,ink,fill);
        } else {
            wchar_t glyph=id==ID_LINE_INDEX?0xE8F1:id==ID_SHORTCUTS?0xE765:id==ID_APPEARANCE?(darkMode?0xE706:0xE708):0xE713;
            symbol(dc,boxAt(x-px(12),y-px(12),px(24),px(24)),glyph,ink);
        }
        if(!compact){
            RECT label={r.left+px(43),r.top,r.right-px(5),r.bottom};
            HFONT face=id==ID_CLIENT_LINK?smallFont:active?heroFont:font;
            if(id==ID_SHORTCUTS){
                RECT key=boxAt(r.right-px(37),y-px(10),px(28),px(20));
                rounded(dc,key,blendColor(fill,ink,7),blendColor(fill,ink,21),8);
                labelLine(dc,key,miniFont,ink,L"F1",DT_CENTER);
                label.right=key.left-px(4);
            }
            if(id==ID_UPDATE&&!wcscmp(text,L"有新版本")){
                ink=accent;
                lozenge(dc,boxAt(r.right-px(24),y-px(4),px(7),px(9)),accent);
            }
            labelLine(dc,label,face,ink,text,DT_LEFT);
        }
    }
    if((di->itemState&ODS_FOCUS)&&!(di->itemState&ODS_NOFOCUSRECT))
        focusOutline(dc,r,active?accent:RGB(216,228,243),3);
}

static void drawButton(const DRAWITEMSTRUCT *di){
 HDC dc=di->hDC;RECT r=di->rcItem;wchar_t text[100];GetWindowTextW(di->hwndItem,text,100);
 BOOL disabled=(di->itemState&ODS_DISABLED)!=0;
 ButtonState state=buttonState(di->hwndItem,(di->itemState&ODS_SELECTED)!=0,FALSE);
 unsigned hover=state.hover,pressed=state.press;
 if(di->CtlID==ID_ARCHIVE||di->CtlID==ID_PERSONAL||di->CtlID==ID_LINE_INDEX||di->CtlID==ID_PATCH_FEED||di->CtlID==ID_UPDATE||
    di->CtlID==ID_RAIL_TOGGLE||di->CtlID==ID_SHORTCUTS||di->CtlID==ID_CLIENT_LINK||di->CtlID==ID_APPEARANCE||di->CtlID==ID_THEME_OPTIONS){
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
  fg=focusInk();
  bg=blendColor(C_SURFACE,fg,(filtersOpen?13:6)+hover/10+pressed/10);border=bg;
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
  fg=focusInk();
  bg=blendColor(C_SURFACE,fg,(darkMode?18:10)+hover/10+pressed/10);
  border=blendColor(C_LINE,fg,58);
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
 } else if(di->CtlID==ID_FILTER){
  SIZE size={0};GetTextExtentPoint32W(dc,text,(int)wcslen(text),&size);
  int arrow=animateControls?motionValue(&filterArrow,motionNow()):(filtersOpen?100:0);
  int cx=(r.left+r.right+size.cx)/2+px(4),cy=(r.top+r.bottom)/2;
  int dy=MulDiv(px(2),100-2*arrow,100);
  POINT points[]={{cx-px(4),cy-dy},{cx,cy+dy},{cx+px(4),cy-dy}};
  HPEN pen=CreatePen(PS_SOLID,max(1,px(1)),fg);
  HGDIOBJ previous=SelectObject(dc,pen);
  Polyline(dc,points,ARRAYSIZE(points));
  SelectObject(dc,previous);DeleteObject(pen);
  RECT label=r;label.right-=px(16);
  DrawTextW(dc,text,-1,&label,DT_SINGLELINE|DT_CENTER|DT_VCENTER|DT_NOPREFIX);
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

static LRESULT CALLBACK profileFrameProc(HWND h,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR user) {
    (void)user;
    if(msg==WM_NCDESTROY) RemoveWindowSubclass(h,profileFrameProc,id);
    LRESULT result=msg==WM_PRINTCLIENT?0:DefSubclassProc(h,msg,wp,lp);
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

#include "list_text.h"

static UINT catalogColumnFormat(int column, RECT *cell) {
    if(column==3&&cell->right-cell->left<px(112)){
        cell->left+=px(3);
        cell->right-=px(10);
        return DT_RIGHT;
    }
    cell->left+=px(column<2?14:6);
    cell->right-=px(column==3?14:column==2?6:column==0?4:8);
    return column==3?DT_RIGHT:column==2?DT_CENTER:DT_LEFT;
}

static int titleColumn(int width) {
    int threshold=px(personalPage?486:428);
    return width<threshold?0:clamp(width*42/100,px(236),px(402));
}

static LRESULT CALLBACK headerSubclass(HWND h,UINT m,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR data){
 (void)id;(void)data;
 if(m==HDM_LAYOUT){LRESULT result=DefSubclassProc(h,m,w,l);HDLAYOUT *p=(HDLAYOUT*)l;int old=p->pwpos->cy;p->pwpos->cy=px(36);p->prc->top+=px(36)-old;return result;}
 if(m==WM_ERASEBKGND)return 1;
 /* A list hit by WM_SETREDRAW may try to expose its header early. */
 if(m==WM_PAINT&&pageChanges){ValidateRect(h,NULL);return 0;}
 if(m==WM_PAINT||m==WM_PRINTCLIENT){
  HDC output=m==WM_PRINTCLIENT?(HDC)w:NULL;
  PAINTSTRUCT ps;HDC dc=startSurface(h,&ps,output);RECT rc;GetClientRect(h,&rc);fillColor(dc,rc,palette->header);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,C_MUTED);HGDIOBJ old=SelectObject(dc,smallFont);
  if(directoryOnly){
   RECT list;GetClientRect(hList,&list);
   int x=titleColumn(list.right);
   if(x) labelLine(dc,(RECT){x,0,list.right-px(144),rc.bottom},smallFont,C_MUTED,L"英雄称号",DT_LEFT);
  }
  for(int i=0;i<Header_GetItemCount(h);i++){
   RECT r;
   wchar_t text[100]={0};
   HDITEMW item={.mask=HDI_TEXT,.pszText=text,.cchTextMax=ARRAYSIZE(text)};
   if(!Header_GetItemRect(h,i,&r)||r.right<=r.left||!Header_GetItem(h,i,&item)) continue;
   if(directoryOnly&&i==3){
    RECT list;GetClientRect(hList,&list);
    r.left=max(0,list.right-px(140));
    r.right=list.right;
   }
   UINT align=catalogColumnFormat(i,&r);
   DrawTextW(dc,text,-1,&r,align|DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX|DT_END_ELLIPSIS);
  }
  HPEN pen=CreatePen(PS_SOLID,1,C_LINE);HGDIOBJ op=SelectObject(dc,pen);MoveToEx(dc,0,rc.bottom-1,NULL);LineTo(dc,rc.right,rc.bottom-1);SelectObject(dc,op);DeleteObject(pen);SelectObject(dc,old);stopSurface(h,&ps,output);return 0;
 }
 return DefSubclassProc(h,m,w,l);
}
enum { GROUP_MOTION_TIMER=8, GROUP_DURATION=205, GROUP_OPEN=MOTION_FULL };

static struct {
    int value,first,last;
    unsigned from,to,frame,duration;
    ULONGLONG started;
} groupMotion={.first=-1};

static unsigned groupOpenness(ULONGLONG now) {
    ULONGLONG elapsed=now-groupMotion.started;
    if(elapsed>=groupMotion.duration) return groupMotion.to;
    unsigned eased=easeInOut(motionPhase(elapsed,groupMotion.duration));
    return (groupMotion.from*(GROUP_OPEN-eased)+groupMotion.to*eased)/GROUP_OPEN;
}

static unsigned skinReveal(unsigned openness, int distance) {
    unsigned delay=(distance>8?8:distance-1)*46;
    return easeOut(staggeredPhase(openness,delay));
}

static void drawMarkedLine(HDC dc,RECT rect,const wchar_t *text,int length,const unsigned char *marks) {
    const UINT flags=DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|DT_NOPREFIX;
    DrawTextW(dc,text,length,&rect,flags);
    if(!marks) return;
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

static void drawSearchLabel(HDC dc,RECT rect,const wchar_t *text,int length) {
    unsigned char marks[MAX_MATCH_LABEL]={0};
    int found=labelMatchSpans(text,length,&displayedQuery,marks);
    drawMarkedLine(dc,rect,text,length,found?marks:NULL);
}

static void drawListText(HDC dc,RECT box,const wchar_t *text,BOOL price,BOOL chosen,BOOL highlight) {
    CardLines lines=listText(dc,text,box.right-box.left,box.bottom-box.top,price,chosen);
    HGDIOBJ saved=SelectObject(dc,lines.face);
    unsigned char marks[MAX_MATCH_LABEL]={0};
    int length=(int)wcslen(text);
    BOOL found=!price&&highlight&&labelMatchSpans(text,length,&displayedQuery,marks);
    BOOL wrap=lines.line[1][0]!=0;
    if(wrap){
        box.top=(box.top+box.bottom)/2-lines.height;
        box.bottom=box.top+lines.height;
    }
    for(int k=0;k<1+wrap;k++){
        const wchar_t *line=lines.line[k];
        int n=(int)wcslen(line);
        if(price) DrawTextW(dc,line,n,&box,DT_RIGHT|DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|DT_NOPREFIX);
        else {
            /* Mark against the whole string so a search term split between
               two lines keeps its highlight on both sides of the break. */
            int start=k?length-n:0;
            drawMarkedLine(dc,box,line,n,found?marks+start:NULL);
        }
        if(wrap) OffsetRect(&box,0,lines.height);
    }
    SelectObject(dc,saved);
}

typedef struct { int left,caption,right; BOOL invalid; } DirectoryBands;

static void groupRule(HDC dc,RECT r) {
    RECT line={r.left+(directoryOnly?px(76):0),r.bottom-1,r.right-(directoryOnly?px(14):0),r.bottom};
    fillColor(dc,line,directoryOnly?blendColor(C_SURFACE,C_LINE,53):C_LINE);
}

static void drawGroupCell(HDC dc,RECT r,const wchar_t *label,int row,int value,DirectoryBands *bands) {
    int end=r.right;
    int column=directoryOnly?titleColumn(r.right):0;
    r.left+=px(14);
    r.right-=px(14);
    const wchar_t *divider=wcsstr(label,L"   ·   ");
    if(!divider){if(bands) bands->invalid=TRUE;return;}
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
        rounded(dc,badge,palette->header,palette->header,12);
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
    int portraitId=groupPortrait(value);
    int side=px(31);
    RECT portrait={r.left,y-side/2,r.left+side,y-side/2+side};
    if(drawPortrait(dc,portraitId,portrait)){
        outline(dc,portrait,blendColor(C_LINE,focusInk(),open?35:8),8,1);
        r.left=portrait.right+px(12);
    }
    HGDIOBJ old=SelectObject(dc,heroFont);
    SetBkMode(dc,TRANSPARENT);
    SetTextColor(dc,C_TEXT);
    int nameLen=(int)(divider-label)-3;
    const wchar_t *subtitle=portraitId>=0?championTitle(portraitHeroIds[portraitId]):L"";
    if(bands&&!*subtitle) bands->invalid=TRUE;
    if(*subtitle){
        SIZE extent={0};
        GetTextExtentPoint32W(dc,label+3,nameLen,&extent);
        int captionX=column?column:r.left+extent.cx+px(15);
        int captionW=labelWidth(dc,smallFont,subtitle);
        if(bands){
            bands->left=max(bands->left,r.left+extent.cx+px(9));
            bands->caption=max(bands->caption,captionW+px(1));
            bands->right=max(bands->right,end-r.right);
        }
        if(captionX+captionW<=r.right&&captionX>=r.left+extent.cx+px(9)){
            SelectObject(dc,smallFont);
            SetTextColor(dc,C_MUTED);
            drawSearchLabel(dc,(RECT){captionX,r.top,r.right,r.bottom},subtitle,(int)wcslen(subtitle));
            SelectObject(dc,heroFont);SetTextColor(dc,C_TEXT);
            r.right=captionX-px(6);
        }
    }
    drawSearchLabel(dc,r,label+3,nameLen);
    SelectObject(dc,old);
}

static void completeGroupMotion(void);
enum { CATALOG_HOVER_TIMER=14 };
static int hotCatalogRow=-1,leavingRow=-1;
static Motion hoverIn,hoverOut;

static void redrawHover(HWND list) {
    if(hotCatalogRow>=0) ListView_RedrawItems(list,hotCatalogRow,hotCatalogRow);
    if(leavingRow>=0) ListView_RedrawItems(list,leavingRow,leavingRow);
}

static void clearCatalogHover(HWND list) {
    KillTimer(GetParent(list),CATALOG_HOVER_TIMER);
    redrawHover(list);
    hotCatalogRow=leavingRow=-1;
    hoverIn=hoverOut=(Motion){0};
}

static void tickCatalogHover(HWND list) {
    uint64_t now=motionNow();
    redrawHover(list);
    if(!animateControls||motionDone(&hoverOut,now)) leavingRow=-1;
    if(leavingRow<0&&(!animateControls||motionDone(&hoverIn,now))){
        hoverIn.duration=0;
        KillTimer(GetParent(list),CATALOG_HOVER_TIMER);
    }
}

static void setCatalogHover(HWND list,int row) {
    if(row==hotCatalogRow) return;
    uint64_t now=motionNow();
    int current=row>=0&&row==leavingRow?motionValue(&hoverOut,now):0;
    int previous=motionValue(&hoverIn,now);
    if(leavingRow>=0) ListView_RedrawItems(list,leavingRow,leavingRow);
    leavingRow=hotCatalogRow;
    hotCatalogRow=row;
    hoverOut=(Motion){now,previous,0,previous?90u:0u};
    hoverIn=(Motion){now,current,row<0?0:100,row<0?0u:115u};
    if(!animateControls||!SetTimer(GetParent(list),CATALOG_HOVER_TIMER,MOTION_FRAME,NULL)){
        hoverOut.duration=hoverIn.duration=0;
    }
    tickCatalogHover(list);
}

#include "list_scroll.h"

static LRESULT CALLBACK catalogHoverProc(HWND list, UINT msg, WPARAM wp, LPARAM lp,
                                        UINT_PTR id, DWORD_PTR tracking) {
    if(groupMotion.first>=0){
        BOOL settle=msg==WM_MOUSEWHEEL||msg==WM_VSCROLL||msg==WM_HSCROLL||msg==WM_CONTEXTMENU;
        if(msg==WM_LBUTTONDOWN){
            RECT current;
            settle=!ListView_GetItemRect(list,groupMotion.first,&current,LVIR_BOUNDS)||
                   GET_Y_LPARAM(lp)<current.top||GET_Y_LPARAM(lp)>=current.bottom;
        }
        if(settle) completeGroupMotion();
    }
    if(pageChanges&&msg==WM_NCPAINT) return 0;
    interceptListWheel(msg,wp,lp);
    if(msg==WM_MOUSEWHEEL&&animateControls&&IsWindowVisible(list)&&
       !listWheel.forwarding&&!(GET_KEYSTATE_WPARAM(wp)&(MK_CONTROL|MK_SHIFT)))
        return animateListWheel(list,wp,lp);
    if(msg==WM_MOUSEMOVE&&!listWheel.active) {
        if(!tracking) {
            TRACKMOUSEEVENT leave={sizeof(leave),TME_LEAVE,list,0};
            if(TrackMouseEvent(&leave)) SetWindowSubclass(list,catalogHoverProc,id,1);
        }
        LVHITTESTINFO hit={.pt={GET_X_LPARAM(lp),GET_Y_LPARAM(lp)}};
        int row=ListView_SubItemHitTest(list,&hit);
        if(groupMotion.first>=0&&row>groupMotion.first) row=-1;
        setCatalogHover(list,row);
    } else if(msg==WM_MOUSELEAVE) {
        SetWindowSubclass(list,catalogHoverProc,id,0);
        setCatalogHover(list,-1);
    } else if(msg==WM_MOUSEWHEEL||msg==WM_VSCROLL||msg==WM_HSCROLL||msg==WM_SIZE||msg==LVM_SCROLL) {
        if(hotCatalogRow>=0||leavingRow>=0) clearCatalogHover(list);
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
    int column=ListView_GetColumnWidth(hList,0);
    RECT title={0,0,column,0};
    catalogColumnFormat(0,&title);
    title=listTitleBox(title,listArtWidth(column));
    if(showOwnedMarker(rowValue(tip->iItem))||size.cx>title.right-title.left) lstrcpynW(tip->pszText,name,tip->cchTextMax);
}

static void drawCatalogCell(HDC dc,RECT r,int row,int col,int value) {
    BOOL group=value<0;
    BOOL chosen=(ListView_GetItemState(hList,row,LVIS_SELECTED)&LVIS_SELECTED)!=0;
    COLORREF selection=personalPage?collectionTint():palette->selected;
    COLORREF background=chosen?selection:group?(directoryOnly?C_SURFACE:palette->header):C_SURFACE;
    if(!chosen&&(row==hotCatalogRow||row==leavingRow)){
        int phase=motionValue(row==hotCatalogRow?&hoverIn:&hoverOut,motionNow());
        background=blendColor(background,personalPage?collectionInk():focusInk(),MulDiv(phase,darkMode?11:8,100));
    }
    if(chosen&&animateControls&&animatedRow==row&&animatedValue==value) {
        Motion fade={rowStarted,100,0,MOTION_DURATION};
        background=blendColor(background,personalPage?blendColor(collectionTint(),collectionInk(),18):palette->flash,motionValue(&fade,motionNow()));
    }
    unsigned reveal=GROUP_OPEN;
    if(!group&&groupMotion.first>=0&&row>groupMotion.first&&row<=groupMotion.last) {
        reveal=skinReveal(groupMotion.frame,row-groupMotion.first);
        background=blendColor(C_SURFACE,background,reveal/10);
    }
    RECT paper=r;
    if(!group&&col==3){
        /* Short lists lose the scrollbar. Extend the row, keeping the price
           aligned with the existing column heading. */
        RECT client;
        GetClientRect(hList,&client);
        paper.right=max(paper.right,client.right);
    }
    fillColor(dc,paper,background);
    if(reveal==0) return;
    if(!group&&!chosen&&col==0) {
        int ax=r.left+px(18);
        COLORREF guide=blendColor(background,C_MUTED,19);
        fillColor(dc,boxAt(ax,(r.top+r.bottom)/2,px(7),1),guide);
    }
    if(group||chosen) groupRule(dc,paper);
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
        drawGroupCell(dc,r,label,row,value,NULL);
        return;
    }
    int columnWidth=r.right-r.left;
    UINT align=catalogColumnFormat(col,&r);
    ListView_GetItemText(hList,row,col,label,ARRAYSIZE(label));
    if(col==0){
        RECT guide={r.left+px(4),r.top,r.left+px(5),r.bottom};
        fillColor(dc,guide,blendColor(background,C_MUTED,25));
    }
    /* The moving boundary clips the group once. Never cut through glyphs
       separately on every line. */
    if(reveal<GROUP_OPEN) OffsetRect(&r,0,-MulDiv(px(3),GROUP_OPEN-(int)reveal,GROUP_OPEN));
    if(col==0){
        if(showOwnedMarker(value)){
            /* Use the tree gutter, so the check does not shorten long names
               or change text wrapping when a collection is imported. */
            RECT badge=boxAt(r.left-px(5),(r.top+r.bottom-px(18))/2,px(18),px(18));
            COLORREF color=collectionInk();
            COLORREF tint=blendColor(background,color,MulDiv(19,reveal,GROUP_OPEN));
            rounded(dc,badge,tint,tint,18);
            symbol(dc,badge,0xE73E,blendColor(background,color,reveal/10));
            lstrcpynW(label,skins[value].name,ARRAYSIZE(label));
        }
        int width=value<SKIN_COUNT?listArtWidth(columnWidth):0;
        if(width){
            RECT image=boxAt(r.left+px(20),(r.top+r.bottom-px(29))/2,width,px(29));
            drawListArtwork(dc,image,value,chosen,reveal,background);
        }
        r=listTitleBox(r,width);
    }
    if(col==2&&label[0]) tierPill(dc,label,r,TRUE,background,reveal/10);
    else {
        SetBkMode(dc,TRANSPARENT);
        COLORREF ink=wcsstr(label,L"待核实")?palette->warning:col==1&&!chosen?C_MUTED:C_TEXT;
        SetTextColor(dc,blendColor(background,ink,reveal/10));
        if(col==0||col==3) drawListText(dc,r,label,col==3,chosen,reveal==GROUP_OPEN);
        else {
            HGDIOBJ old=SelectObject(dc,font);
            if(col==1&&reveal==GROUP_OPEN) drawSearchLabel(dc,r,label,(int)wcslen(label));
            else DrawTextW(dc,label,-1,&r,align|DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|DT_NOPREFIX);
            SelectObject(dc,old);
        }
    }
}

static void drawMovingRows(HDC dc,int first,int edge,int height,int clipTop) {
    RECT client;GetClientRect(hList,&client);
    int saved=SaveDC(dc);
    IntersectClipRect(dc,0,clipTop,client.right,client.bottom);
    fillColor(dc,(RECT){0,clipTop,client.right,client.bottom},C_SURFACE);
    int width[4];
    for(int col=0;col<4;col++) width[col]=ListView_GetColumnWidth(hList,col);
    int count=ListView_GetItemCount(hList);
    int selectedRow=ListView_GetNextItem(hList,-1,LVNI_SELECTED);
    BOOL cache=prepareWheelRows(dc,client.right,height,client.bottom-clipTop);
    int indent=-GetScrollPos(hList,SB_HORZ);
    for(int row=first;row<count&&edge<client.bottom;row++,edge+=height){
        int slot=cache?row%wheelRows.slots:0;
        int y=cache?slot*height:edge;
        if(!cache||wheelRows.row[slot].key!=row+1||row==selectedRow){
            HDC target=cache?wheelRows.dc:dc;
            int value=rowValue(row);
            if(value==INT_MIN) break;
            RECT cell={0,y,client.right,y+height};
            if(value<0) drawCatalogCell(target,cell,row,0,value);
            else {
                cell.left=indent;
                for(int col=0;col<4;col++){
                    cell.right=cell.left+width[col];
                    if(width[col]>0) drawCatalogCell(target,cell,row,col,value);
                    cell.left=cell.right;
                }
            }
            if(cache){
                wheelRows.row[slot].key=row+1;
                wheelRows.row[slot].value=value;
            }
        }
        if(cache) BitBlt(dc,0,edge,client.right,height,wheelRows.dc,0,y,SRCCOPY);
    }
    RestoreDC(dc,saved);
}

/* The native list keeps real item IDs for keyboard access and selection.
   During a reveal, paint the following rows at the moving boundary in the
   list's existing double buffer, without inserting rows on each frame. */
static void drawFollowingRows(HDC dc) {
    if(groupMotion.first<0||groupMotion.frame>=GROUP_OPEN) return;
    RECT hero,client;
    GetClientRect(hList,&client);
    if(!ListView_GetItemRect(hList,groupMotion.first,&hero,LVIR_BOUNDS)||
       hero.bottom>=client.bottom||hero.top<0) return;
    int height=hero.bottom-hero.top;
    int span=min((groupMotion.last-groupMotion.first)*height,client.bottom-hero.bottom);
    if(span<=0) return;
    int edge=hero.bottom+MulDiv(span,(int)groupMotion.frame,GROUP_OPEN);
    if(edge>=client.bottom) return;
    drawMovingRows(dc,groupMotion.last+1,edge,height,edge);
}

#include "directory_resize.h"

static LRESULT drawResult(NMLVCUSTOMDRAW *drawing) {
    DWORD stage=drawing->nmcd.dwDrawStage;
    if(stage==CDDS_PREPAINT){
        planListArtwork();
        if(listWheel.active){
            drawMovingRows(drawing->nmcd.hdc,catalogVisibleTop(),
                           listWheel.header-listWheel.position%listWheel.height,
                           listWheel.height,listWheel.header);
            listWheel.painted=listWheel.position;
            return CDRF_SKIPDEFAULT;
        }
        if(drawResizingDirectory(drawing->nmcd.hdc)) return CDRF_SKIPDEFAULT;
        return CDRF_NOTIFYITEMDRAW|CDRF_NOTIFYPOSTPAINT;
    }
    if(stage==CDDS_POSTPAINT){
        RECT last,client;
        int count=ListView_GetItemCount(hList);
        GetClientRect(hList,&client);
        if(count&&ListView_GetItemRect(hList,count-1,&last,LVIR_BOUNDS)&&last.bottom<client.bottom){
            client.top=last.bottom;
            fillColor(drawing->nmcd.hdc,client,C_SURFACE);
        }
        drawFollowingRows(drawing->nmcd.hdc);
        return CDRF_DODEFAULT;
    }
    BOOL group=(int)drawing->nmcd.lItemlParam<0;
    if(stage==CDDS_ITEMPREPAINT&&!group) return CDRF_NOTIFYSUBITEMDRAW;
    if(stage!=CDDS_ITEMPREPAINT&&stage!=(CDDS_ITEMPREPAINT|CDDS_SUBITEM)) return CDRF_DODEFAULT;

    HDC dc=drawing->nmcd.hdc;
    int row=(int)drawing->nmcd.dwItemSpec, col=drawing->iSubItem;
    int value=(int)drawing->nmcd.lItemlParam;
    RECT r;
    if(group){
        if(!ListView_GetItemRect(hList,row,&r,LVIR_BOUNDS)) return CDRF_DODEFAULT;
        RECT client; GetClientRect(hList,&client);
        r.left=0; r.right=client.right;
    } else {
        if(!ListView_GetSubItemRect(hList,row,col,LVIR_BOUNDS,&r)) return CDRF_DODEFAULT;
        if(col==0) r.right=r.left+ListView_GetColumnWidth(hList,0);
    }
    drawCatalogCell(dc,r,row,col,value);
    return CDRF_SKIPDEFAULT;
}

static void paintWindow(HWND window,HDC output){
 PAINTSTRUCT ps;HDC target=startSurface(window,&ps,output);RECT rc;GetClientRect(window,&rc);if(rc.right<=0||rc.bottom<=0){stopSurface(window,&ps,output);return;}
 /* The parent has WS_CLIPCHILDREN. Only the exposed borders and toolbar
    need paint during a live split, not a second full-window back buffer. */
 if(hDivider&&GetCapture()==hDivider&&emptyState==RESULTS_AVAILABLE){
  PageLayout panes=pageLayout(rc);
  if(ps.rcPaint.top>=panes.top-px(40)){
   fillColor(target,ps.rcPaint,C_PAGE);
   rounded(target,(RECT){panes.left,panes.top,panes.split,panes.bottom},C_SURFACE,C_LINE,14);
   rounded(target,(RECT){panes.right,panes.top,panes.end,panes.bottom},C_SURFACE,C_LINE,14);
   stopSurface(window,&ps,output);return;
  }
 }
 /* Animate small chrome changes without allocating a full-window surface. */
 RECT dirty=ps.rcPaint;
 int width=dirty.right-dirty.left,height=dirty.bottom-dirty.top;
 if(width<=0||height<=0){stopSurface(window,&ps,output);return;}
 PaintLayer layer=beginLayer(target,dirty);
 HDC dc=layer.dc;
 fillColor(dc,dirty,C_PAGE);
 RECT rail={0,0,railWidth(),rc.bottom};
 fillColor(dc,rail,C_NAVY);
 COLORREF railLine=blendColor(C_NAVY,RGB(165,198,227),21);
 RECT divider=boxAt(px(16),px(railIsCollapsed()?97:70),rail.right-px(32),1);
 fillColor(dc,divider,railLine);
 divider=boxAt(px(16),rc.bottom-px(196),rail.right-px(32),1);
 fillColor(dc,divider,railLine);
 fillColor(dc,boxAt(rail.right-1,0,1,rc.bottom),darkMode?blendColor(C_NAVY,C_LINE,38):C_NAVY);

 PageLayout p=pageLayout(rc);
 if(!compactDetail()) drawCrest(dc,p.left+px(18),px(39),px(36),C_PAGE,0);
 RECT searchBox={p.searchLeft,p.searchTop,p.end,p.searchTop+px(48)};
 int searchPhase=animateControls?motionValue(&searchFocus,motionNow()):(GetFocus()==hQuery?100:0);
 COLORREF accent=personalPage?collectionInk():darkMode?C_GOLD:RGB(145,101,37);
 if(!showImportWelcome()&&!compactDetail()){
  if(searchPhase>0){
   RECT halo=searchBox;InflateRect(&halo,px(3),px(3));
   COLORREF glow=blendColor(C_PAGE,accent,MulDiv(searchPhase,darkMode?9:10,100));
   rounded(dc,halo,glow,glow,26);
  }
  rounded(dc,searchBox,C_SURFACE,blendColor(C_LINE,accent,MulDiv(searchPhase,82,100)),21);
  icon(dc,p.searchLeft+px(14),p.searchTop+px(16),TRUE,blendColor(C_MUTED,accent,searchPhase));
  RECT filterDivider={p.end-px(119),p.searchTop+px(13),p.end-px(119)+1,p.searchTop+px(35)};
  fillColor(dc,filterDivider,C_LINE);
  if(filtersOpen){
   RECT filters={p.left,p.searchTop+px(56),p.end,p.accountTop-px(8)};
   rounded(dc,filters,C_SURFACE,C_LINE,18);
  }
 }
 if(personalPage&&!showImportWelcome()&&!compactDetail()){
  RECT account={p.left,p.accountTop,p.end,p.accountTop+px(stackedAccount(p.end-p.left)?82:68)};
  rounded(dc,account,C_SURFACE,C_LINE,18);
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
  if(!compactDetail()){
   rounded(dc,results,C_SURFACE,C_LINE,14);
   drawRelatedHeading(dc,p);
  }
  if(!compactWindow||compactDetail()) rounded(dc,detail,C_SURFACE,C_LINE,14);
 } else {
  RECT panel={p.left,p.top-px(40),p.end,p.bottom};
  rounded(dc,panel,C_SURFACE,C_LINE,14);
  paintEmptyPanel(dc,p);
 }
 endLayer(layer);
 stopSurface(window,&ps,output);
}
#endif
