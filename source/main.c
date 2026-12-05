#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define COBJMACROS
#include <windows.h>
#include <commctrl.h>
#include <windowsx.h>
#include <dwmapi.h>
#include <uxtheme.h>
#include <shellapi.h>
#include <oleacc.h>
#include <stdio.h>
#include <limits.h>
#include "collection.h"
#include <string.h>
#include "core.h"
#include "skins_data.h"

#define ID_QUERY 101
#define ID_RESULTS 102
#define ID_CLEAR 103
#define ID_COPY 104
#define ID_SOURCE 105
#define ID_ABOUT 106
#define ID_UPDATE 107
#define ID_IMPORT 108
#define ID_PROFILES 109
#define ID_ARCHIVE 110
#define ID_PERSONAL 111
#define ID_RAIL_TOGGLE 112
#define ID_CLIENT_LINK 113
#define ID_SEARCH_FOCUS 114
#define ID_APPEARANCE 115
#define ID_COPY_ID 116
#define ID_FILTER 117
#define ID_EMPTY_ACTION 118
#define ID_INSPECT 119
#define ID_BACK 120
#define ID_COLLECTION_SORT 121
#define ID_THEME_OPTIONS 122
#define ID_THEME_AUTO 123
#define ID_THEME_LIGHT 124
#define ID_THEME_DARK 125
#define ID_SPLASH 126
#define ID_COLLECTION_OVERVIEW 127
#define ID_HERO_SHORTCUT 130
#define ID_TIER_FIRST 200
#define ID_OWN_FIRST 210
#define ID_RESET_FILTERS 220
#define DETAIL_REFRESH (WM_APP+1)
static HWND hQuery,hList,hDetail,hTitle,hResultCount,hDetailLabel,hCopy,hClear,hFilter,hResultsLabel,hUpdate;
static HWND hDivider,hInspect,hBack,hSplash,hTooltip,hCollectionSort,hCollectionOverview,hClientStatus;
static void layout(HWND window);
static BOOL compactWindow,compactRailExpanded,inspecting;
static void updatePaneVisibility(void);
static void inspectCompact(BOOL open);
static void updateScrollHeading(void);
static BOOL directoryOnly,filtersOpen;
static void syncFilterControls(void);
static SkinQuery displayedQuery;
typedef enum { RESULTS_AVAILABLE, EMPTY_QUERY, EMPTY_FILTER, EMPTY_PROFILE, EMPTY_COLLECTION } EmptyState;
static EmptyState emptyState;
static HWND hEmptyTitle,hEmptyText,hEmptyAction;
static void setEmptyState(EmptyState state);
static void updateSearchActions(void);
static HFONT font,titleFont,boldFont,smallFont,sectionFont,iconFont;
static HWND hArchive, hPersonal, hRailToggle, hClientLink, hSearchFocus, hAppearance, hThemeOptions;
static BOOL railCollapsed, darkMode, followSystemTheme, windowWasMaximized, queryComposing;
static RECT normalWindow;
static COLORREF clientIndicator=RGB(150,164,184);
typedef enum { STATUS_NEUTRAL,STATUS_BUSY,STATUS_OK,STATUS_WARNING } CollectionTone;
static CollectionTone collectionTone;
static HBRUSH pageBrush, whiteBrush, pageColors[2],surfaceColors[2];
static BOOL personalPage;
static BOOL showImportWelcome(void);
static BOOL stackedAccount(int width);
static int collectionGroupProgress(int value,int *owned);
static int progressOwned,progressPossible,progressUnlisted;
static int groupPortrait(int value);
static int overviewPortrait=-1,detailPortrait=-1;
typedef struct { const wchar_t *name; int group,owned,portrait; } CollectionLeader;
static CollectionLeader leaders[3];
static unsigned leaderCount;
static HWND hLeader[3];
static void openCollectionHero(unsigned slot);
static BOOL filtersActive, detailOwned;
static HIMAGELIST rowSpacing;
static int selected=-1,scale=96;
static HINSTANCE instance;
static int overviewCounts[7],overviewTotal,overviewOwned;
static BOOL overviewHasSnapshot;
static const wchar_t *overviewName;
static void drawOverview(HDC dc, RECT bounds);
static int detailHeadingHeight;
static int detailScroll=0,detailTotal=0;
static const wchar_t *noSelectionMessage = L"点击英雄名称展开或收起皮肤，选择皮肤查看详情。";
static const wchar_t *detailMessage = L"选择左侧皮肤，查看表格详情。";
static wchar_t unknownMessage[160];
static int rowValue(int row);
static BOOL showOwnedMarker(int value);
static int px(int v){return MulDiv(v,scale,96);}
static HWND control(HWND parent,const wchar_t *cls,const wchar_t *text,DWORD style,int id,DWORD ex){
 if(!wcscmp(cls,L"BUTTON"))style|=BS_OWNERDRAW;
 HWND h=CreateWindowExW(ex,cls,text,WS_CHILD|WS_VISIBLE|style,0,0,0,0,parent,(HMENU)(INT_PTR)id,instance,NULL);
 SendMessageW(h,WM_SETFONT,(WPARAM)font,TRUE);return h;
}
static BOOL railIsCollapsed(void) { return compactWindow?!compactRailExpanded:railCollapsed; }
static void showControl(HWND h,BOOL visible) {
    if(!h) return;
    BOOL shown=(GetWindowLongPtrW(h,GWL_STYLE)&WS_VISIBLE)!=0;
    if(shown!=visible) ShowWindow(h,visible?SW_SHOWNA:SW_HIDE);
}

static BOOL compactDetail(void) { return compactWindow&&inspecting; }
static int railWidth(void) { return px(railIsCollapsed()?64:164); }

static void addTooltip(HWND tooltip, HWND control, const wchar_t *label) {
    TOOLINFOW info={.cbSize=sizeof(info),.uFlags=TTF_IDISHWND|TTF_SUBCLASS,
                    .hwnd=GetParent(control),.uId=(UINT_PTR)control,.lpszText=(LPWSTR)label};
    SendMessageW(tooltip,TTM_ADDTOOLW,0,(LPARAM)&info);
}

typedef struct {
    int left, right, end, split, top, bottom, searchTop, accountTop, searchLeft;
} PageLayout;

enum { DEFAULT_LIST_SHARE=560, FULL_PANE_SHARE=1000 };
static int listShare=DEFAULT_LIST_SHARE, heroColumnWidth, fullPriceColumnWidth;

static int clamp(int value, int minimum, int maximum) {
    if(value<minimum) return minimum;
    return value>maximum?maximum:value;
}

static int listPaneWidth(int width, int share) {
    if(width<=0) return 0;
    int minimumList=px(21+178+58+100);
    int minimumDetail=clamp(px(270),0,width*2/5);
    minimumList=clamp(minimumList,0,width-minimumDetail);
    return clamp(MulDiv(width,share,FULL_PANE_SHARE),minimumList,width-minimumDetail);
}

static PageLayout pageLayout(RECT client) {
    const int margin = client.right<px(1150)?px(16):px(24), gap = px(18);
    int left = railWidth() + margin, end = client.right - margin;
    int width = end - left - gap;
    int split = left + listPaneWidth(width,listShare);
    BOOL stacked=end-left<px(650);
    int searchTop=stacked?68:16;
    if(compactDetail()) return (PageLayout){left,left,end,end,px(62),client.bottom-margin,0,0,left};
    if(showImportWelcome()) return (PageLayout){left,left,end,end,px(112),client.bottom-margin,px(16),0,left};
    int accountHeight=personalPage?(stackedAccount(end-left)?94:78):0;
    int filterHeight=filtersOpen?(end-left<px(personalPage?670:780)?90:54):0;
    return (PageLayout){left,compactWindow?left:split+gap,end,compactWindow?end:split,px(searchTop+100+accountHeight+filterHeight),
                        client.bottom-margin,px(searchTop),px(searchTop+56+filterHeight),stacked?left:left+px(144)};
}
static BOOL showSearchShortcut(PageLayout p) { return p.end-p.searchLeft>=px(490); }

static int emptyBadgeTop(PageLayout p) {
    int top=p.top-px(40);
    if(showImportWelcome()) return top+max(px(6),(p.bottom-top-px(248))/3);
    return top+clamp((p.bottom-top-px(164))/3,px(12),px(100));
}
#include "champion_portraits.h"
#include "theme.h"
#include "updater.h"
#include "splash_view.h"
#include "detail_view.h"
#include "detail_selection.h"
static LRESULT CALLBACK detailProcedure(HWND h,UINT msg,WPARAM wp,LPARAM lp){
 switch(msg){
 case WM_GETDLGCODE:return DLGC_WANTARROWS;
 case WM_DRAWITEM:{
  DRAWITEMSTRUCT *item=(DRAWITEMSTRUCT*)lp;
  if(item->CtlID>=ID_HERO_SHORTCUT&&item->CtlID<ID_HERO_SHORTCUT+ARRAYSIZE(hLeader)){
   drawLeaderButton(item);return TRUE;
  }
  break;
 }
 case WM_COMMAND:{
  if(selectionEdit&&(HWND)lp==selectionEdit&&HIWORD(wp)==EN_KILLFOCUS){
   ShowWindow(selectionEdit,SW_HIDE);return 0;
  }
  unsigned slot=LOWORD(wp)-ID_HERO_SHORTCUT;
  if(slot>=ARRAYSIZE(hLeader)||!showLeaders()) break;
  if(HIWORD(wp)==BN_CLICKED){openCollectionHero(slot);return 0;}
  if(HIWORD(wp)==BN_SETFOCUS){
   RECT rc,button;GetClientRect(h,&rc);GetWindowRect((HWND)lp,&button);
   MapWindowPoints(NULL,h,(POINT*)&button,2);
   if(button.top<0) scrollDetail(h,detailScroll+button.top);
   else if(button.bottom>rc.bottom) scrollDetail(h,detailScroll+button.bottom-rc.bottom);
  }
  return 0;
 }
 case WM_SETFOCUS:case WM_KILLFOCUS:case WM_UPDATEUISTATE:
  InvalidateRect(h,NULL,FALSE);break;
 case WM_NOTIFY:{
  NMHDR *hdr=(NMHDR*)lp;
  if(hdr->code==TTN_GETDISPINFOW){
   NMTTDISPINFOW *tip=(NMTTDISPINFOW*)lp;
   GetWindowTextW((HWND)hdr->idFrom,tip->szText,ARRAYSIZE(tip->szText));
   tip->lpszText=tip->szText;return 0;
  }
  break;
 }
 case WM_SETCURSOR:
  if(LOWORD(lp)==HTCLIENT){
   POINT pt;SelectionField field;GetCursorPos(&pt);ScreenToClient(h,&pt);
   if(selectionAt(pt,&field)){SetCursor(LoadCursorW(NULL,IDC_IBEAM));return TRUE;}
  }
  break;
 case WM_LBUTTONDOWN:
  SetFocus(h);openDetailSelection(h,(POINT){GET_X_LPARAM(lp),GET_Y_LPARAM(lp)});return 0;
 case WM_CTLCOLORSTATIC:
  if((HWND)lp==selectionEdit){
   SetTextColor((HDC)wp,C_TEXT);SetBkColor((HDC)wp,C_SURFACE);return (LRESULT)whiteBrush;
  }
  break;
 case WM_KEYDOWN:{
  int code=-1;switch(wp){case VK_UP:code=SB_LINEUP;break;case VK_DOWN:code=SB_LINEDOWN;break;case VK_PRIOR:code=SB_PAGEUP;break;case VK_NEXT:code=SB_PAGEDOWN;break;case VK_HOME:code=SB_TOP;break;case VK_END:code=SB_BOTTOM;break;}
  if(code>=0){SendMessageW(h,WM_VSCROLL,code,0);return 0;}break;
 }
 case WM_SETFONT:case WM_SIZE:closeDetailSelection(h);measureDetail(h);InvalidateRect(h,NULL,FALSE);return 0;
 case DETAIL_REFRESH:closeDetailSelection(h);detailScroll=0;measureDetail(h);InvalidateRect(h,NULL,FALSE);return 0;
 case WM_ERASEBKGND:return 1;
 case WM_MOUSEWHEEL:{closeDetailSelection(h);
  int delta=GET_WHEEL_DELTA_WPARAM(wp);scrollDetail(h,detailScroll-MulDiv(delta,px(60),WHEEL_DELTA));return 0;
 }
 case WM_VSCROLL:{closeDetailSelection(h);
  SCROLLINFO si={0};si.cbSize=sizeof(si);si.fMask=SIF_ALL;GetScrollInfo(h,SB_VERT,&si);
  int position=detailScroll;
  switch(LOWORD(wp)){case SB_LINEUP:position-=px(25);break;case SB_LINEDOWN:position+=px(25);break;case SB_PAGEUP:position-=(int)si.nPage;break;case SB_PAGEDOWN:position+=(int)si.nPage;break;case SB_THUMBTRACK:case SB_THUMBPOSITION:position=si.nTrackPos;break;case SB_TOP:position=0;break;case SB_BOTTOM:position=detailTotal;break;}
  scrollDetail(h,position);return 0;
 }
 case WM_PAINT:{
  PAINTSTRUCT ps;HDC target=BeginPaint(h,&ps);RECT rc;GetClientRect(h,&rc);
  if(rc.right<=0||rc.bottom<=0){EndPaint(h,&ps);return 0;}
  HDC dc=CreateCompatibleDC(target);HBITMAP bitmap=CreateCompatibleBitmap(target,rc.right,rc.bottom);HGDIOBJ oldBitmap=SelectObject(dc,bitmap),oldFont=SelectObject(dc,font);
  FillRect(dc,&rc,whiteBrush);SetBkMode(dc,TRANSPARENT);
  if (selected < 0 && overviewTotal > 0 && detailMessage!=unknownMessage) {
   int saved=SaveDC(dc);
   SetViewportOrgEx(dc,0,-detailScroll,NULL);
   RECT content=rc;
   content.bottom=max(rc.bottom,detailTotal);
   drawOverview(dc,content);
   RestoreDC(dc,saved);
  } else if (selected < 0) {
   drawEmptyDetail(dc, rc, detailMessage);
  } else {
   drawFields(dc,rc);
  }
  if(GetFocus()==h&&!(SendMessageW(h,WM_QUERYUISTATE,0,0)&UISF_HIDEFOCUS)){
   focusOutline(dc,rc,focusInk(),2);
  }
  BitBlt(target,0,0,rc.right,rc.bottom,dc,0,0,SRCCOPY);SelectObject(dc,oldFont);SelectObject(dc,oldBitmap);DeleteObject(bitmap);DeleteDC(dc);EndPaint(h,&ps);return 0;
 }
 }
 return DefWindowProcW(h,msg,wp,lp);
}
#include "catalog_view.h"
#include "collection_view.h"
#include "filter_view.h"

static void handleCatalogKey(HWND window,WORD key) {
    int value=rowValue(ListView_GetNextItem(hList,-1,LVNI_SELECTED));
    if(compactWindow&&value>=0&&key!=VK_LEFT) inspectCompact(TRUE);
    else catalogTreeKey(key);
    selectionFeedback(window);
}

static void measureCatalogColumns(void) {
    heroColumnWidth=px(120);
    fullPriceColumnWidth=px(124);
    HDC dc=GetDC(hList);
    if(!dc) return;
    HGDIOBJ previous=SelectObject(dc,font);
    for(int group=0;group<groupCount;group++) {
        const wchar_t *name=groups[group].name;
        SIZE size;
        if(GetTextExtentPoint32W(dc,name,(int)wcslen(name),&size)) {
            int needed=size.cx+px(26);
            if(needed>heroColumnWidth) heroColumnWidth=needed;
        }
    }
    for(int i=0;i<SKIN_COUNT;i++){
        wchar_t buffer[64];
        const wchar_t *price=listPrice(skins[i].price,buffer,ARRAYSIZE(buffer));
        SIZE size;
        if(GetTextExtentPoint32W(dc,price,(int)wcslen(price),&size)){
            int needed=size.cx+px(22);
            if(needed>fullPriceColumnWidth) fullPriceColumnWidth=needed;
        }
    }
    SelectObject(dc,previous);
    ReleaseDC(hList,dc);
}

static void layoutDetailToolbar(PageLayout p) {
    int paneWidth=p.end-p.right;
    BOOL hasArt=selected>=0&&findSplash(wcstoul(skins[selected].id,NULL,10));
    BOOL dense=paneWidth<px(330);
    int end=p.end-px(10), y=p.top-px(39);
    if(selected>=0){
        int width=px(dense?80:94);
        MoveWindow(hCopy,end-width,y,width,px(32),TRUE);
        end-=width+px(6);
    }
    if(hasArt){
        int width=px(dense?76:82);
        MoveWindow(hSplash,end-width,y,width,px(32),TRUE);
        end-=width+px(7);
    }
    int left=p.right+px(compactWindow?114:12);
    MoveWindow(hDetailLabel,left,y+px(1),max(0,end-left),px(30),TRUE);
}

static void layoutPanes(HWND window, PageLayout p) {
    int resultsWidth = p.split - p.left, detailWidth = p.end - p.right;
    int paneHeight = p.bottom - p.top;
    MoveWindow(hResultsLabel, p.left + px(12), p.top - px(38), px(110), px(30), TRUE);
    int countWidth=resultsWidth-px(compactWindow?240:134);
    MoveWindow(hResultCount,p.left+px(122),p.top-px(37),max(0,countWidth),px(30),TRUE);
    layoutDetailToolbar(p);
    MoveWindow(hInspect,p.end-px(106),p.top-px(39),px(96),px(32),TRUE);
    MoveWindow(hBack,p.left+px(5),p.top-px(39),px(98),px(32),TRUE);
    MoveWindow(hList, p.left + 1, p.top + 1, resultsWidth - 2, paneHeight - 2, TRUE);
    MoveWindow(hDetail, p.right + 1, p.top + 1, detailWidth - 2, paneHeight - 2, TRUE);
    if(!compactWindow) MoveWindow(hDivider,p.split+1,p.top,p.right-p.split-2,paneHeight,TRUE);

    int usable=resultsWidth-px(21);
    /* A group already identifies its hero. Reserve space for a readable name first. */
    int heroWidth=usable>=px(220+58+124)+heroColumnWidth?heroColumnWidth:0;
    int tierWidth=px(58), priceWidth=px(124);
    int preferred=px(178)+heroWidth+tierWidth+priceWidth;
    if(usable<preferred) {
        priceWidth-=preferred-usable;
        if(priceWidth<px(96)) priceWidth=px(96);
    }
    if(usable>px(232)+heroWidth+tierWidth+priceWidth) {
        priceWidth=clamp(usable-px(232)-heroWidth-tierWidth,priceWidth,fullPriceColumnWidth);
    }
    int nameWidth=usable-heroWidth-tierWidth-priceWidth;
    if(nameWidth<px(128)) nameWidth=px(128);
    int widths[]={nameWidth,heroWidth,tierWidth,priceWidth};
    for (int i = 0; i < (int)ARRAYSIZE(widths); i++)
        if(ListView_GetColumnWidth(hList,i)!=widths[i]) ListView_SetColumnWidth(hList,i,widths[i]);
    SetWindowRgn(hList, CreateRoundRectRgn(0, 0, resultsWidth - 1, paneHeight - 1, px(12), px(12)), TRUE);
    SetWindowRgn(hDetail, CreateRoundRectRgn(0, 0, detailWidth - 1, paneHeight - 1, px(12), px(12)), TRUE);
    RECT panes={p.left,p.top-px(40),p.end,p.bottom+1};
    RedrawWindow(window,&panes,NULL,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN);
}

static void layoutEmpty(PageLayout p) {
    int mid=(p.left+p.end)/2,badgeTop=emptyBadgeTop(p);
    int width=clamp(p.end-p.left-px(40),px(60),px(440));
    if(showImportWelcome()){
        MoveWindow(hEmptyTitle,mid-width/2,badgeTop+px(82),width,px(38),TRUE);
        MoveWindow(hEmptyText,mid-width/2,badgeTop+px(130),width,px(43),TRUE);
        MoveWindow(hImport,mid-px(83),badgeTop+px(184),px(166),px(38),TRUE);
        MoveWindow(hClientStatus,mid-width/2,badgeTop+px(231),width,px(34),TRUE);
        return;
    }
    MoveWindow(hEmptyTitle,mid-width/2,badgeTop+px(57),width,px(30),TRUE);
    MoveWindow(hEmptyText,mid-width/2,badgeTop+px(92),width,px(46),TRUE);
    MoveWindow(hEmptyAction,mid-px(60),badgeTop+px(145),px(120),px(34),TRUE);
}

static void updatePaneVisibility(void) {
    BOOL content=emptyState==RESULTS_AVAILABLE;
    BOOL list=content&&(!compactWindow||!inspecting);
    BOOL detail=content&&(!compactWindow||inspecting);
    showControl(hResultsLabel,list);
    showControl(hResultCount,list);
    showControl(hList,list);
    BOOL hasArt=selected>=0&&findSplash(wcstoul(skins[selected].id,NULL,10));
    if(detail){
        RECT rc;GetClientRect(GetParent(hDetail),&rc);
        layoutDetailToolbar(pageLayout(rc));
    }
    showControl(hDetailLabel,detail);
    showControl(hSplash,detail&&hasArt);
    showControl(hDetail,detail);
    showControl(hCopy,detail&&selected>=0);
    showControl(hDivider,content&&!compactWindow);
    BOOL showInspect=!personalPage||ListView_GetNextItem(hList,-1,LVNI_SELECTED)>=0;
    showControl(hInspect,list&&compactWindow&&showInspect);
    EnableWindow(hCollectionOverview,content);
    showControl(hBack,detail&&compactWindow);
}

static void inspectCompact(BOOL open) {
    if(!compactWindow||emptyState!=RESULTS_AVAILABLE)return;
    inspecting=open;
    layout(GetParent(hList));
    SetFocus(open?hDetail:hList);
}

static void setEmptyState(EmptyState state) {
    static BOOL initialized;
    if(initialized&&state==RESULTS_AVAILABLE&&emptyState==state) return;
    initialized=TRUE;
    static const wchar_t *titles[]={L"",L"未找到匹配皮肤",L"当前筛选没有结果",L"尚未选择收藏",L"这份收藏还没有皮肤"};
    static const wchar_t *messages[]={L"",L"试试英雄名、较短的皮肤名，或完整皮肤 ID。",
        L"可以重置筛选，保留当前搜索词。",L"选择一个已保存的账号，即可离线浏览它的皮肤。",
        L"进入客户端大厅后，使用上方的导入按钮刷新收藏。"};
    emptyState=state;
    BOOL empty=state!=RESULTS_AVAILABLE;
    BOOL restoreBrowse=empty&&compactDetail();
    if(empty) inspecting=FALSE;
    if(empty){
        if(state==EMPTY_PROFILE&&!profileCount){
            SetWindowTextW(hEmptyTitle,L"导入你的皮肤收藏");
            SetWindowTextW(hEmptyText,L"登录英雄联盟并进入大厅，导入当前账号的永久皮肤。\n下次离线也能浏览。");
        } else {
            BOOL collectionQuery=personalPage&&state==EMPTY_QUERY;
            SetWindowTextW(hEmptyTitle,collectionQuery?L"当前收藏没有匹配的皮肤":titles[state]);
            SetWindowTextW(hEmptyText,collectionQuery?L"可在图鉴中用同一个关键词继续查找。":messages[state]);
        }
        SetWindowTextW(hEmptyAction,state==EMPTY_PROFILE?L"选择账号":state==EMPTY_FILTER?L"重置筛选":
                       personalPage?L"在图鉴中查找":L"清空搜索");
    }
    ShowWindow(hEmptyTitle,empty?SW_SHOWNA:SW_HIDE);
    ShowWindow(hEmptyText,empty?SW_SHOWNA:SW_HIDE);
    ShowWindow(hEmptyAction,state==EMPTY_FILTER||state==EMPTY_QUERY||(state==EMPTY_PROFILE&&profileCount)?SW_SHOWNA:SW_HIDE);
    if(restoreBrowse) layout(GetParent(hList));
    else InvalidateRect(GetParent(hList),NULL,FALSE);
}

static void updateSearchActions(void) {
    BOOL typed=GetWindowTextLengthW(hQuery)>0;
    BOOL searchVisible=!showImportWelcome()&&!compactDetail();
    RECT client;GetClientRect(GetParent(hQuery),&client);
    showControl(hSearchFocus,searchVisible&&!typed&&showSearchShortcut(pageLayout(client)));
    showControl(hClear,searchVisible&&typed);
    EnableWindow(hClear,typed);
}

static void layout(HWND window) {
    if (IsIconic(window)) return;
    RECT rc;
    GetClientRect(window, &rc);
    int minimumSplitWidth=px((railCollapsed?64:164)+32+18+355+270);
    BOOL narrow=rc.right<minimumSplitWidth;
    if(narrow!=compactWindow){
        compactWindow=narrow;
        compactRailExpanded=FALSE;
        inspecting=narrow&&(GetFocus()==hDetail||IsChild(hDetail,GetFocus())||GetFocus()==hCopy||GetFocus()==hSplash);
        SetWindowTextW(hRailToggle,railIsCollapsed()?L"展开侧栏":L"折叠侧栏");
    }
    PageLayout p = pageLayout(rc);
    int railX = px(10), railItemWidth = railWidth() - px(20), width = p.end - p.left;
    if (width <= 0 || p.bottom-p.top <= 4) return;

    MoveWindow(hRailToggle, railX, px(15), railItemWidth, px(42), TRUE);
    MoveWindow(hArchive, railX, px(76), railItemWidth, px(44), TRUE);
    MoveWindow(hPersonal, railX, px(126), railItemWidth, px(44), TRUE);
    MoveWindow(hClientLink, railX, rc.bottom - px(140), railItemWidth, px(36), TRUE);
    BOOL themeArrow=!railIsCollapsed();
    MoveWindow(hAppearance,railX,rc.bottom-px(99),railItemWidth-(themeArrow?px(29):0),px(36),TRUE);
    MoveWindow(hThemeOptions,railX+railItemWidth-px(28),rc.bottom-px(99),px(28),px(36),TRUE);
    showControl(hThemeOptions,themeArrow);
    MoveWindow(hUpdate, railX, rc.bottom - px(55), railItemWidth, px(40), TRUE);
    int titleWidth=p.searchLeft==p.left?width:p.searchLeft-p.left-px(8);
    MoveWindow(hTitle,p.left,px(18),titleWidth,px(42),TRUE);
    BOOL shortcut=showSearchShortcut(p);
    int actionWidth=px(shortcut?62:30),actionRight=p.end-px(120);
    int queryLeft=p.searchLeft+px(39);
    MoveWindow(hQuery,queryLeft,p.searchTop+px(13),
               max(1,actionRight-actionWidth-queryLeft-px(8)),px(26),TRUE);
    MoveWindow(hSearchFocus,actionRight-px(62),p.searchTop+px(10),px(62),px(28),TRUE);
    MoveWindow(hClear,actionRight-actionWidth,p.searchTop+px(8),actionWidth,px(32),TRUE);
    MoveWindow(hFilter,p.end-px(110),p.searchTop+px(8),px(100),px(32),TRUE);

    BOOL onboarding=showImportWelcome();
    BOOL browsing=!compactDetail();
    showControl(hTitle,browsing);
    showControl(hQuery,browsing&&!onboarding);
    showControl(hFilter,browsing&&!onboarding);
    updateSearchActions();
    showControl(hProfiles,browsing&&personalPage&&!onboarding);
    showControl(hImportStamp,browsing&&personalPage&&!onboarding);
    showControl(hCollectionOverview,browsing&&personalPage&&!onboarding);
    showControl(hImport,browsing&&personalPage);
    showControl(hClientStatus,browsing&&personalPage);
    if(browsing) layoutAccount(p,onboarding);
    layoutFilters(p);
    layoutPanes(window,p);
    layoutEmpty(p);
    updatePaneVisibility();
    RedrawWindow(window,NULL,NULL,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN);
}

static void saveListShare(void) {
    if(!ensureSettingsFolder()) return;
    wchar_t value[12];
    swprintf(value,ARRAYSIZE(value),L"%d",listShare);
    WritePrivateProfileStringW(L"Interface",L"ListShare",value,settingsFile);
}

static void moveDivider(HWND parent, int position, BOOL reset) {
    RECT client;
    GetClientRect(parent,&client);
    PageLayout p=pageLayout(client);
    int width=p.end-p.left-px(18);
    if(width<=0||p.bottom-p.top<=4) return;
    int targetWidth=clamp(position-p.left,listPaneWidth(width,0),listPaneWidth(width,FULL_PANE_SHARE));
    if(reset) listShare=DEFAULT_LIST_SHARE;
    else if(targetWidth!=p.split-p.left) listShare=MulDiv(targetWidth,FULL_PANE_SHARE,width);
    PageLayout next=pageLayout(client);
    if(next.split!=p.split) layoutPanes(parent,next);
}

static LRESULT CALLBACK dividerProcedure(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    static int dragOffset, originalShare;
    static BOOL hovering;
    HWND parent=GetParent(h);
    switch(msg) {
    case WM_ERASEBKGND: return 1;
    case WM_GETDLGCODE: return DLGC_WANTARROWS;
    case WM_SETFOCUS: case WM_KILLFOCUS:
        InvalidateRect(h,NULL,FALSE);
        return 0;
    case WM_LBUTTONDOWN:
        SetFocus(h);
        dragOffset=GET_X_LPARAM(lp)+1;
        originalShare=listShare;
        SetCapture(h);
        InvalidateRect(h,NULL,FALSE);
        return 0;
    case WM_MOUSEMOVE:
        if(!hovering) {
            TRACKMOUSEEVENT event={sizeof(event),TME_LEAVE,h,0};
            hovering=TrackMouseEvent(&event);
            InvalidateRect(h,NULL,FALSE);
        }
        if(GetCapture()==h) {
            POINT point={GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
            MapWindowPoints(h,parent,&point,1);
            moveDivider(parent,point.x-dragOffset,FALSE);
        }
        return 0;
    case WM_MOUSELEAVE:
        hovering=FALSE;
        InvalidateRect(h,NULL,FALSE);
        return 0;
    case WM_CANCELMODE: case WM_LBUTTONUP:
        if(GetCapture()==h) ReleaseCapture();
        return 0;
    case WM_CAPTURECHANGED:
        if(listShare!=originalShare) saveListShare();
        InvalidateRect(h,NULL,FALSE);
        return 0;
    case WM_LBUTTONDBLCLK:
        if(GetCapture()==h) ReleaseCapture();
        moveDivider(parent,0,TRUE);
        saveListShare();
        return 0;
    case WM_KEYDOWN:
        if(wp==VK_LEFT||wp==VK_RIGHT||wp==VK_HOME) {
            RECT client;
            GetClientRect(parent,&client);
            int before=listShare;
            moveDivider(parent,pageLayout(client).split+(wp==VK_LEFT?-px(32):px(32)),wp==VK_HOME);
            if(listShare!=before) saveListShare();
            return 0;
        }
        break;
    case WM_PAINT:{
        PAINTSTRUCT ps;
        HDC dc=BeginPaint(h,&ps);
        RECT rc;
        GetClientRect(h,&rc);
        fillColor(dc,rc,C_PAGE);
        int x=rc.right/2, y=rc.bottom/2;
        BOOL active=GetFocus()==h||GetCapture()==h||hovering;
        if(active) {
            RECT grip={x-px(5),y-px(20),x+px(6),y+px(20)};
            rounded(dc,grip,palette->soft,palette->soft,9);
        }
        COLORREF color=active?palette->warning:C_MUTED;
        for(int offset=-8;offset<=8;offset+=8) {
            int top=y+px(offset)-px(1);
            RECT dot={x-px(1),top,x+px(2),top+px(3)};
            rounded(dc,dot,color,color,3);
        }
        EndPaint(h,&ps);
        return 0;
    }
    }
    return DefWindowProcW(h,msg,wp,lp);
}

typedef struct {
    wchar_t query[512];
    BOOL expanded[SKIN_COUNT + 1];
    BOOL visited;
    int selection, top, detailTop;
    unsigned accountGeneration;
} BrowsePage;

static BrowsePage browsePages[2];

static void navigate(HWND window, BOOL personal) {
    BOOL switching=personal!=personalPage;
    if(switching) {
        completeGroupMotion();
        BrowsePage *old=&browsePages[personalPage];
        GetWindowTextW(hQuery,old->query,ARRAYSIZE(old->query));
        if(wcscmp(old->query,appliedQuery)!=0) renderCatalog(TRUE,INT_MIN);
        for(int group=0;group<=groupCount;group++) old->expanded[group]=groups[group].expanded;
        old->selection=rowValue(ListView_GetNextItem(hList,-1,LVNI_SELECTED));
        old->top=ListView_GetTopIndex(hList);
        old->detailTop=detailScroll;
        old->accountGeneration=collectionGeneration;
        old->visited=TRUE;
        personalPage=personal;
        inspecting=FALSE;
        SetWindowTextW(hQuery,browsePages[personalPage].query);
    }
    KillTimer(window,1);
    SetWindowTextW(hTitle,personal?L"我的皮肤":L"皮肤图鉴");
    SendMessageW(hQuery,EM_SETCUEBANNER,TRUE,(LPARAM)(personal?
                 L"在当前账号的收藏中搜索…":L"皮肤名、英雄名、称号或皮肤 ID"));
    InvalidateRect(hArchive,NULL,FALSE);
    InvalidateRect(hPersonal,NULL,FALSE);
    layout(window);
    BrowsePage *current=&browsePages[personalPage];
    BOOL restore=switching&&current->visited&&(!personalPage||current->accountGeneration==collectionGeneration);
    if(restore) {
        for(int group=0;group<=groupCount;group++) groups[group].expanded=current->expanded[group];
        renderCatalog(FALSE,current->selection);
        scrollCatalogTo(current->top);
        if(selected>=0&&current->selection==selected) {
            detailScroll=current->detailTop;
            measureDetail(hDetail);
            InvalidateRect(hDetail,NULL,FALSE);
        }
    } else renderCatalog(TRUE,INT_MIN);
    if(showImportWelcome()) SetFocus(hImport);
    else if(!IsWindowVisible(GetFocus())) SetFocus(hQuery);
}

static void applyPalette(HWND window) {
    palette=darkMode?&darkPalette:&lightPalette;
    themeCaption(window);
    const wchar_t *style=darkMode?L"DarkMode_Explorer":L"Explorer";
    if(hList) SetWindowTheme(hList,style,NULL);
    if(hDetail) SetWindowTheme(hDetail,style,NULL);
    if(hProfiles) SetWindowTheme(hProfiles,style,NULL);
    if(hCollectionSort) SetWindowTheme(hCollectionSort,style,NULL);
    if(hQuery) SetWindowTheme(hQuery,style,NULL);
    COMBOBOXINFO combo={.cbSize=sizeof(combo)};
    HWND lists[]={hProfiles,hCollectionSort};
    for(unsigned i=0;i<ARRAYSIZE(lists);i++) if(lists[i]&&GetComboBoxInfo(lists[i],&combo)) SetWindowTheme(combo.hwndList,style,NULL);
    HWND tips[]={hTooltip,ListView_GetToolTips(hList)};
    for(unsigned i=0;i<ARRAYSIZE(tips);i++) if(tips[i]){
        SetWindowTheme(tips[i],darkMode?L"":NULL,darkMode?L"":NULL);
        SendMessageW(tips[i],TTM_SETTIPBKCOLOR,C_SURFACE,0);
        SendMessageW(tips[i],TTM_SETTIPTEXTCOLOR,C_TEXT,0);
        SendMessageW(tips[i],TTM_SETMAXTIPWIDTH,0,px(360));
    }
    if(!pageColors[darkMode]) pageColors[darkMode]=CreateSolidBrush(C_PAGE);
    if(!surfaceColors[darkMode]) surfaceColors[darkMode]=CreateSolidBrush(C_SURFACE);
    pageBrush=pageColors[darkMode];
    whiteBrush=surfaceColors[darkMode];
    ListView_SetBkColor(hList,C_SURFACE);
    ListView_SetTextColor(hList,C_TEXT);
    ListView_SetTextBkColor(hList,C_SURFACE);
    SetWindowTextW(hAppearance,darkMode?L"切换浅色":L"切换深色");
    RedrawWindow(window,NULL,NULL,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN);
}

static BOOL systemDarkTheme(void) {
    DWORD light=1,size=sizeof(light);
    LSTATUS result=RegGetValueW(HKEY_CURRENT_USER,L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                                L"AppsUseLightTheme",RRF_RT_REG_DWORD,NULL,&light,&size);
    return result==ERROR_SUCCESS&&light==0;
}

static void chooseAppearance(HWND window,UINT choice) {
    followSystemTheme=choice==ID_THEME_AUTO;
    darkMode=followSystemTheme?systemDarkTheme():choice==ID_THEME_DARK;
    applyPalette(window);
    if(ensureSettingsFolder()) WritePrivateProfileStringW(L"Interface",L"DarkMode",
        followSystemTheme?NULL:darkMode?L"1":L"0",settingsFile);
}

static RECT savedWindowBounds(RECT workspace) {
    RECT saved=workspace;
    int width=px(1440), height=px(920);
    if(settingsFile[0]&&GetPrivateProfileIntW(L"Window",L"Width",0,settingsFile)) {
        width=px((int)GetPrivateProfileIntW(L"Window",L"Width",1440,settingsFile));
        height=px((int)GetPrivateProfileIntW(L"Window",L"Height",920,settingsFile));
        int left=(int)GetPrivateProfileIntW(L"Window",L"Left",0,settingsFile);
        int top=(int)GetPrivateProfileIntW(L"Window",L"Top",0,settingsFile);
        if(left>=-65536&&left<=65536&&top>=-65536&&top<=65536&&
           width>=px(500)&&width<=px(16384)&&height>=px(400)&&height<=px(16384)) {
            saved=(RECT){left,top,left+width,top+height};
            MONITORINFO monitor={.cbSize=sizeof(monitor)};
            HMONITOR screen=MonitorFromRect(&saved,MONITOR_DEFAULTTONEAREST);
            if(GetMonitorInfoW(screen,&monitor)) workspace=monitor.rcWork;
        } else {
            width=px(1440);
            height=px(920);
        }
    }
    int maxWidth=workspace.right-workspace.left, maxHeight=workspace.bottom-workspace.top;
    if(width<px(640)) width=px(640);
    if(height<px(580)) height=px(580);
    if(width>maxWidth) width=maxWidth;
    if(height>maxHeight) height=maxHeight;
    int left=saved.left, top=saved.top;
    if(EqualRect(&saved,&workspace)) {
        left+=(maxWidth-width)/2;
        top+=(maxHeight-height)/2;
    }
    if(left<workspace.left) left=workspace.left;
    if(top<workspace.top) top=workspace.top;
    if(left>workspace.right-width) left=workspace.right-width;
    if(top>workspace.bottom-height) top=workspace.bottom-height;
    return (RECT){left,top,left+width,top+height};
}

static void saveWindowState(void) {
    if(normalWindow.right<=normalWindow.left||!ensureSettingsFolder()) return;
    const wchar_t *keys[]={L"Left",L"Top",L"Width",L"Height",L"Maximized"};
    int values[]={normalWindow.left,normalWindow.top,
        MulDiv(normalWindow.right-normalWindow.left,96,scale),
        MulDiv(normalWindow.bottom-normalWindow.top,96,scale),
        windowWasMaximized};
    for(size_t i=0;i<ARRAYSIZE(keys);i++){
        wchar_t value[32];
        swprintf(value,ARRAYSIZE(value),L"%d",values[i]);
        WritePrivateProfileStringW(L"Window",keys[i],value,settingsFile);
    }
}
static LRESULT CALLBACK queryInputProc(HWND input, UINT msg, WPARAM wp, LPARAM lp,
                                       UINT_PTR id, DWORD_PTR data) {
    (void)data;
    if(msg==WM_IME_STARTCOMPOSITION){
        queryComposing=TRUE;
        KillTimer(GetParent(input),1);
        InvalidateRect(input,NULL,FALSE);
    }
    if((msg==WM_IME_ENDCOMPOSITION||msg==WM_KILLFOCUS)&&queryComposing){
        LRESULT result=DefSubclassProc(input,msg,wp,lp);
        queryComposing=FALSE;
        SetTimer(GetParent(input),1,160,NULL);
        InvalidateRect(input,NULL,FALSE);
        return result;
    }
    if(darkMode&&(msg==WM_PAINT||msg==WM_PRINTCLIENT)&&
       !queryComposing&&GetWindowTextLengthW(input)==0){
        LRESULT result=DefSubclassProc(input,msg,wp,lp);
        HDC dc=msg==WM_PRINTCLIENT?(HDC)wp:GetDC(input);
        if(dc){
            RECT rc;SendMessageW(input,EM_GETRECT,0,(LPARAM)&rc);
            int saved=SaveDC(dc);
            BOOL caretHidden=GetFocus()==input&&HideCaret(input);
            FillRect(dc,&rc,whiteBrush);
            SetTextColor(dc,C_MUTED);SetBkMode(dc,TRANSPARENT);
            SelectObject(dc,font);
            wchar_t hint[100]={0};
            SendMessageW(input,EM_GETCUEBANNER,(WPARAM)hint,ARRAYSIZE(hint));
            DrawTextW(dc,hint,-1,&rc,DT_SINGLELINE|DT_NOPREFIX|DT_END_ELLIPSIS);
            RestoreDC(dc,saved);
            if(caretHidden) ShowCaret(input);
            if(msg==WM_PAINT) ReleaseDC(input,dc);
        }
        return result;
    }
    if(msg==WM_NCDESTROY) RemoveWindowSubclass(input,queryInputProc,id);
    return DefSubclassProc(input,msg,wp,lp);
}

static void enterResults(HWND window) {
    wchar_t query[512];
    GetWindowTextW(hQuery,query,ARRAYSIZE(query));
    KillTimer(window,1);
    if(wcscmp(query,appliedQuery)!=0) renderCatalog(TRUE,INT_MIN);
    if(!ListView_GetItemCount(hList)) return;
    int row=ListView_GetNextItem(hList,-1,LVNI_SELECTED);
    if(row<0) row=0;
    SetFocus(hList);
    moveCatalogSelection(row);
}

static void showShortcuts(HWND window) {
    DialogBoxParamW(instance,MAKEINTRESOURCEW(310),window,shortcutDialog,0);
}

static void focusSearch(void) {
    if(showImportWelcome()){SetFocus(hImport);return;}
    if(compactDetail()) inspectCompact(FALSE);
    SetFocus(hQuery);
    SendMessageW(hQuery, EM_SETSEL, 0, -1);
}

static void copyDetail(HWND window, BOOL idOnly) {
    const wchar_t *text=NULL;
    wchar_t unknownId[24];
    if(selected>=0) text=idOnly?skins[selected].id:skins[selected].detail;
    else if(idOnly) {
        int value=rowValue(ListView_GetNextItem(hList,-1,LVNI_SELECTED));
        if(value>=SKIN_COUNT&&(unsigned)(value-SKIN_COUNT)<unmatchedCount) {
            swprintf(unknownId,ARRAYSIZE(unknownId),L"%u",unmatched[value-SKIN_COUNT]);
            text=unknownId;
        }
    }
    if(!text) return;

    size_t bytes=(wcslen(text)+1)*sizeof(wchar_t);
    HGLOBAL mem=GlobalAlloc(GMEM_MOVEABLE,bytes);
    if(!mem) return;
    void *p=GlobalLock(mem);
    if(!p){GlobalFree(mem);return;}
    memcpy(p,text,bytes);
    GlobalUnlock(mem);
    BOOL copied=FALSE;
    if(OpenClipboard(window)){
        if(EmptyClipboard()) copied=SetClipboardData(CF_UNICODETEXT,mem)!=NULL;
        CloseClipboard();
    }
    if(!copied){
        GlobalFree(mem);
        MessageBoxW(window,L"暂时无法写入剪贴板，请重试。",L"复制",MB_OK|MB_ICONINFORMATION);
        return;
    }
    SetWindowTextW(hCopy,idOnly?L"已复制 ID":L"已复制");
    SetTimer(window,2,1400,NULL);
}

static HMENU createActionMenu(void) {
    HMENU menu=CreatePopupMenu();
    if(menu&&darkMode){
        MENUINFO style={.cbSize=sizeof(style),.fMask=MIM_BACKGROUND,.hbrBack=whiteBrush};
        SetMenuInfo(menu,&style);
    }
    return menu;
}

static void appendAction(HMENU menu,UINT id,MSAAMENUINFO *item) {
    if(darkMode) AppendMenuW(menu,MF_OWNERDRAW,id,(LPCWSTR)item);
    else AppendMenuW(menu,MF_STRING,id,item->pszWText);
}

static void showThemeOptions(HWND window) {
    HMENU menu=createActionMenu();
    if(!menu) return;
    static wchar_t automatic[]=L"跟随系统", light[]=L"浅色", dark[]=L"深色";
    MSAAMENUINFO items[]={{MSAA_MENU_SIG,ARRAYSIZE(automatic)-1,automatic},
        {MSAA_MENU_SIG,ARRAYSIZE(light)-1,light},{MSAA_MENU_SIG,ARRAYSIZE(dark)-1,dark}};
    for(unsigned i=0;i<ARRAYSIZE(items);i++) appendAction(menu,ID_THEME_AUTO+i,&items[i]);
    CheckMenuRadioItem(menu,ID_THEME_AUTO,ID_THEME_DARK,followSystemTheme?ID_THEME_AUTO:darkMode?ID_THEME_DARK:ID_THEME_LIGHT,MF_BYCOMMAND);
    RECT anchor;GetWindowRect(IsWindowVisible(hThemeOptions)?hThemeOptions:hAppearance,&anchor);
    UINT command=TrackPopupMenu(menu,TPM_RIGHTBUTTON|TPM_RETURNCMD|TPM_BOTTOMALIGN,anchor.left,anchor.top,0,window,NULL);
    DestroyMenu(menu);
    if(command) chooseAppearance(window,command);
}

static BOOL themedAction(UINT id) {
    return id==ID_COPY||id==ID_COPY_ID||(id>=ID_THEME_AUTO&&id<=ID_THEME_DARK);
}

static void showSkinMenu(HWND window, LPARAM position) {
    POINT point={GET_X_LPARAM(position),GET_Y_LPARAM(position)};
    int row=ListView_GetNextItem(hList,-1,LVNI_SELECTED);
    if(point.x==-1&&point.y==-1) {
        RECT bounds;
        if(row<0||!ListView_GetItemRect(hList,row,&bounds,LVIR_BOUNDS)) return;
        point=(POINT){bounds.left+px(20),bounds.bottom};
        ClientToScreen(hList,&point);
    } else {
        LVHITTESTINFO hit={.pt=point};
        ScreenToClient(hList,&hit.pt);
        row=ListView_SubItemHitTest(hList,&hit);
    }
    int value=rowValue(row);
    if(value<0) return;
    ListView_SetItemState(hList,row,LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED);
    SetFocus(hList);
    HMENU menu=createActionMenu();
    if(!menu) return;
    static wchar_t copyText[]=L"复制皮肤信息",copyId[]=L"复制皮肤 ID";
    MSAAMENUINFO items[]={{MSAA_MENU_SIG,ARRAYSIZE(copyText)-1,copyText},{MSAA_MENU_SIG,ARRAYSIZE(copyId)-1,copyId}};
    for(int i=value<SKIN_COUNT?0:1;i<2;i++) appendAction(menu,i==0?ID_COPY:ID_COPY_ID,&items[i]);
    UINT command=TrackPopupMenu(menu,TPM_RIGHTBUTTON|TPM_RETURNCMD,point.x,point.y,0,window,NULL);
    DestroyMenu(menu);
    if(command) copyDetail(window,command==ID_COPY_ID);
}
static int windowDpi(HWND window) {
    typedef UINT (WINAPI *WindowDpi)(HWND);
    WindowDpi getDpi=(WindowDpi)(void *)GetProcAddress(GetModuleHandleW(L"user32.dll"),"GetDpiForWindow");
    UINT dpi=getDpi?getDpi(window):0;
    if(dpi) return (int)dpi;
    HDC dc=GetDC(window);
    int fallback=GetDeviceCaps(dc,LOGPIXELSY);
    ReleaseDC(window,dc);
    return fallback>0?fallback:96;
}

static BOOL CALLBACK refreshControlFont(HWND control,LPARAM unused) {
    (void)unused;
    HFONT value=font;
    if(control==hTitle) value=titleFont;
    else if(control==hResultsLabel||control==hDetailLabel||control==hEmptyTitle) value=sectionFont;
    else if(control==hClientStatus||control==hImportStamp||control==hResultCount||
            control==hTierLabel||control==hOwnershipLabel||control==hFilterHelp||control==hSortLabel) value=smallFont;
    else if(isFilterChoice(GetDlgCtrlID(control))) value=boldFont;
    SendMessageW(control,WM_SETFONT,(WPARAM)value,FALSE);
    return TRUE;
}

static BOOL createUiFonts(HWND window) {
    HFONT *slots[]={&font,&titleFont,&boldFont,&smallFont,&sectionFont,&iconFont};
    const int sizes[]={15,26,14,12,17,16};
    const int weights[]={FW_NORMAL,FW_BOLD,FW_SEMIBOLD,FW_NORMAL,FW_SEMIBOLD,FW_NORMAL};
    HFONT old[ARRAYSIZE(slots)],next[ARRAYSIZE(slots)];
    for(size_t i=0;i<ARRAYSIZE(slots);i++){
        old[i]=*slots[i];
        const wchar_t *face=slots[i]==&iconFont?L"Segoe MDL2 Assets":L"Microsoft YaHei UI";
        next[i]=CreateFontW(-px(sizes[i]),0,0,0,weights[i],FALSE,FALSE,FALSE,DEFAULT_CHARSET,
                            OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,face);
        if(!next[i]){
            while(i>0) DeleteObject(next[--i]);
            return FALSE;
        }
    }
    for(size_t i=0;i<ARRAYSIZE(slots);i++) *slots[i]=next[i];
    EnumChildWindows(window,refreshControlFont,0);
    for(size_t i=0;i<ARRAYSIZE(slots);i++) if(old[i]) DeleteObject(old[i]);
    return TRUE;
}

static void resizeListRows(void) {
    HIMAGELIST next=ImageList_Create(1,px(36),ILC_COLOR32,1,1);
    if(!next) return;
    ListView_SetImageList(hList,next,LVSIL_SMALL);
    if(rowSpacing) ImageList_Destroy(rowSpacing);
    rowSpacing=next;
}

static void changeWindowDpi(HWND window,int dpi,const RECT *suggested) {
    if(dpi<=0||!suggested) return;
    int prior=scale;
    int top=ListView_GetTopIndex(hList), scroll=detailScroll;
    completeGroupMotion();
    scale=dpi;
    if(!createUiFonts(window)){scale=prior;return;}
    resizeListRows();
    SendMessageW(hQuery,EM_SETMARGINS,EC_LEFTMARGIN|EC_RIGHTMARGIN,MAKELPARAM(px(2),px(8)));
    SendMessageW(hProfiles,CB_SETITEMHEIGHT,(WPARAM)-1,px(23));
    SendMessageW(hProfiles,CB_SETITEMHEIGHT,0,px(25));
    SendMessageW(hCollectionSort,CB_SETITEMHEIGHT,(WPARAM)-1,px(23));
    SendMessageW(hCollectionSort,CB_SETITEMHEIGHT,0,px(25));
    measureCatalogColumns();
    SetWindowPos(window,NULL,suggested->left,suggested->top,suggested->right-suggested->left,
                 suggested->bottom-suggested->top,SWP_NOZORDER|SWP_NOACTIVATE);
    layout(window);
    scrollCatalogTo(top);
    detailScroll=MulDiv(scroll,dpi,prior);
    for(size_t i=0;i<ARRAYSIZE(browsePages);i++)
        browsePages[i].detailTop=MulDiv(browsePages[i].detailTop,dpi,prior);
    measureDetail(hDetail);
    RedrawWindow(window,NULL,NULL,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN);
}

static LRESULT CALLBACK procedure(HWND window,UINT msg,WPARAM wp,LPARAM lp){
 switch(msg){
 case WM_LBUTTONDOWN:{
  RECT bounds;GetClientRect(window,&bounds);
  PageLayout p=pageLayout(bounds);
  RECT input={p.searchLeft,p.searchTop,p.end-px(185),p.searchTop+px(48)};
  POINT point={GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
  if(!showImportWelcome()&&PtInRect(&input,point)){SetFocus(hQuery);return 0;}
  break;
 }
 case WM_ERASEBKGND:return 1;
 case WM_PAINT:paintWindow(window);return 0;
 case WM_DRAWITEM:{
  DRAWITEMSTRUCT *item=(DRAWITEMSTRUCT*)lp;
  if(item->CtlType==ODT_MENU&&themedAction(item->itemID)) drawPopupItem(item);
  else if(item->CtlType==ODT_BUTTON) drawButton(item);
  else if(item->CtlID==ID_PROFILES||item->CtlID==ID_COLLECTION_SORT) drawProfileItem(item);
  else break;
  return TRUE;
 }
 case WM_MEASUREITEM:{
  MEASUREITEMSTRUCT *item=(MEASUREITEMSTRUCT*)lp;
  if(item->CtlType==ODT_MENU&&themedAction(item->itemID)){
   item->itemWidth=px(144);item->itemHeight=px(36);return TRUE;
  }
  if(item->CtlID!=ID_PROFILES&&item->CtlID!=ID_COLLECTION_SORT) break;
  item->itemHeight=px(25);
  return TRUE;
 }
 case WM_CTLCOLORSTATIC:{
  HDC dc=(HDC)wp;HWND ctl=(HWND)lp;
  BOOL mutedPanel=ctl==hClientStatus||ctl==hImportStamp||ctl==hEmptyText||
                  ctl==hTierLabel||ctl==hOwnershipLabel||ctl==hFilterHelp||ctl==hSortLabel;
  SetBkMode(dc,TRANSPARENT);
  SetTextColor(dc,mutedPanel||ctl==hResultCount?C_MUTED:C_TEXT);
  return (LRESULT)(mutedPanel||ctl==hEmptyTitle?whiteBrush:pageBrush);
 }
 case WM_CTLCOLORLISTBOX:case WM_CTLCOLOREDIT:SetTextColor((HDC)wp,C_TEXT);SetBkColor((HDC)wp,C_SURFACE);return (LRESULT)whiteBrush;
 case WM_CREATE:{
  scale=windowDpi(window);
  if(!createUiFonts(window)) return -1;
  hRailToggle=control(window,L"BUTTON",L"折叠侧栏",WS_TABSTOP,ID_RAIL_TOGGLE,0);
  hArchive=control(window,L"BUTTON",L"皮肤图鉴",WS_TABSTOP,ID_ARCHIVE,0);
  hPersonal=control(window,L"BUTTON",L"我的皮肤",WS_TABSTOP,ID_PERSONAL,0);
  hTitle=control(window,L"STATIC",L"皮肤图鉴",SS_LEFT|SS_CENTERIMAGE,0,0);SendMessageW(hTitle,WM_SETFONT,(WPARAM)titleFont,TRUE);
  hQuery=control(window,L"EDIT",L"",WS_TABSTOP|ES_AUTOHSCROLL,ID_QUERY,0);
  SetWindowSubclass(hQuery,queryInputProc,1,0);
  SendMessageW(hQuery,EM_SETMARGINS,EC_LEFTMARGIN|EC_RIGHTMARGIN,MAKELPARAM(px(2),px(8)));
  SendMessageW(hQuery,EM_SETLIMITTEXT,500,0);
  hSearchFocus=control(window,L"BUTTON",L"定位搜索框（Ctrl+F）",0,ID_SEARCH_FOCUS,0);
  hClear=control(window,L"BUTTON",L"清空",WS_TABSTOP,ID_CLEAR,0);
  hFilter=control(window,L"BUTTON",L"筛选 ▾",WS_TABSTOP,ID_FILTER,0);
  createFilterBar(window);
  hClientLink=control(window,L"BUTTON",L"正在检测",WS_TABSTOP,ID_CLIENT_LINK,0);
  hAppearance=control(window,L"BUTTON",L"切换深色",WS_TABSTOP,ID_APPEARANCE,0);
  hThemeOptions=control(window,L"BUTTON",L"外观选项",WS_TABSTOP,ID_THEME_OPTIONS,0);
  hUpdate=control(window,L"BUTTON",L"更新设置",WS_TABSTOP,ID_UPDATE,0);
  hResultsLabel=control(window,L"STATIC",L"查询结果",SS_LEFT|SS_CENTERIMAGE,0,0);SendMessageW(hResultsLabel,WM_SETFONT,(WPARAM)sectionFont,TRUE);
  hResultCount=control(window,L"STATIC",L"",SS_LEFT|SS_ENDELLIPSIS|SS_CENTERIMAGE,0,0);SendMessageW(hResultCount,WM_SETFONT,(WPARAM)smallFont,TRUE);
  hList=control(window,WC_LISTVIEWW,L"",WS_TABSTOP|LVS_REPORT|LVS_SINGLESEL|LVS_SHOWSELALWAYS|LVS_SHAREIMAGELISTS,ID_RESULTS,0);
  ListView_SetExtendedListViewStyle(hList,LVS_EX_FULLROWSELECT|LVS_EX_DOUBLEBUFFER|LVS_EX_INFOTIP);
  resizeListRows();
  const wchar_t *names[]={L"英雄与皮肤",L"英雄",L"品质",L"国服售价"};
  for(size_t c=0;c<ARRAYSIZE(names);c++){LVCOLUMNW col={0};col.mask=LVCF_TEXT|LVCF_WIDTH|LVCF_SUBITEM;col.pszText=(LPWSTR)names[c];col.cx=px(120);col.iSubItem=c;ListView_InsertColumn(hList,c,&col);}
  SetWindowSubclass(ListView_GetHeader(hList),headerSubclass,1,0);
  SetWindowSubclass(hList,catalogHoverProc,1,0);
  hDetailLabel=control(window,L"STATIC",L"皮肤详情",SS_LEFT|SS_ENDELLIPSIS|SS_CENTERIMAGE,0,0);SendMessageW(hDetailLabel,WM_SETFONT,(WPARAM)sectionFont,TRUE);
  hSplash=control(window,L"BUTTON",L"查看原画",WS_TABSTOP,ID_SPLASH,0);
  hCopy=control(window,L"BUTTON",L"复制表格",WS_TABSTOP,ID_COPY,0);
  hDetail=control(window,L"LoLSkinDetailsTable",L"",WS_TABSTOP|WS_VSCROLL|WS_CLIPCHILDREN,0,0);
  for(unsigned i=0;i<ARRAYSIZE(hLeader);i++){
   hLeader[i]=control(hDetail,L"BUTTON",L"",WS_TABSTOP|BS_NOTIFY,ID_HERO_SHORTCUT+(int)i,0);
   showControl(hLeader[i],FALSE);
  }
  hInspect=control(window,L"BUTTON",L"查看概览",WS_TABSTOP,ID_INSPECT,0);
  hBack=control(window,L"BUTTON",L"返回列表",WS_TABSTOP,ID_BACK,0);
  hEmptyTitle=control(window,L"STATIC",L"",SS_CENTER|SS_CENTERIMAGE,0,0);
  SendMessageW(hEmptyTitle,WM_SETFONT,(WPARAM)sectionFont,TRUE);
  hEmptyText=control(window,L"STATIC",L"",SS_CENTER,0,0);
  hEmptyAction=control(window,L"BUTTON",L"清空搜索",WS_TABSTOP,ID_EMPTY_ACTION,0);
  hDivider=control(window,L"LoLSkinPaneDivider",L"调整列表和详情宽度",WS_TABSTOP,0,0);
  hClientStatus=control(window,L"STATIC",L"正在检测客户端…",SS_LEFT|SS_ENDELLIPSIS|SS_CENTERIMAGE,0,0);
  SendMessageW(hClientStatus,WM_SETFONT,(WPARAM)smallFont,TRUE);
  hImportStamp=control(window,L"STATIC",L"",SS_LEFT|SS_ENDELLIPSIS|SS_CENTERIMAGE,0,0);
  SendMessageW(hImportStamp,WM_SETFONT,(WPARAM)smallFont,TRUE);
  hProfiles=control(window,L"COMBOBOX",L"",CBS_DROPDOWNLIST|CBS_OWNERDRAWFIXED|CBS_HASSTRINGS|WS_TABSTOP|WS_VSCROLL,ID_PROFILES,0);
  SendMessageW(hProfiles,CB_SETITEMHEIGHT,(WPARAM)-1,px(23));
  SetWindowSubclass(hProfiles,profileFrameProc,1,0);
  hImport=control(window,L"BUTTON",L"从客户端导入",WS_TABSTOP,ID_IMPORT,0);
  hCollectionOverview=control(window,L"BUTTON",L"收藏概览",WS_TABSTOP,ID_COLLECTION_OVERVIEW,0);
  HWND buttons[]={hRailToggle,hArchive,hPersonal,hClientLink,hAppearance,hThemeOptions,hUpdate,hSearchFocus,hFilter,hClear,hSplash,hCopy,hImport,hCollectionOverview,hEmptyAction,hInspect,hBack,hLeader[0],hLeader[1],hLeader[2]};
  static ButtonMotion motions[ARRAYSIZE(buttons)];
  motionPreference();
  for(size_t i=0;i<ARRAYSIZE(buttons);i++)SetWindowSubclass(buttons[i],buttonSubclass,1,(DWORD_PTR)&motions[i]);
  hTooltip=CreateWindowExW(WS_EX_TOPMOST,TOOLTIPS_CLASSW,NULL,WS_POPUP|TTS_ALWAYSTIP|TTS_NOPREFIX,
                               CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,window,NULL,instance,NULL);
  HWND tooltip=hTooltip;
  if(tooltip){
   addTooltip(tooltip,hRailToggle,L"展开或折叠侧栏（Ctrl+B）");
   addTooltip(tooltip,hArchive,L"皮肤图鉴（Ctrl+1）");
   addTooltip(tooltip,hPersonal,L"我的皮肤（Ctrl+2）");
   addTooltip(tooltip,hClientLink,LPSTR_TEXTCALLBACKW);
   addTooltip(tooltip,hAppearance,L"切换深浅色。右键或 Alt+↓ 打开外观选项");
   addTooltip(tooltip,hThemeOptions,L"跟随系统、浅色或深色");
   addTooltip(tooltip,hUpdate,L"更新设置");
   addTooltip(tooltip,hSearchFocus,L"Ctrl+F 定位搜索框，回车或 ↓ 进入结果，F1 查看快捷键");
   addTooltip(tooltip,hClear,L"清空搜索（Esc）");
   addTooltip(tooltip,hFilter,L"按皮肤品质或当前收藏的拥有状态筛选");
   addTooltip(tooltip,hClientStatus,LPSTR_TEXTCALLBACKW);
   addTooltip(tooltip,hProfiles,LPSTR_TEXTCALLBACKW);
   for(unsigned i=0;i<ARRAYSIZE(hLeader);i++) addTooltip(tooltip,hLeader[i],LPSTR_TEXTCALLBACKW);
   addTooltip(tooltip,hCollectionOverview,L"查看当前收藏或筛选结果的品质分布");
   addTooltip(tooltip,hImport,L"读取当前登录的英雄联盟账号的永久皮肤");
   addTooltip(tooltip,hSplash,L"跳到所选皮肤的原画");
   addTooltip(tooltip,hCopy,L"复制选中皮肤的信息（Ctrl+Shift+C）");
   addTooltip(tooltip,hDivider,L"拖动调整宽度，双击恢复默认");
  }
  applyPalette(window);
  loadPortraits();
  groupCatalog();
  measureCatalogColumns();
  railCollapsed=settingsFile[0]&&GetPrivateProfileIntW(L"Interface",L"CompactSidebar",0,settingsFile)!=0;
  SetWindowTextW(hRailToggle,railCollapsed?L"展开侧栏":L"折叠侧栏");
  refreshProfiles(NULL,TRUE);navigate(window,FALSE);SetFocus(hQuery);
  SetTimer(window,4,700,NULL);SetTimer(window,5,8000,NULL);startClientJob(window,FALSE);return 0;
 }
 case WM_DPICHANGED:changeWindowDpi(window,HIWORD(wp),(const RECT*)lp);return 0;
 case WM_SETTINGCHANGE:
  motionPreference();
  if(followSystemTheme&&hAppearance){
   BOOL next=systemDarkTheme();
   if(darkMode!=next){darkMode=next;applyPalette(window);}
  }
  break;
 case WM_WINDOWPOSCHANGED:
  if(IsWindowVisible(window)&&!IsIconic(window)&&!IsZoomed(window)) GetWindowRect(window,&normalWindow);
  break;
 case WM_SIZE:
  if(wp==SIZE_MAXIMIZED) windowWasMaximized=TRUE;
  else if(wp==SIZE_RESTORED) windowWasMaximized=FALSE;
  if(hList) layout(window);
  return 0;
 case WM_CONTEXTMENU:
  if((HWND)wp==hList){showSkinMenu(window,lp);return 0;}
  if((HWND)wp==hAppearance||(HWND)wp==hThemeOptions){showThemeOptions(window);return 0;}
  break;
 case WM_CLOSE:saveWindowState();break;
 case WM_GETMINMAXINFO:{
  MONITORINFO monitor={.cbSize=sizeof(monitor)};
  HMONITOR screen=MonitorFromWindow(window,MONITOR_DEFAULTTONEAREST);
  if(!GetMonitorInfoW(screen,&monitor)) break;
  int width=monitor.rcWork.right-monitor.rcWork.left;
  int height=monitor.rcWork.bottom-monitor.rcWork.top;
  MINMAXINFO *limits=(MINMAXINFO*)lp;
  limits->ptMinTrackSize.x=width<px(640)?width:px(640);
  limits->ptMinTrackSize.y=height<px(580)?height:px(580);
  return 0;
 }
 case WM_COMMAND:
  if(LOWORD(wp)==ID_QUERY&&(HIWORD(wp)==EN_SETFOCUS||HIWORD(wp)==EN_KILLFOCUS)){InvalidateRect(window,NULL,FALSE);return 0;}
  if(LOWORD(wp)==ID_QUERY&&HIWORD(wp)==EN_CHANGE){
   if(compactDetail()) inspectCompact(FALSE);
   updateSearchActions();
   if(!queryComposing) SetTimer(window,1,160,NULL);
   return 0;
  }
  if(LOWORD(wp)==ID_CLEAR){SetWindowTextW(hQuery,L"");KillTimer(window,1);renderCatalog(TRUE,INT_MIN);SetFocus(hQuery);return 0;}
  if(LOWORD(wp)==ID_EMPTY_ACTION){
   if(emptyState==EMPTY_PROFILE&&profileCount){
    SetFocus(hProfiles);SendMessageW(hProfiles,CB_SHOWDROPDOWN,TRUE,0);return 0;
   }
   if(emptyState==EMPTY_FILTER){
    resetFilters();
   } else if(emptyState==EMPTY_QUERY){
    if(personalPage){
     wchar_t query[ARRAYSIZE(appliedQuery)];
     GetWindowTextW(hQuery,query,ARRAYSIZE(query));
     navigate(window,FALSE);
     SetWindowTextW(hQuery,query);
    } else SetWindowTextW(hQuery,L"");
   } else return 0;
   KillTimer(window,1);renderCatalog(TRUE,INT_MIN);SetFocus(hQuery);return 0;
  }
  if(LOWORD(wp)==ID_COLLECTION_OVERVIEW&&personalPage&&emptyState==RESULTS_AVAILABLE){
   int row=ListView_GetNextItem(hList,-1,LVNI_SELECTED);
   if(row>=0){ListView_SetItemState(hList,row,0,LVIS_SELECTED);}
   else SendMessageW(hDetail,DETAIL_REFRESH,0,0);
   if(compactWindow) inspectCompact(TRUE);
   else SetFocus(hDetail);
   return 0;
  }
  if(LOWORD(wp)==ID_INSPECT||LOWORD(wp)==ID_BACK){inspectCompact(LOWORD(wp)==ID_INSPECT);return 0;}
  if(LOWORD(wp)==ID_FILTER){
   if(showImportWelcome()) return 0;
   inspecting=FALSE;
   filtersOpen=!filtersOpen;updateFilterCaption();layout(window);return 0;
  }
  if((isFilterChoice(LOWORD(wp))||LOWORD(wp)==ID_RESET_FILTERS)&&HIWORD(wp)==BN_CLICKED){
   applyFilterChoice(window,LOWORD(wp));return 0;
  }
  if(LOWORD(wp)==ID_SPLASH&&selected>=0&&currentSplash){
   SetFocus(hDetail);
   closeDetailSelection(hDetail);
   scrollDetail(hDetail,splashLabel.top-px(10));
   return 0;
  }
  if(LOWORD(wp)==ID_COPY){copyDetail(window,FALSE);return 0;}
  if(LOWORD(wp)==ID_APPEARANCE){chooseAppearance(window,darkMode?ID_THEME_LIGHT:ID_THEME_DARK);return 0;}
  if(LOWORD(wp)==ID_THEME_OPTIONS){showThemeOptions(window);return 0;}
  if(LOWORD(wp)>=ID_THEME_AUTO&&LOWORD(wp)<=ID_THEME_DARK){chooseAppearance(window,LOWORD(wp));return 0;}
  if(LOWORD(wp)==ID_UPDATE){showUpdateSettings(window);return 0;}
  if(LOWORD(wp)==ID_IMPORT){startClientJob(window,TRUE);return 0;}
  if(LOWORD(wp)==ID_SEARCH_FOCUS){focusSearch();return 0;}
  if(LOWORD(wp)==ID_RAIL_TOGGLE){
   if(compactWindow) compactRailExpanded=!compactRailExpanded;
   else railCollapsed=!railCollapsed;
   SetWindowTextW(hRailToggle,railIsCollapsed()?L"展开侧栏":L"折叠侧栏");
   if(!compactWindow&&ensureSettingsFolder())
    WritePrivateProfileStringW(L"Interface",L"CompactSidebar",railCollapsed?L"1":L"0",settingsFile);
   layout(window);
   return 0;
  }
  if(LOWORD(wp)==ID_ARCHIVE||LOWORD(wp)==ID_PERSONAL||LOWORD(wp)==ID_CLIENT_LINK){
   BOOL personal=LOWORD(wp)!=ID_ARCHIVE;
   if(personal!=personalPage) navigate(window,personal);
   return 0;
  }
  if(LOWORD(wp)==ID_COLLECTION_SORT&&HIWORD(wp)==CBN_SELCHANGE){
   int choice=(int)SendMessageW(hCollectionSort,CB_GETCURSEL,0,0);
   if(!personalPage||choice<0||choice>SORT_PROGRESS||choice==collectionSort) return 0;
   int value=rowValue(ListView_GetNextItem(hList,-1,LVNI_SELECTED));
   collectionSort=choice;
   orderCollection();
   renderCatalog(FALSE,value);
   int row=ListView_GetNextItem(hList,-1,LVNI_SELECTED);
   if(row>=0) ListView_EnsureVisible(hList,row,FALSE);
   else scrollCatalogTo(0);
   wchar_t pref[]={(wchar_t)(L'0'+choice),0};
   if(ensureSettingsFolder()) WritePrivateProfileStringW(L"Interface",L"CollectionSort",pref,settingsFile);
   return 0;
  }
  if(LOWORD(wp)==ID_PROFILES&&HIWORD(wp)==CBN_SELCHANGE){
   inspecting=FALSE;
   LRESULT item=SendMessageW(hProfiles,CB_GETCURSEL,0,0);
   LRESULT i=SendMessageW(hProfiles,CB_GETITEMDATA,(WPARAM)item,0);
   changeCollection(item>0&&i>=0&&(unsigned)i<profileCount?profiles[i].key:NULL);
   return 0;
  }
  break;
 case WM_NOTIFY:{
  NMHDR *hdr=(NMHDR*)lp;
  if(hdr->code==NM_CUSTOMDRAW&&isFilterChoice((UINT)hdr->idFrom)) return paintFilterChoice((NMCUSTOMDRAW*)lp);
  if(hdr->code==TTN_GETDISPINFOW&&
     (hdr->idFrom==(UINT_PTR)hClientStatus||hdr->idFrom==(UINT_PTR)hProfiles)){
   static wchar_t fullText[256];
   GetWindowTextW((HWND)hdr->idFrom,fullText,ARRAYSIZE(fullText));
   ((NMTTDISPINFOW*)lp)->lpszText=fullText;return 0;
  }
  if(hdr->code==TTN_GETDISPINFOW&&hdr->idFrom==(UINT_PTR)hClientLink){
   NMTTDISPINFOW *tip=(NMTTDISPINFOW*)lp;
   wchar_t status[48];
   GetWindowTextW(hClientLink,status,ARRAYSIZE(status));
   swprintf(tip->szText,ARRAYSIZE(tip->szText),L"%ls · 点击打开我的皮肤",status);
   tip->lpszText=tip->szText;
   return 0;
  }
  if(hdr->idFrom!=ID_RESULTS)break;
  if(hdr->code==NM_CUSTOMDRAW)return drawResult((NMLVCUSTOMDRAW*)lp);
  if(rebuilding)break;
  if(hdr->code==LVN_ENDSCROLL){updateScrollHeading();return 0;}
  if(hdr->code==LVN_GETINFOTIPW){catalogNameTip((NMLVGETINFOTIPW*)lp);return 0;}
  if(hdr->code==LVN_ITEMCHANGED){
   NMLISTVIEW *change=(NMLISTVIEW*)lp;
   if((change->uOldState^change->uNewState)&LVIS_SELECTED){
    showSelected();
    if(change->uNewState&LVIS_SELECTED)selectionFeedback(window);
   }
  }
  if(hdr->code==NM_CLICK){
   int row=((NMITEMACTIVATE*)lp)->iItem;
   int value=rowValue(row);
   if(value!=INT_MIN){
    if(compactWindow&&value>=0) inspectCompact(TRUE);
    else toggleHero(row,value,0);
    selectionFeedback(window);
   }
  }
  if(hdr->code==LVN_KEYDOWN){
   WORD key=((NMLVKEYDOWN*)lp)->wVKey;
   if(key==VK_RETURN||key==VK_SPACE||key==VK_LEFT||key==VK_RIGHT){
    handleCatalogKey(window,key);
   }
  }
  break;
 }
 case WM_TIMER:
  switch(wp){
   case 1:KillTimer(window,1);if(!queryComposing) renderCatalog(TRUE,INT_MIN);break;
   case 2:KillTimer(window,2);SetWindowTextW(hCopy,L"复制表格");break;
   case 3:pollUpdateCheck(window);break;
   case 4:KillTimer(window,4);startUpdateCheck(window,0);break;
   case 5:startClientJob(window,FALSE);break;
   case 6:pollClientJob(window);break;
   case 7:redrawSelectionFeedback(window);break;
   case GROUP_MOTION_TIMER:groupMotionTick();break;
  }
  return 0;
 case WM_DESTROY:if(splashBitmap) DeleteObject(splashBitmap);if(portraitsDC) DeleteDC(portraitsDC);if(portraitsBitmap) DeleteObject(portraitsBitmap);if(clientThread)CloseHandle(clientThread);if(updateThread)CloseHandle(updateThread);DeleteObject(font);DeleteObject(titleFont);DeleteObject(boldFont);DeleteObject(smallFont);DeleteObject(sectionFont);DeleteObject(iconFont);for(unsigned i=0;i<2;i++){if(pageColors[i]) DeleteObject(pageColors[i]);if(surfaceColors[i]) DeleteObject(surfaceColors[i]);}if(rowSpacing)ImageList_Destroy(rowSpacing);PostQuitMessage(0);return 0;
 }
 return DefWindowProcW(window,msg,wp,lp);
}
int WINAPI wWinMain(HINSTANCE app,HINSTANCE previous,LPWSTR cmd,int show){
 (void)previous;(void)cmd;instance=app;
 INITCOMMONCONTROLSEX controls={sizeof(controls),ICC_LISTVIEW_CLASSES|ICC_BAR_CLASSES};InitCommonControlsEx(&controls);
 WNDCLASSEXW cls={0};cls.cbSize=sizeof(cls);cls.lpfnWndProc=procedure;cls.hInstance=app;cls.lpszClassName=L"LoLSkinQueryOfflineV1";cls.hCursor=LoadCursorW(NULL,IDC_ARROW);cls.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);cls.hIcon=LoadIconW(app,MAKEINTRESOURCEW(1));cls.hIconSm=cls.hIcon;RegisterClassExW(&cls);
 WNDCLASSEXW details={0};details.cbSize=sizeof(details);details.lpfnWndProc=detailProcedure;details.hInstance=app;details.lpszClassName=L"LoLSkinDetailsTable";details.hCursor=LoadCursorW(NULL,IDC_ARROW);RegisterClassExW(&details);
 WNDCLASSEXW divider={.cbSize=sizeof(divider),.style=CS_DBLCLKS,.lpfnWndProc=dividerProcedure,
                      .hInstance=app,.lpszClassName=L"LoLSkinPaneDivider",.hCursor=LoadCursorW(NULL,IDC_SIZEWE)};
 RegisterClassExW(&divider);
 HDC dc=GetDC(NULL);scale=GetDeviceCaps(dc,LOGPIXELSY);ReleaseDC(NULL,dc);
 loadUpdateSettings();
 UINT preference=settingsFile[0]?GetPrivateProfileIntW(L"Interface",L"DarkMode",2,settingsFile):2;
 followSystemTheme=preference==2;
 darkMode=followSystemTheme?systemDarkTheme():preference!=0;
 if(settingsFile[0]) listShare=clamp((int)GetPrivateProfileIntW(L"Interface",L"ListShare",DEFAULT_LIST_SHARE,settingsFile),0,FULL_PANE_SHARE);
 RECT workspace={0,0,GetSystemMetrics(SM_CXSCREEN),GetSystemMetrics(SM_CYSCREEN)};
 SystemParametersInfoW(SPI_GETWORKAREA,0,&workspace,0);
 int initialScale=scale;
 RECT bounds=savedWindowBounds(workspace);
 HWND window=CreateWindowExW(0,cls.lpszClassName,L"英雄联盟 · 皮肤图鉴 v" APP_VERSION_W,
     WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,bounds.left,bounds.top,bounds.right-bounds.left,bounds.bottom-bounds.top,
     NULL,NULL,app,NULL);
 if(!window)return 1;
 if(initialScale!=scale){
  bounds=savedWindowBounds(workspace);
  SetWindowPos(window,NULL,bounds.left,bounds.top,bounds.right-bounds.left,bounds.bottom-bounds.top,SWP_NOZORDER|SWP_NOACTIVATE);
 }
 normalWindow=bounds;
 if(settingsFile[0]&&GetPrivateProfileIntW(L"Window",L"Maximized",0,settingsFile)&&
    (show==SW_SHOWNORMAL||show==SW_SHOWDEFAULT)) show=SW_SHOWMAXIMIZED;
 ShowWindow(window,show);
 UpdateWindow(window);
 MSG msg={0};
 while(GetMessageW(&msg,NULL,0,0)>0){
  if(msg.message==WM_SYSKEYDOWN&&msg.wParam==VK_DOWN&&GetFocus()==hAppearance){
   SendMessageW(window,WM_COMMAND,ID_THEME_OPTIONS,0);continue;
  }
  if(msg.message==WM_KEYDOWN&&msg.wParam==VK_F1&&!queryComposing){
   showShortcuts(window);
   continue;
  }
  if(msg.message==WM_KEYDOWN&&(GetKeyState(VK_CONTROL)&0x8000)){
   UINT command=0;
   switch(msg.wParam){
   case 'F':command=ID_SEARCH_FOCUS;break;
   case 'B':command=ID_RAIL_TOGGLE;break;
   case '1':command=ID_ARCHIVE;break;
   case '2':command=ID_PERSONAL;break;
   case 'C':if(GetKeyState(VK_SHIFT)&0x8000)command=ID_COPY;break;
   }
   if(command){
    SendMessageW(window,WM_COMMAND,command,0);
    continue;
   }
  }
  if(msg.message==WM_KEYDOWN&&GetFocus()==hQuery&&!queryComposing&&
     (msg.wParam==VK_RETURN||msg.wParam==VK_DOWN)){
   enterResults(window);
   continue;
  }
  if(msg.message==WM_KEYDOWN&&msg.wParam==VK_RETURN&&GetFocus()==hList){
   handleCatalogKey(window,VK_RETURN);
   continue;
  }
  if(msg.message==WM_KEYDOWN&&msg.wParam==VK_ESCAPE&&inspecting&&!queryComposing&&
     (GetFocus()==hDetail||IsChild(hDetail,GetFocus())||GetFocus()==hBack||GetFocus()==hCopy||GetFocus()==hSplash)){
   inspectCompact(FALSE);continue;
  }
  if(msg.message==WM_KEYDOWN&&msg.wParam==VK_ESCAPE&&filtersOpen&&
     (isFilterChoice(GetDlgCtrlID(GetFocus()))||GetFocus()==hFilter||GetFocus()==hResetFilters||
      (GetFocus()==hCollectionSort&&!SendMessageW(hCollectionSort,CB_GETDROPPEDSTATE,0,0)))){
   SetFocus(hFilter);SendMessageW(window,WM_COMMAND,ID_FILTER,0);continue;
  }
  if(msg.message==WM_KEYDOWN&&msg.wParam==VK_ESCAPE&&!queryComposing&&
     !SendMessageW(hProfiles,CB_GETDROPPEDSTATE,0,0)&&!SendMessageW(hCollectionSort,CB_GETDROPPEDSTATE,0,0)&&GetWindowTextLengthW(hQuery)){
   SendMessageW(window,WM_COMMAND,ID_CLEAR,0);
   continue;
  }
  if(!IsDialogMessageW(window,&msg)){
   TranslateMessage(&msg);
   DispatchMessageW(&msg);
  }
 }
 return (int)msg.wParam;
}
