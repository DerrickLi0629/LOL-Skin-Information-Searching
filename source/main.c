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
#include "update_config.h"
#include "runtime/library.h"
#ifndef LOL_INSTALLED
#include "skins_data.h"
#endif
#include "gallery_geometry.h"

#define ID_QUERY 101
#define ID_RESULTS 102
#define ID_CLEAR 103
#define ID_COPY 104
#define ID_SOURCE 105
#define ID_SHORTCUTS 106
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
#define ID_ART_PREVIEW 128
#define ID_PATCH_FEED 129
#define ID_HERO_SHORTCUT 130
#define ID_PATCH_SKIN 140
#define ID_FEATURE_PREV 144
#define ID_FEATURE_NEXT 145
#define ID_DETAIL_PREV 146
#define ID_DETAIL_NEXT 147
#define ID_VIEW_LIST 150
#define ID_VIEW_GRID 151
#define ID_GALLERY 152
#define ID_TOGGLE_VIEW 153
#define ID_DENSITY_DOWN 154
#define ID_DENSITY_RESET 155
#define ID_DENSITY_UP 156
#define ID_OVERVIEW_LINK 157
#define ID_GO_BACK 158
#define ID_HINT_FIRST 160
#define ID_CHART_FIRST 170
#define ID_SERIES_FIRST 180
#define ID_SERIES_NEXT 188
#define ID_TIER_FIRST 200
#define ID_OWN_FIRST 210
#define ID_RESET_FILTERS 220
#define ID_SCOPE_FIRST 260
#define ID_RELATED_FIRST 230
#define ID_RELATED_PREV 242
#define ID_RELATED_NEXT 243
#define ID_LINE_INDEX 249
#define DETAIL_REFRESH (WM_APP+1)
#define SELECTION_SETTLED (WM_APP+2)
static HWND hQuery,hList,hDetail,hTitle,hResultCount,hDetailLabel,hCopy,hClear,hFilter,hResultsLabel,hUpdate;
static HWND hGallery,hViewButtons[2],hDensity[3],hOverviewLink,hGoBack;
static void rememberLocation(BOOL series);
static void syncBackButton(void);
static void clearLocations(void);
static void goBack(HWND window);
static void drawBackButton(const DRAWITEMSTRUCT *item);
typedef struct { int skinKey,scroll,scale; BOOL hero,patch; } OverviewOrigin;
static OverviewOrigin overviewOrigin[2];
static BOOL applyPendingSearch(HWND window);
static void syncOverviewLink(void);
static BOOL galleryPreference[2];
static int galleryLevel=GALLERY_NORMAL;
static void galleryResultsChanged(BOOL reset);
static void gallerySelectionChanged(int value);
static void refreshGalleryThumbnail(int skin);
static void planListArtwork(void);
static void refreshListArtwork(int skin);
static void drawListArtwork(HDC dc,RECT area,int skin,BOOL chosen,unsigned phase,COLORREF paper);
static HWND hLineIndex,hPatchFeed,hDivider,hInspect,hBack,hSplash,hTooltip,hCollectionSort,hCollectionOverview,hClientStatus;
static void layout(HWND window);
static BOOL compactWindow,compactRailExpanded,inspecting;
static void updatePaneVisibility(BOOL arrangeToolbar);
static void inspectCompact(BOOL open);
static void updateScrollHeading(void);
static void scrollCatalogTo(int top);
static BOOL directoryOnly,filtersOpen;
static void syncFilterControls(void);
static SkinQuery displayedQuery;
typedef enum { RESULTS_AVAILABLE, EMPTY_QUERY, EMPTY_FILTER, EMPTY_PROFILE, EMPTY_COLLECTION } EmptyState;
static EmptyState emptyState;
static HWND hEmptyTitle,hEmptyText,hEmptyAction;
static void setEmptyState(EmptyState state);
static void updateSearchActions(void);
static HFONT font,titleFont,boldFont,smallFont,sectionFont,iconFont;
static HFONT displayFont,heroFont,numberFont,miniFont,unitFont;
enum { CATALOG_ROW=41 };
static HWND hArchive, hPersonal, hRailToggle, hShortcuts, hClientLink, hSearchFocus, hAppearance, hThemeOptions;
static BOOL railCollapsed, darkMode, followSystemTheme, windowWasMaximized, queryComposing;
static RECT normalWindow;
static COLORREF clientIndicator=RGB(150,164,184);
typedef enum { STATUS_NEUTRAL,STATUS_BUSY,STATUS_OK,STATUS_WARNING } CollectionTone;
static CollectionTone collectionTone;
static HBRUSH pageBrush, whiteBrush, pageColors[2],surfaceColors[2];
static BOOL personalPage;
static BOOL galleryActive(void) { return hGallery&&galleryPreference[personalPage?1:0]; }
static HWND resultControl(void) { return galleryActive()?hGallery:hList; }

/* A projection of matching skins in the current hero sort order. It also
   contains collection-only IDs which have no local image or catalog row. */
enum { RESULT_LIMIT=SKIN_COUNT+MAX_OWNED_SKINS };
static int resultOrder[RESULT_LIMIT],resultSlots[RESULT_LIMIT],resultTotal,resultHeroes;
static void updateResultHeading(void);
static void updateResultCount(int available);
static BOOL showImportWelcome(void);
static BOOL stackedAccount(int width);
static int collectionGroupProgress(int value,int *owned);
static int progressOwned,progressPossible,progressUnlisted;
static int groupPortrait(int value);
static int overviewPortrait=-1,detailPortrait=-1;
typedef struct { const wchar_t *name; int group,owned,portrait,total,art; } CollectionLeader;
static CollectionLeader leaders[3];
static unsigned leaderCount;
static HWND hLeader[3],hPatch[4],hFeatureStep[2],hChart[6];
static HWND hSeries[8],hSeriesNext,hDetailStep[2];
static void refreshDetailSteps(int skin);
static void stepDetail(BOOL forward);
static int seriesAvailable[2];
static void chooseSeries(unsigned slot);
static void browseSkinLine(const SkinLine *line);
static BOOL hasLineProfile(void);
static void eraseSearchWord(HWND input,BOOL backward);
static void openShelfResults(HWND window,const SkinLine *line,BOOL mine,int cover);
static int tierFilters[2];
static void chooseChartTier(unsigned index);
static void openFeature(unsigned slot);
static void stepFeature(int direction);
static BOOL skinIsOwned(int skin);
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
static const wchar_t *noSelectionMessage = L"展开英雄后，选择皮肤查看详情。";
static const wchar_t *detailMessage = L"选择皮肤查看详情。";
static wchar_t unknownMessage[160];
static int rowValue(int row);
static BOOL showOwnedMarker(int value);
static int px(int v){return MulDiv(v,scale,96);}
static HWND control(HWND parent,const wchar_t *cls,const wchar_t *text,DWORD style,int id,DWORD ex){
 if(!wcscmp(cls,L"BUTTON"))style|=BS_OWNERDRAW;
 HWND h=CreateWindowExW(ex,cls,text,WS_CHILD|WS_VISIBLE|WS_CLIPSIBLINGS|style,0,0,0,0,parent,(HMENU)(INT_PTR)id,instance,NULL);
 SendMessageW(h,WM_SETFONT,(WPARAM)font,TRUE);return h;
}
/* Native labels can redraw immediately on WM_SETTEXT. Wait until the
   destination header, account controls and both panes agree before showing
   their new captions. Page changes may nest while restoring a saved search. */
static unsigned pageChanges;
static void beginPageChange(void) { pageChanges++; }
static void finishPageChange(HWND owner);
static void stageCaption(HWND h,const wchar_t *text) {
    BOOL defer=pageChanges&&IsWindowVisible(h);
    if(defer) SendMessageW(h,WM_SETREDRAW,FALSE,0);
    SetWindowTextW(h,text);
    if(defer) SendMessageW(h,WM_SETREDRAW,TRUE,0);
}

static BOOL railIsCollapsed(void) { return compactWindow?!compactRailExpanded:railCollapsed; }
static void showControl(HWND h,BOOL visible) {
    if(!h) return;
    BOOL shown=(GetWindowLongPtrW(h,GWL_STYLE)&WS_VISIBLE)!=0;
    if(shown==visible) return;
    if(pageChanges){
        UINT flags=SWP_NOSIZE|SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE|SWP_NOREDRAW;
        SetWindowPos(h,NULL,0,0,0,0,flags|(visible?SWP_SHOWWINDOW:SWP_HIDEWINDOW));
    } else ShowWindow(h,visible?SW_SHOWNA:SW_HIDE);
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
static void layoutPanes(HWND window,PageLayout p);
static void updateRelated(BOOL rebuild);
static void refreshRelatedThumbnail(int skin);
static void drawRelatedHeading(HDC dc,PageLayout p);

/* Keep sub-pixel accuracy on wide desktops. Legacy settings use thousandths. */
enum { DEFAULT_LIST_SHARE=56000, FULL_PANE_SHARE=100000, LEGACY_SCALE=100 };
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

/* Layout and painting use the same breakpoints, expressed in logical pixels. */
static BOOL wrapFilters(int width) {
    return width<px(personalPage?604:660);
}

static PageLayout pageLayout(RECT client) {
    const int margin = client.right<px(1150)?px(16):px(24), gap = px(18);
    int left = railWidth() + margin, end = client.right - margin;
    int width = end - left - gap;
    int split = left + listPaneWidth(width,listShare);
    BOOL stacked=end-left<px(504);
    int searchTop=stacked?62:16;
    if(compactDetail()) return (PageLayout){left,left,end,end,px(62),client.bottom-margin,0,0,left};
    if(showImportWelcome()) return (PageLayout){left,left,end,end,px(112),client.bottom-margin,px(16),0,left};
    int accountHeight=personalPage?(stackedAccount(end-left)?90:76):0;
    int filterHeight=filtersOpen?(wrapFilters(end-left)?126:90):0;
    return (PageLayout){left,compactWindow?left:split+gap,end,compactWindow?end:split,px(searchTop+100+accountHeight+filterHeight),
                        client.bottom-margin,px(searchTop),px(searchTop+56+filterHeight),stacked?left:left+px(166)};
}
static BOOL showSearchShortcut(PageLayout p) { return p.end-p.searchLeft>=px(465); }

static void paintEmptyPanel(HDC dc,PageLayout p);

/* Defer sibling moves until every rectangle is known. An allocation failure
   must still leave the controls usable at their new positions. */
typedef struct { HWND control; int x,y,w,h; } Placement;
typedef struct {
    Placement item[40];
    unsigned count;
} Placements;

static void place(Placements *moves,HWND ctl,int x,int y,int w,int h) {
    if(!ctl) return;
    RECT before;
    if(GetWindowRect(ctl,&before)&&before.right-before.left==w&&before.bottom-before.top==h){
        MapWindowPoints(NULL,GetParent(ctl),(POINT*)&before,2);
        if(before.left==x&&before.top==y) return;
    }
    if(moves->count>=ARRAYSIZE(moves->item)){
        MoveWindow(ctl,x,y,w,h,FALSE);
        return;
    }
    moves->item[moves->count++]=(Placement){ctl,x,y,w,h};
}

static void placeBox(Placements *moves,HWND h,RECT box) {
    place(moves,h,box.left,box.top,box.right-box.left,box.bottom-box.top);
}

/* A second click at the same point must still mean Back, even after a
   change of view, sidebar width or compact detail mode. */
static RECT backButtonBox(void) {
    int left=px(10),side=px(44);
    return (RECT){left,left,left+side,left+side};
}

static void applyPlacements(Placements *moves) {
    if(!moves->count) return;
    UINT flags=SWP_NOZORDER|SWP_NOACTIVATE|SWP_NOCOPYBITS|SWP_NOREDRAW;
    HDWP batch=BeginDeferWindowPos((int)moves->count);
    for(unsigned i=0;batch&&i<moves->count;i++){
        batch=DeferWindowPos(batch,moves->item[i].control,NULL,moves->item[i].x,
                            moves->item[i].y,moves->item[i].w,moves->item[i].h,flags);
    }
    if(!batch||!EndDeferWindowPos(batch)){
        for(unsigned i=0;i<moves->count;i++)
            MoveWindow(moves->item[i].control,moves->item[i].x,moves->item[i].y,
                       moves->item[i].w,moves->item[i].h,FALSE);
    }
}

#include "champion_portraits.h"
#include "theme.h"
#include "updater.h"
#include "splash_view.h"
#include "art_cache.h"
#include "page_motion.h"
#include "art_light.h"
#include "skin_card.h"
#include "leader_view.h"
#include "art_preview.h"
#include "series_view.h"

static LRESULT paintSearchCue(HWND input,UINT msg,WPARAM wp,LPARAM lp,BOOL series) {
    LRESULT result=DefSubclassProc(input,msg,wp,lp);
    HDC dc=msg==WM_PRINTCLIENT?(HDC)wp:GetDC(input);
    if(dc){
        RECT rc,client;
        GetClientRect(input,&client);
        SendMessageW(input,EM_GETRECT,0,(LPARAM)&rc);
        int saved=SaveDC(dc);
        BOOL caretHidden=GetFocus()==input&&HideCaret(input);
        /* Native cues can draw beyond the edit formatting rectangle. */
        FillRect(dc,&client,series?pageBrush:whiteBrush);
        SetTextColor(dc,C_MUTED);SetBkMode(dc,TRANSPARENT);
        SelectObject(dc,font);
        wchar_t hint[100]={0};
        SendMessageW(input,EM_GETCUEBANNER,(WPARAM)hint,ARRAYSIZE(hint));
        const wchar_t *caption=hint;
        int width=rc.right-rc.left;
        if(labelWidth(dc,font,caption)>width)
            caption=series?L"搜索系列、英雄或 ID":personalPage?L"搜索收藏":L"搜索皮肤、英雄或 ID";
        if(labelWidth(dc,font,caption)>width)
            caption=series?L"搜索系列":L"皮肤、英雄或 ID";
        if(labelWidth(dc,font,caption)>width) caption=L"搜索";
        DrawTextW(dc,caption,-1,&rc,DT_SINGLELINE|DT_NOPREFIX);
        RestoreDC(dc,saved);
        if(caretHidden) ShowCaret(input);
        if(msg==WM_PAINT) ReleaseDC(input,dc);
    }
    return result;
}

#include "workspace_view.h"
#include "detail_steps.h"
#include "patch_view.h"
#include "chart_view.h"
#include "detail_view.h"
#include "detail_selection.h"
#include "overview_keys.h"
static LRESULT CALLBACK detailProcedure(HWND h,UINT msg,WPARAM wp,LPARAM lp){
 static BOOL splashPressed;
 switch(msg){
 case WM_GETDLGCODE:return DLGC_WANTARROWS;
 case WM_DRAWITEM:{
  DRAWITEMSTRUCT *item=(DRAWITEMSTRUCT*)lp;
  if(reviewAction(item->CtlID)){presentButton(item,drawReviewAction);return TRUE;}
  if(item->CtlID==ID_DETAIL_PREV||item->CtlID==ID_DETAIL_NEXT){
   presentButton(item,drawDetailStep);return TRUE;
  }
  if(isSeriesAction(item->CtlID)){
   presentButton(item,drawSeriesAction);return TRUE;
  }
  if(isChartAction(item->CtlID)){
   presentButton(item,drawChartAction);return TRUE;
  }
  if(item->CtlID==ID_FEATURE_PREV||item->CtlID==ID_FEATURE_NEXT){
   presentButton(item,drawFeatureStep);return TRUE;
  }
  if(item->CtlID>=ID_PATCH_SKIN&&item->CtlID<ID_PATCH_SKIN+ARRAYSIZE(hPatch)){
   presentButton(item,drawPatchCard);return TRUE;
  }
  if(item->CtlID>=ID_HERO_SHORTCUT&&item->CtlID<ID_HERO_SHORTCUT+ARRAYSIZE(hLeader)){
   presentButton(item,drawLeaderButton);return TRUE;
  }
  break;
 }
 case WM_COMMAND:{
  if(selectionEdit&&(HWND)lp==selectionEdit&&HIWORD(wp)==EN_KILLFOCUS){
   ShowWindow(selectionEdit,SW_HIDE);return 0;
  }
  unsigned id=LOWORD(wp);
  if(reviewAction(id)){
   int index=(int)id-REVIEW_FIRST;
   if(selected<0||!IsWindowVisible(hReview[index])) return 0;
   if(HIWORD(wp)==BN_SETFOCUS) revealReviewAction(index);
   if(HIWORD(wp)==BN_CLICKED&&!queryComposing&&!applyPendingSearch(GetParent(h))&&selected>=0){
    if(id==REVIEW_MORE){closeDetailSelection(h);toggleEvidence();}
    else browseSkinLine(skins[selected].review.lines[index]);
   }
   return 0;
  }
  if(id==ID_DETAIL_PREV||id==ID_DETAIL_NEXT){
   if(HIWORD(wp)==BN_CLICKED&&IsWindowVisible(hDetailStep[id-ID_DETAIL_PREV]))
    stepDetail(id==ID_DETAIL_NEXT);
   return 0;
  }
  BOOL chart=isChartAction(id),series=isSeriesAction(id);
  BOOL step=id==ID_FEATURE_PREV||id==ID_FEATURE_NEXT;
  BOOL patch=id>=ID_PATCH_SKIN&&id<ID_PATCH_SKIN+ARRAYSIZE(hPatch);
  unsigned slot=id-(patch?ID_PATCH_SKIN:ID_HERO_SHORTCUT);
  if(!series&&!step&&!chart&&(patch?!featureTotal:(slot>=ARRAYSIZE(hLeader)||!showLeaders()))) break;
  if(HIWORD(wp)==BN_CLICKED){
   if(series) chooseSeries(id-ID_SERIES_FIRST);
   else if(chart) chooseChartTier(id-ID_CHART_FIRST);
   else if(step) stepFeature(id==ID_FEATURE_PREV?-1:1);
   else if(patch) openFeature(slot);
   else openCollectionHero(slot);
   return 0;
  }
  if(HIWORD(wp)==BN_SETFOCUS) revealOverviewAction((HWND)lp);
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
   if(onSplash(pt)){SetCursor(LoadCursorW(NULL,IDC_HAND));return TRUE;}
   if(selectionAt(pt,&field)){SetCursor(LoadCursorW(NULL,IDC_IBEAM));return TRUE;}
  }
  break;
 case WM_LBUTTONDOWN:{
  POINT pt={GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
  resetDetailMotion(h);
  SetFocus(h);
  if(onSplash(pt)){splashPressed=TRUE;SetCapture(h);}
  else openDetailSelection(h,pt);
  return 0;
 }
 case WM_MOUSEMOVE:
  if(selected>=0&&currentSplash){
   if(!coverTracking){
    TRACKMOUSEEVENT leave={sizeof(leave),TME_LEAVE,h,0};
    coverTracking=TrackMouseEvent(&leave);
   }
   hoverCover(h,onSplash((POINT){GET_X_LPARAM(lp),GET_Y_LPARAM(lp)}));
  }
  break;
 case WM_MOUSELEAVE:
  coverTracking=FALSE;
  hoverCover(h,FALSE);
  break;
 case WM_CAPTURECHANGED:splashPressed=FALSE;break;
 case WM_LBUTTONUP:
  if(splashPressed&&GetCapture()==h){
   ReleaseCapture();
   if(onSplash((POINT){GET_X_LPARAM(lp),GET_Y_LPARAM(lp)})) showArtPreview(GetParent(h));
   return 0;
  }
  break;
 case WM_CTLCOLORSTATIC:
  if((HWND)lp==selectionEdit){
   SetTextColor((HDC)wp,selectionText);
   SetBkColor((HDC)wp,selectionPaper);
   SetDCBrushColor((HDC)wp,selectionPaper);
   return (LRESULT)GetStockObject(DC_BRUSH);
  }
  break;
 case WM_KEYDOWN:{
  int code=-1;switch(wp){case VK_UP:code=SB_LINEUP;break;case VK_DOWN:code=SB_LINEDOWN;break;case VK_PRIOR:code=SB_PAGEUP;break;case VK_NEXT:code=SB_PAGEDOWN;break;case VK_HOME:code=SB_TOP;break;case VK_END:code=SB_BOTTOM;break;}
  if(code>=0){SendMessageW(h,WM_VSCROLL,code,0);return 0;}break;
 }
 case WM_SETFONT:case WM_SIZE:{
  HWND previous=hWorkspace?workspaceOrigin:GetFocus();
  resetDetailMotion(h);closeDetailSelection(h);measureDetail(h);
  resizeOverviewFocus(previous);
  if(previous&&GetParent(previous)==h&&reviewAction(GetDlgCtrlID(previous)))
   revealReviewAction(GetDlgCtrlID(previous)-REVIEW_FIRST);
  InvalidateRect(h,NULL,FALSE);return 0;
 }
 case DETAIL_REFRESH:{
  CoverFade outgoing=takePreviousCover(h,(int)wp-1);
  KillTimer(h,COVER_TIMER);coverHover=(Motion){0};
  if(selected<0) reviewOpen=FALSE;
  resetDetailMotion(h);closeDetailSelection(h);detailScroll=0;measureDetail(h);
  beginContentMotion(h);
  if(outgoing.picture){
   if(fieldPhase<MOTION_FULL) coverFade=outgoing;
   else DeleteObject(outgoing.picture);
  }
  InvalidateRect(h,NULL,FALSE);return 0;
 }
 case WM_SHOWWINDOW:
  if(!wp) resetDetailMotion(h);
  break;
 case WM_TIMER:
  if(wp==SERIES_TIMER){tickSeries(h);return 0;}
  if(wp==FEATURE_TIMER){tickFeatures(h);return 0;}
  if(wp==COVER_TIMER){tickCover(h);return 0;}
  if(wp==SCROLL_TIMER||wp==CONTENT_TIMER){tickDetail(h,wp);return 0;}
  break;
 case WM_ERASEBKGND:return 1;
 case WM_MOUSEWHEEL:{closeDetailSelection(h);
  wheelDetail(h,GET_WHEEL_DELTA_WPARAM(wp));return 0;
 }
 case WM_VSCROLL:{closeDetailSelection(h);
  SCROLLINFO si={0};si.cbSize=sizeof(si);si.fMask=SIF_ALL;GetScrollInfo(h,SB_VERT,&si);
  int position=scrollTarget();
  switch(LOWORD(wp)){
  case SB_LINEUP:position-=px(25);break;
  case SB_LINEDOWN:position+=px(25);break;
  case SB_PAGEUP:position-=(int)si.nPage;break;
  case SB_PAGEDOWN:position+=(int)si.nPage;break;
  case SB_THUMBTRACK:case SB_THUMBPOSITION:scrollDetail(h,si.nTrackPos);return 0;
  case SB_TOP:position=0;break;
  case SB_BOTTOM:position=detailTotal;break;
  default:return 0;
  }
  glideDetail(h,position,165);return 0;
 }
 case WM_PRINTCLIENT:case WM_PAINT:{
  HDC output=msg==WM_PRINTCLIENT?(HDC)wp:NULL;
  PAINTSTRUCT ps;HDC target=startSurface(h,&ps,output);RECT rc;GetClientRect(h,&rc);
  if(IsRectEmpty(&ps.rcPaint)){stopSurface(h,&ps,output);return 0;}
  PaintLayer frame=beginLayer(target,ps.rcPaint);
  HDC dc=frame.dc;
  SelectObject(dc,font);
  FillRect(dc,&ps.rcPaint,whiteBrush);SetBkMode(dc,TRANSPARENT);
  if (selected < 0 && overviewTotal > 0 && detailMessage!=unknownMessage) {
   int saved=SaveDC(dc);
   OffsetViewportOrgEx(dc,0,-detailScroll,NULL);
   drawOverview(dc,rc);
   RestoreDC(dc,saved);
  } else if (selected < 0) {
   drawEmptyDetail(dc, rc, detailMessage);
  } else {
   drawFields(dc,rc);
  }
  if(GetFocus()==h&&!(SendMessageW(h,WM_QUERYUISTATE,0,0)&UISF_HIDEFOCUS)){
   focusOutline(dc,rc,focusInk(),2);
  }
  endLayer(frame);
  stopSurface(h,&ps,output);return 0;
 }
 }
 return DefWindowProcW(h,msg,wp,lp);
}
#include "catalog_view.h"
#include "list_art.h"
#include "collection_view.h"
#include "filter_view.h"
#include "gallery_view.h"
#include "related_view.h"
#include "welcome_view.h"
#include "empty_view.h"

static void stepFeature(int direction) {
    int pages=featurePages();
    if(pages<2) return;
    PageTurn page=currentPage(hDetail,hPatch,visibleFeatures(),direction,drawPatchCard);
    stopFeatureMotion(hDetail);
    featurePage=(featurePage+pages+direction)%pages;
    updateFeatureTitles();
    measureDetail(hDetail);
    beginFeatureMotion(hDetail);
    if(featureStarted) featureTurn=page;
    else endPageTurn(&page);
    RedrawWindow(hDetail,NULL,NULL,RDW_INVALIDATE|RDW_ALLCHILDREN);
}

static void openFeature(unsigned slot) {
    int skin=featureAt((int)slot);
    if(skin<0) return;
    HWND window=GetParent(hQuery);
    if(queryComposing||applyPendingSearch(window)) return;
    OverviewOrigin origin={skin+1,detailScroll,scale,overviewName!=NULL,showPatchCards()};
    if(origin.patch){
        SetWindowTextW(hQuery,PATCH_LABEL);
        KillTimer(window,1);
        renderCatalog(TRUE,skin);
    } else if(!revealCatalogSkin(skin)) return;
    if(selected==skin){
        overviewOrigin[personalPage]=origin;
        syncOverviewLink();
    }
    if(compactWindow){
        inspectCompact(TRUE);
        SetFocus(hDetail);
    } else SetFocus(resultControl());
    selectionFeedback(window);
}

static void stepDetail(BOOL forward) {
    HWND window=GetParent(hDetail);
    if(hWorkspace||!IsWindowVisible(hDetail)||queryComposing||applyPendingSearch(window)) return;
    int previous=selected;
    if(previous<0||detailRoute.count<2) return;
    int skin=detailRoute.target[forward?1:0];
    OverviewOrigin origin=overviewOrigin[personalPage];
    if(skin<0||!revealCatalogSkin(skin)) return;
    if(selectionPending) showSelected();
    if(selected!=skin) return;
    /* Preserve the page we came from, as long as the next result belongs
       to it. The return action resolves the new skin's page dynamically. */
    if(origin.skinKey==previous+1&&(!origin.hero||skinGroup[skin]==skinGroup[previous])){
        origin.skinKey=skin+1;
        overviewOrigin[personalPage]=origin;
        syncOverviewLink();
    }
    selectionFeedback(window);
}

static BOOL detailNavigation(WPARAM key) {
    if(key<VK_LEFT||key>VK_DOWN||selected<0||detailRoute.count<2||queryComposing||
       GetKeyState(VK_CONTROL)<0||GetKeyState(VK_SHIFT)<0) return FALSE;
    HWND focus=GetFocus();
    if(!focus||(focus!=hDetail&&focus!=hDetailStep[0]&&focus!=hDetailStep[1])) return FALSE;
    if(key==VK_UP||key==VK_DOWN) return focus!=hDetail;
    SendMessageW(hDetail,WM_CHANGEUISTATE,MAKEWPARAM(UIS_CLEAR,UISF_HIDEFOCUS),0);
    stepDetail(key==VK_RIGHT);
    return TRUE;
}

static void returnToOverview(void) {
    completeGroupMotion();
    int row=ListView_GetNextItem(hList,-1,LVNI_SELECTED);
    if(row>=0){
        ListView_SetItemState(hList,row,0,LVIS_SELECTED);
        if(selectionPending) showSelected();
    } else SendMessageW(hDetail,DETAIL_REFRESH,0,0);
    if(compactWindow) inspectCompact(TRUE);
    else SetFocus(hDetail);
}

#include "overview_link.h"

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

static void layoutDetailToolbar(PageLayout p,Placements *moves) {
    int paneWidth=p.end-p.right;
    BOOL hasArt=selected>=0&&findSplash(wcstoul(skins[selected].id,NULL,10));
    BOOL dense=paneWidth<px(330);
    BOOL link=hasOverviewLink();
    BOOL tight=link&&paneWidth<px(307);
    int end=p.end-px(10), y=p.top-px(39);
    if(selected>=0){
        int width=px(tight?68:dense?80:94);
        place(moves,hCopy,end-width,y,width,px(32));
        end-=width+px(6);
    }
    if(hasArt){
        int width=px(tight?66:dense?76:82);
        place(moves,hSplash,end-width,y,width,px(32));
        end-=width+px(7);
    }
    int left=p.right+px(12);
    if(link){
        int space=end-p.right;
        int width=px(space>=px(188)?96:30);
        place(moves,hOverviewLink,p.right+px(6),y,width,px(32));
        left=p.right+width+px(width>=px(90)?16:11);
    }
    place(moves,hDetailLabel,left,y+px(1),max(0,end-left),px(30));
}

static BOOL frozenDirectoryColumns;

static void layoutPanes(HWND window, PageLayout p) {
    int resultsWidth = p.split - p.left, detailWidth = p.end - p.right;
    int paneHeight = p.bottom - p.top;
    BOOL dragging=GetCapture()==hDivider;
    /* Directory rows span the whole client, independent of native subitems.
       Keep a small fixed header while dragging. Restore the actual columns
       on release, including on capture loss. */
    BOOL directoryDrag=dragging&&directoryOnly;
    BOOL adjustColumns=!directoryDrag||!frozenDirectoryColumns;
    BOOL batchList=adjustColumns&&(dragging||frozenDirectoryColumns)&&IsWindowVisible(hList);
    if(batchList) SendMessageW(hList,WM_SETREDRAW,FALSE,0);
    Placements moves={0};
    if(!dragging){
        place(&moves,hResultsLabel,p.left+px(9),p.top-px(38),px(82),px(30));
        place(&moves,hInspect,p.end-px(106),p.top-px(39),px(96),px(32));
        placeBox(&moves,hBack,backButtonBox());
    }
    placeResultTools(p,&moves);
    layoutDetailToolbar(p,&moves);
    int resultHeight=placeRelated(p,&moves,TRUE);
    place(&moves,hList,p.left+1,p.top+1,resultsWidth-2,resultHeight);
    place(&moves,hGallery,p.left+1,p.top+1,resultsWidth-2,resultHeight);
    place(&moves,hDetail,p.right+1,p.top+1,detailWidth-2,paneHeight-2);
    if(!compactWindow) place(&moves,hDivider,p.split+1,p.top,p.right-p.split-2,paneHeight);
    applyPlacements(&moves);
    showResultTools(emptyState==RESULTS_AVAILABLE&&!compactDetail());
    showRelated(window);

    /* A custom Windows scrollbar or a monitor transition can consume more
       space than the standard allowance. Keep all columns inside the list. */
    RECT listClient;
    GetClientRect(hList,&listClient);
    int usable=min(resultsWidth-px(21),listClient.right-1);
    CatalogColumns columns=catalogColumns(usable,heroColumnWidth,fullPriceColumnWidth);
    int widths[]={columns.name,columns.hero,columns.tier,columns.price};
    if(directoryDrag){
        widths[0]=px(150);
        widths[1]=widths[2]=0;
        widths[3]=px(120);
    }
    if(adjustColumns){
        for(int i=0;i<(int)ARRAYSIZE(widths);i++){
            if(ListView_GetColumnWidth(hList,i)!=widths[i]) ListView_SetColumnWidth(hList,i,widths[i]);
        }
    }
    frozenDirectoryColumns=directoryDrag;
    SetWindowRgn(hList,CreateRoundRectRgn(0,0,resultsWidth-1,resultHeight+1,px(12),px(12)),FALSE);
    if(hGallery) SetWindowRgn(hGallery,CreateRoundRectRgn(0,0,resultsWidth-1,resultHeight+1,px(12),px(12)),FALSE);
    SetWindowRgn(hDetail, CreateRoundRectRgn(0, 0, detailWidth - 1, paneHeight - 1, px(12), px(12)), FALSE);
    if(batchList) SendMessageW(hList,WM_SETREDRAW,TRUE,0);
    RECT panes={p.left,p.top-px(40),p.end,p.bottom+1};
    UINT redraw=RDW_INVALIDATE|RDW_FRAME|RDW_ALLCHILDREN;
    if(dragging) redraw=RDW_INVALIDATE|RDW_UPDATENOW|RDW_ALLCHILDREN;
    RedrawWindow(window,&panes,NULL,redraw);
}

static void updatePaneVisibility(BOOL arrangeToolbar) {
    BOOL content=emptyState==RESULTS_AVAILABLE;
    BOOL list=content&&(!compactWindow||!inspecting);
    BOOL detail=content&&(!compactWindow||inspecting);
    showControl(hResultsLabel,list);
    showControl(hResultCount,list);
    showResultTools(list);
    if(!galleryActive()) showControl(hGallery,FALSE);
    showControl(hList,list&&!galleryActive());
    showControl(hGallery,list&&galleryActive());
    BOOL hasArt=selected>=0&&findSplash(wcstoul(skins[selected].id,NULL,10));
    if(detail&&arrangeToolbar){
        RECT rc;GetClientRect(GetParent(hDetail),&rc);
        PageLayout page=pageLayout(rc);
        Placements moves={0};
        layoutDetailToolbar(page,&moves);
        applyPlacements(&moves);
        if(moves.count){
            RECT toolbar={page.right,page.top-px(40),page.end,page.top};
            RedrawWindow(GetParent(hDetail),&toolbar,NULL,RDW_INVALIDATE|RDW_ALLCHILDREN);
        }
    }
    syncOverviewLink();
    showControl(hOverviewLink,detail&&hasOverviewLink());
    showControl(hDetailLabel,detail);
    showControl(hSplash,detail&&hasArt);
    showControl(hDetail,detail);
    showControl(hCopy,detail&&selected>=0);
    showControl(hDivider,content&&!compactWindow);
    BOOL showInspect=list&&compactInspectAction();
    if(list&&compactWindow&&arrangeToolbar&&(IsWindowVisible(hInspect)!=showInspect))
        arrangeResultTools(GetParent(hList));
    showControl(hInspect,showInspect);
    EnableWindow(hCollectionOverview,content);
    showControl(hBack,detail&&compactWindow);
}

static void inspectCompact(BOOL open) {
    if(!compactWindow||emptyState!=RESULTS_AVAILABLE)return;
    inspecting=open;
    layout(GetParent(hList));
    if(open) beginContentMotion(hDetail);
    SetFocus(open?hDetail:resultControl());
}

static void setEmptyState(EmptyState state) {
    static BOOL initialized;
    if(initialized&&state==RESULTS_AVAILABLE&&emptyState==state) return;
    initialized=TRUE;
    BOOL enteringWelcome=state==EMPTY_PROFILE&&showImportWelcome()&&emptyState!=state;
    emptyState=state;
    BOOL empty=state!=RESULTS_AVAILABLE;
    BOOL restoreBrowse=empty&&compactDetail();
    if(empty){
        inspecting=FALSE;
        /* A query may commit between two display frames. Hide the previous
           results before exposing the recovery controls. */
        updatePaneVisibility(FALSE);
        emptyCopy(state);
    }
    prepareSearchHints();
    HWND owner=GetParent(hQuery);
    RECT rc;GetClientRect(owner,&rc);
    PageLayout page=pageLayout(rc);
    if(empty){
        Placements moves={0};
        placeEmptyControls(page,&moves);
        applyPlacements(&moves);
    }
    showControl(hEmptyTitle,empty);
    showControl(hEmptyText,empty);
    showControl(hEmptyAction,empty);
    showEmptyHints(page);
    welcomeMotion(owner,enteringWelcome);
    if(restoreBrowse) layout(owner);
    else RedrawWindow(owner,NULL,NULL,RDW_INVALIDATE|RDW_ALLCHILDREN);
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
    if(hWorkspace){
        RECT before;
        GetClientRect(hWorkspace,&before);
        SetWindowPos(hWorkspace,HWND_TOP,0,0,rc.right,rc.bottom,SWP_NOACTIVATE);
        /* A resize already lays out the child synchronously in WM_SIZE. */
        if(EqualRect(&before,&rc)) layoutWorkspace(hWorkspace);
    }
    int minimumSplitWidth=px((railCollapsed?64:164)+32+18+355+270);
    BOOL narrow=rc.right<minimumSplitWidth;
    if(narrow!=compactWindow){
        compactWindow=narrow;
        compactRailExpanded=FALSE;
        HWND origin=hWorkspace?workspaceOrigin:GetFocus();
        inspecting=narrow&&(origin==hDetail||IsChild(hDetail,origin)||origin==hCopy||origin==hSplash||origin==hOverviewLink||
                            (workspaceKind==PAGE_ART&&!artView.fromRelated));
        if(inspecting&&origin==hOverviewLink){
            if(hWorkspace) workspaceOrigin=hDetail;
            else SetFocus(hDetail);
        }
        SetWindowTextW(hRailToggle,railIsCollapsed()?L"展开侧栏":L"折叠侧栏");
    }
    PageLayout p = pageLayout(rc);
    int railX = px(10), railItemWidth = railWidth() - px(20), width = p.end - p.left;
    if (width <= 0 || p.bottom-p.top <= 4) return;

    Placements header={0};
    /* Reserve the same 44 DIP corner for Back on every page. In the
       narrow rail the menu sits below it, never under the pointer. */
    BOOL slim=railIsCollapsed();
    placeBox(&header,hGoBack,backButtonBox());
    if(slim) place(&header,hRailToggle,railX,px(55),railItemWidth,px(36));
    else place(&header,hRailToggle,px(59),px(8),railWidth()-px(65),px(48));
    int nav=slim?105:86;
    place(&header,hArchive,railX,px(nav),railItemWidth,px(45));
    place(&header,hPersonal,railX,px(nav+51),railItemWidth,px(45));
    place(&header,hLineIndex,railX,px(nav+102),railItemWidth,px(45));
    BOOL shortRail=rc.bottom<px(529);
    place(&header,hPatchFeed,railX,px(slim?260:shortRail?238:253),railItemWidth,
          px(slim?44:shortRail?58:76));
    place(&header,hClientLink,railX,rc.bottom-px(183),railItemWidth,px(36));
    place(&header,hShortcuts,railX,rc.bottom-px(141),railItemWidth,px(36));
    BOOL themeArrow=!railIsCollapsed();
    place(&header,hAppearance,railX,rc.bottom-px(99),railItemWidth-(themeArrow?px(29):0),px(36));
    place(&header,hThemeOptions,railX+railItemWidth-px(28),rc.bottom-px(99),px(28),px(36));
    place(&header,hUpdate, railX, rc.bottom - px(55), railItemWidth, px(40));
    int titleWidth=p.searchLeft==p.left?width:p.searchLeft-p.left-px(8);
    place(&header,hTitle,p.left+px(43),px(18),titleWidth-px(43),px(42));
    BOOL shortcut=showSearchShortcut(p);
    int actionWidth=px(shortcut?60:30),actionRight=p.end-px(126);
    int queryLeft=p.searchLeft+px(39);
    place(&header,hQuery,queryLeft,p.searchTop+px(13),
               max(1,actionRight-actionWidth-queryLeft-px(8)),px(26));
    place(&header,hSearchFocus,actionRight-px(60),p.searchTop+px(10),px(60),px(28));
    place(&header,hClear,actionRight-actionWidth,p.searchTop+px(8),actionWidth,px(32));
    place(&header,hFilter,p.end-px(111),p.searchTop+px(8),px(103),px(32));

    BOOL onboarding=showImportWelcome();
    BOOL browsing=!compactDetail();
    /* Both header and rail are siblings. Move them as one transaction so
       intermediate breakpoints never paint during a live window resize. */
    if(browsing) layoutAccount(p,onboarding,&header);
    placeEmptyControls(p,&header);
    applyPlacements(&header);
    showEmptyHints(p);
    showControl(hThemeOptions,themeArrow);
    showControl(hLineIndex,rc.bottom>px(slim?450:431));
    showControl(hPatchFeed,patchReady&&rc.bottom>px(slim?501:490));
    showControl(hTitle,browsing);
    showControl(hGoBack,browsing);
    showControl(hQuery,browsing&&!onboarding);
    showControl(hFilter,browsing&&!onboarding);
    updateSearchActions();
    showControl(hProfiles,browsing&&personalPage&&!onboarding);
    showControl(hImportStamp,browsing&&personalPage&&!onboarding);
    showControl(hCollectionOverview,browsing&&personalPage&&!onboarding);
    showControl(hImport,browsing&&personalPage);
    showControl(hClientStatus,browsing&&personalPage);
    layoutFilters(p);
    layoutPanes(window,p);
    updatePaneVisibility(FALSE);
    RedrawWindow(window,NULL,NULL,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN);
}

static void saveListShare(void) {
    if(!ensureSettingsFolder()) return;
    wchar_t value[12];
    swprintf(value,ARRAYSIZE(value),L"%d",listShare);
    WritePrivateProfileStringW(L"Interface",L"ListShareFine",value,settingsFile);
    swprintf(value,ARRAYSIZE(value),L"%d",MulDiv(listShare,1,LEGACY_SCALE));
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

static Motion dividerGlow;

static void updateDividerGrip(HWND h,BOOL hovering) {
    BOOL grabbed=GetCapture()==h;
    int target=grabbed||hovering||GetFocus()==h?100:0;
    if(target!=dividerGlow.to||grabbed||!animateControls){
        retarget(&dividerGlow,target,motionNow(),grabbed||!animateControls?0:125);
        if(dividerGlow.duration){
            if(!SetTimer(h,1,MOTION_FRAME,NULL)) dividerGlow.duration=0;
        } else KillTimer(h,1);
    }
    InvalidateRect(h,NULL,FALSE);
}

static LRESULT CALLBACK dividerProcedure(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    static int dragOffset, originalShare;
    static BOOL hovering;
    HWND parent=GetParent(h);
    switch(msg) {
    case WM_ERASEBKGND: return 1;
    case WM_GETDLGCODE: return DLGC_WANTARROWS;
    case WM_SETFOCUS: case WM_KILLFOCUS:
        updateDividerGrip(h,hovering);
        return 0;
    case WM_TIMER:
        if(wp==1){
            if(!animateControls||motionDone(&dividerGlow,motionNow())){
                dividerGlow.duration=0;
                KillTimer(h,1);
            }
            InvalidateRect(h,NULL,FALSE);
            return 0;
        }
        break;
    case WM_LBUTTONDOWN:
        SetFocus(h);
        resetDetailMotion(hDetail);
        finishGalleryMotion();
        dragOffset=GET_X_LPARAM(lp)+1;
        originalShare=listShare;
        SetCapture(h);
        updateDividerGrip(h,hovering);
        return 0;
    case WM_MOUSEMOVE:
        if(!hovering) {
            TRACKMOUSEEVENT event={sizeof(event),TME_LEAVE,h,0};
            hovering=TrackMouseEvent(&event);
            updateDividerGrip(h,hovering);
        }
        if(GetCapture()==h && (wp & MK_LBUTTON)) {
            POINT point={GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
            MapWindowPoints(h,parent,&point,1);
            moveDivider(parent,point.x-dragOffset,FALSE);
        }
        return 0;
    case WM_MOUSELEAVE:
        hovering=FALSE;
        updateDividerGrip(h,hovering);
        return 0;
    case WM_LBUTTONUP:
        if(GetCapture()==h) {
            POINT point={GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
            MapWindowPoints(h,parent,&point,1);
            moveDivider(parent,point.x-dragOffset,FALSE);
            ReleaseCapture();
        }
        return 0;
    case WM_CANCELMODE:
        if(GetCapture()==h) {
            listShare=originalShare;
            BOOL restoreLayout=!frozenDirectoryColumns;
            ReleaseCapture();
            RECT client;GetClientRect(parent,&client);
            if(restoreLayout&&!compactWindow) layoutPanes(parent,pageLayout(client));
        }
        return 0;
    case WM_CAPTURECHANGED:
        discardDirectorySheet();
        if(frozenDirectoryColumns){
            RECT client;GetClientRect(parent,&client);
            layoutPanes(parent,pageLayout(client));
        }
        finishGalleryResize();
        if(listShare!=originalShare) saveListShare();
        updateDividerGrip(h,hovering);
        return 0;
    case WM_LBUTTONDBLCLK:
        if(GetCapture()==h) ReleaseCapture();
        moveDivider(parent,0,TRUE);
        saveListShare();
        return 0;
    case WM_KEYDOWN:
        if(wp==VK_ESCAPE&&GetCapture()==h) {
            SendMessageW(h,WM_CANCELMODE,0,0);
            return 0;
        }
        if(wp==VK_LEFT||wp==VK_RIGHT||wp==VK_HOME) {
            RECT client;
            GetClientRect(parent,&client);
            int before=listShare;
            moveDivider(parent,pageLayout(client).split+(wp==VK_LEFT?-px(32):px(32)),wp==VK_HOME);
            if(listShare!=before) saveListShare();
            return 0;
        }
        break;
    case WM_PRINTCLIENT:case WM_PAINT:{
        HDC output=msg==WM_PRINTCLIENT?(HDC)wp:NULL;
        PAINTSTRUCT ps;
        HDC dc=startSurface(h,&ps,output);
        RECT rc;
        GetClientRect(h,&rc);
        fillColor(dc,rc,C_PAGE);
        int x=rc.right/2, y=rc.bottom/2;
        unsigned phase=(unsigned)motionValue(&dividerGlow,motionNow());
        COLORREF accent=personalPage?collectionInk():focusInk();
        if(phase){
            int span=px(13)+MulDiv(px(8),phase,100);
            RECT grip={x-px(5),y-span,x+px(6),y+span};
            COLORREF tint=GetCapture()==h?blendColor(C_PAGE,accent,21):palette->soft;
            COLORREF base=blendColor(C_PAGE,tint,phase);
            rounded(dc,grip,base,base,9);
            if(GetFocus()==h&&!(SendMessageW(h,WM_QUERYUISTATE,0,0)&UISF_HIDEFOCUS))
                focusOutline(dc,grip,accent,1);
        }
        COLORREF color=blendColor(C_MUTED,accent,phase);
        for(int offset=-8;offset<=8;offset+=8) {
            int top=y+px(offset)-px(1);
            RECT dot={x-px(1),top,x+px(2),top+px(3)};
            rounded(dc,dot,color,color,3);
        }
        stopSurface(h,&ps,output);
        return 0;
    }
    }
    return DefWindowProcW(h,msg,wp,lp);
}

typedef struct {
    wchar_t query[512];
    BOOL expanded[SKIN_COUNT + 1];
    BOOL visited;
    int selection,top,detailTop,previewPage;
    GalleryAnchor galleryPosition;
    unsigned accountGeneration;
} BrowsePage;

static BrowsePage browsePages[2];

static void rememberBrowsePage(BrowsePage *old) {
    completeGroupMotion();
    GetWindowTextW(hQuery,old->query,ARRAYSIZE(old->query));
    if(wcscmp(old->query,appliedQuery)!=0) renderCatalog(TRUE,INT_MIN);
    for(int group=0;group<=groupCount;group++) old->expanded[group]=groups[group].expanded;
    old->selection=rowValue(ListView_GetNextItem(hList,-1,LVNI_SELECTED));
    old->top=ListView_GetTopIndex(hList);
    old->detailTop=detailScroll;
    old->previewPage=featurePage;
    old->galleryPosition=gallery.anchor;
    old->accountGeneration=collectionGeneration;
    old->visited=TRUE;
}

static void restoreBrowsePage(const BrowsePage *current) {
    for(int group=0;group<=groupCount;group++) groups[group].expanded=current->expanded[group];
    renderCatalog(FALSE,current->selection);
    scrollCatalogTo(current->top);
    gallery.anchor=current->galleryPosition;
    if(galleryActive()){
        stopGalleryMotion();
        measureGallery();
        beginGalleryMotion();
    }
    if(current->previewPage>0&&current->previewPage<featurePages()){
        featurePage=current->previewPage;
        updateFeatureTitles();
        measureDetail(hDetail);
    }
    /* Restore a scrolled hero or results overview as well as a skin.
       The scrollbar clamps a previous offset after a window resize. */
    int value=rowValue(ListView_GetNextItem(hList,-1,LVNI_SELECTED));
    if(current->selection==value&&current->detailTop>0)
        positionDetail(hDetail,current->detailTop);
}

static void navigate(HWND window, BOOL personal) {
    BOOL switching=personal!=personalPage;
    beginPageChange();
    if(switching) {
        rememberBrowsePage(browsePages+personalPage);
        finishGalleryMotion();
        personalPage=personal;
        gallery.anchor=(GalleryAnchor){0};
        inspecting=FALSE;
        SetWindowTextW(hQuery,browsePages[personalPage].query);
    }
    KillTimer(window,1);
    stageCaption(hTitle,personal?L"我的皮肤":L"皮肤图鉴");
    SendMessageW(hQuery,EM_SETCUEBANNER,TRUE,(LPARAM)(personal?
                 L"搜索我的皮肤":L"搜索皮肤、英雄、系列、称号或 ID"));
    InvalidateRect(hArchive,NULL,FALSE);
    InvalidateRect(hPersonal,NULL,FALSE);
    layout(window);
    BrowsePage *current=&browsePages[personalPage];
    BOOL restore=switching&&current->visited&&(!personalPage||current->accountGeneration==collectionGeneration);
    if(restore) restoreBrowsePage(current);
    else renderCatalog(TRUE,INT_MIN);
    if(switching) animateToggle(window,NAV_TIMER,personal);
    if(showImportWelcome()) SetFocus(hImport);
    else if(!IsWindowVisible(GetFocus())) SetFocus(hQuery);
    finishPageChange(window);
}

#include "back_navigation.h"

static void applyPalette(HWND window) {
    finishListWheel(-1);
    palette=darkMode?&darkPalette:&lightPalette;
    themeCaption(window);
    const wchar_t *style=darkMode?L"DarkMode_Explorer":L"Explorer";
    if(hList) SetWindowTheme(hList,style,NULL);
    if(hGallery) SetWindowTheme(hGallery,style,NULL);
    if(hDetail) SetWindowTheme(hDetail,style,NULL);
    if(hProfiles) SetWindowTheme(hProfiles,style,NULL);
    if(hCollectionSort) SetWindowTheme(hCollectionSort,style,NULL);
    if(hQuery) SetWindowTheme(hQuery,style,NULL);
    if(hWorkspace&&workspaceKind==PAGE_SETTINGS) SetWindowTheme(GetDlgItem(hWorkspace,PAGE_REPO),style,NULL);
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
    if(hWorkspace&&workspaceKind==PAGE_LINES) layoutWorkspace(hWorkspace);
    presentPage(window);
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

/* The work area can be smaller than the 640 × 580 tracking minimum on a
   scaled notebook. Reserve room for two columns of shortcuts and the
   collection toolbar. Only the contents adapt. Frame sizes stored in the INI
   and the next WM_GETMINMAXINFO always use the actual monitor DPI. */
static int frameDpi=96;
static BOOL movingToDpi;
static int framePx(int value) { return MulDiv(value,frameDpi,96); }

static int contentDpi(int native,int width,int height) {
    if(width<=0||height<=0) return native;
    int fit=min(width*96/620,height*96/420);
    return min(native,max(96,fit));
}

static int clientDpi(HWND window) {
    RECT rc={0};
    GetClientRect(window,&rc);
    return contentDpi(frameDpi,rc.right,rc.bottom);
}

static RECT savedWindowBounds(RECT workspace) {
    RECT saved=workspace;
    int width=framePx(1440), height=framePx(920);
    if(settingsFile[0]&&GetPrivateProfileIntW(L"Window",L"Width",0,settingsFile)) {
        width=framePx((int)GetPrivateProfileIntW(L"Window",L"Width",1440,settingsFile));
        height=framePx((int)GetPrivateProfileIntW(L"Window",L"Height",920,settingsFile));
        int left=(int)GetPrivateProfileIntW(L"Window",L"Left",0,settingsFile);
        int top=(int)GetPrivateProfileIntW(L"Window",L"Top",0,settingsFile);
        if(left>=-65536&&left<=65536&&top>=-65536&&top<=65536&&
           width>=framePx(500)&&width<=framePx(16384)&&height>=framePx(400)&&height<=framePx(16384)) {
            saved=(RECT){left,top,left+width,top+height};
            MONITORINFO monitor={.cbSize=sizeof(monitor)};
            HMONITOR screen=MonitorFromRect(&saved,MONITOR_DEFAULTTONEAREST);
            if(GetMonitorInfoW(screen,&monitor)) workspace=monitor.rcWork;
        } else {
            width=framePx(1440);
            height=framePx(920);
        }
    }
    int maxWidth=workspace.right-workspace.left, maxHeight=workspace.bottom-workspace.top;
    if(width<framePx(640)) width=framePx(640);
    if(height<framePx(580)) height=framePx(580);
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
        MulDiv(normalWindow.right-normalWindow.left,96,frameDpi),
        MulDiv(normalWindow.bottom-normalWindow.top,96,frameDpi),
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
    if((msg==WM_PAINT||msg==WM_PRINTCLIENT)&&!queryComposing&&!GetWindowTextLengthW(input))
        return paintSearchCue(input,msg,wp,lp,FALSE);
    if(msg==WM_NCDESTROY) RemoveWindowSubclass(input,queryInputProc,id);
    return DefSubclassProc(input,msg,wp,lp);
}

/* Commit an edit that is still waiting for the search timer. A button
   belonging to a previous query must not act on the replacement text. */
static BOOL applyPendingSearch(HWND window) {
    if(queryComposing) return FALSE;
    wchar_t query[ARRAYSIZE(appliedQuery)];
    GetWindowTextW(hQuery,query,ARRAYSIZE(query));
    KillTimer(window,1);
    if(!wcscmp(query,appliedQuery)) return FALSE;
    renderCatalog(TRUE,INT_MIN);
    return TRUE;
}

static void chooseChartTier(unsigned index) {
    if(index>=ARRAYSIZE(hChart)||!overviewTotal||!overviewCounts[index]||queryComposing) return;
    HWND window=GetParent(hDetail);
    if(applyPendingSearch(window)) return;
    int value=rowValue(ListView_GetNextItem(hList,-1,LVNI_SELECTED));
    if(value>=0) return;
    /* Retain an explicit hero overview when narrowing the catalog. The same
       choice is available again to remove just this tier, even in compact view. */
    SetFocus(hDetail);
    tierFilters[personalPage]=chartTierChosen(index)?0:(int)index+1;
    renderCatalog(FALSE,value);
    if(value==INT_MIN){
        scrollCatalogTo(0);
        if(galleryActive()) glideGallery(0,FALSE);
    } else {
        int row=ListView_GetNextItem(hList,-1,LVNI_SELECTED);
        if(row>=0&&!galleryActive()) ListView_EnsureVisible(hList,row,FALSE);
    }
}

static void chooseSeries(unsigned slot) {
    if(!seriesSlots||queryComposing) return;
    HWND window=GetParent(hDetail);
    if(applyPendingSearch(window)) return;
    if(slot==ID_SERIES_NEXT-ID_SERIES_FIRST){
        if(seriesSlots<seriesAvailable[personalPage]) stepSeriesGroup(1);
        return;
    }
    const SeriesInfo *entry=seriesEntry(slot);
    if(!entry||!IsWindowVisible(hSeries[slot])) return;
    rememberLocation(FALSE);
    SetFocus(hDetail);
    SetWindowTextW(hQuery,entry->name);
    KillTimer(window,1);
    /* Expand the groups and land on the results overview. A series search
       has no particular first skin to select. */
    rebuildCatalog(TRUE,INT_MIN,FALSE);
    if(compactWindow) inspectCompact(FALSE);
    else SetFocus(resultControl());
}

static BOOL hasLineProfile(void) {
    return activeCollection.account.key[0]!=0;
}

static void openShelfResults(HWND window,const SkinLine *line,BOOL mine,int cover) {
    if(mine&&!hasLineProfile()) return;
    if(personalPage!=mine) navigate(window,mine);
    if(compactDetail()) inspectCompact(FALSE);
    resetFilters();
    SetWindowTextW(hQuery,line->query);
    KillTimer(window,1);
    renderCatalog(TRUE,cover);
    SetFocus(resultControl());
    selectionFeedback(window);
}

static void browseSkinLine(const SkinLine *line) {
    if(!line||hWorkspace||queryComposing) return;
    HWND window=GetParent(hQuery);
    rememberLocation(FALSE);
    SetFocus(hDetail);
    SetWindowTextW(hQuery,line->query);
    KillTimer(window,1);
    resetFilters();
    rebuildCatalog(TRUE,INT_MIN,FALSE);
    if(compactWindow) inspectCompact(FALSE);
    else SetFocus(resultControl());
}

static void enterResults(HWND window) {
    applyPendingSearch(window);
    if(!ListView_GetItemCount(hList)){
        if(hintCount&&IsWindowVisible(hHints[0])) SetFocus(hHints[0]);
        else if(IsWindowVisible(hEmptyAction)) SetFocus(hEmptyAction);
        return;
    }
    if(galleryActive()){
        galleryChoose(galleryStart(),FALSE);
        return;
    }
    int row=ListView_GetNextItem(hList,-1,LVNI_SELECTED);
    if(row<0) row=0;
    SetFocus(hList);
    moveCatalogSelection(row);
}

static void eraseSearchWord(HWND input,BOOL backward) {
    wchar_t value[ARRAYSIZE(appliedQuery)];
    GetWindowTextW(input,value,ARRAYSIZE(value));
    DWORD first=0,limit=0;
    SendMessageW(input,EM_GETSEL,(WPARAM)&first,(LPARAM)&limit);
    QueryRange range=queryEraseRange(value,(int)first,(int)limit,backward);
    if(range.first==range.limit) return;
    SendMessageW(input,EM_SETSEL,range.first,range.limit);
    SendMessageW(input,EM_REPLACESEL,TRUE,(LPARAM)L"");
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
        stageCaption(hCopy,L"复制失败");
        SetTimer(window,2,1800,NULL);
        return;
    }
    stageCaption(hCopy,idOnly?L"已复制 ID":L"已复制");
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
    if(galleryActive()){
        if(!galleryMenuPosition(&point)) return;
        row=ListView_GetNextItem(hList,-1,LVNI_SELECTED);
    } else if(point.x==-1&&point.y==-1) {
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
    SetFocus(resultControl());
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
    else if(control==hEmptyTitle) value=displayFont;
    else if(control==hResultsLabel||control==hDetailLabel) value=sectionFont;
    else if(control==hClientStatus||control==hImportStamp||control==hResultCount||
            control==hScopeLabel||control==hSnapshot||control==hTierLabel||control==hOwnershipLabel||control==hFilterHelp||control==hSortLabel) value=smallFont;
    else if(isFilterChoice(GetDlgCtrlID(control))) value=boldFont;
    SendMessageW(control,WM_SETFONT,(WPARAM)value,FALSE);
    return TRUE;
}

static BOOL createUiFonts(HWND window) {
    HFONT *slots[]={&font,&titleFont,&boldFont,&smallFont,&sectionFont,&iconFont,
                    &displayFont,&heroFont,&numberFont,&miniFont,&unitFont};
    const int sizes[]={15,25,14,13,17,16,21,15,27,12,11};
    const int weights[]={FW_NORMAL,FW_BOLD,FW_SEMIBOLD,FW_NORMAL,FW_SEMIBOLD,FW_NORMAL,
                         FW_BOLD,FW_SEMIBOLD,FW_SEMIBOLD,FW_NORMAL,FW_NORMAL};
    HFONT old[ARRAYSIZE(slots)],next[ARRAYSIZE(slots)];
    for(size_t i=0;i<ARRAYSIZE(slots);i++){
        old[i]=*slots[i];
        const wchar_t *face=slots[i]==&iconFont?L"Segoe MDL2 Assets":
                            slots[i]==&numberFont?L"Segoe UI":L"Microsoft YaHei UI";
        next[i]=CreateFontW(-px(sizes[i]),0,0,0,weights[i],FALSE,FALSE,FALSE,DEFAULT_CHARSET,
                            OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,face);
        if(!next[i]){
            while(i>0) DeleteObject(next[--i]);
            return FALSE;
        }
    }
    for(size_t i=0;i<ARRAYSIZE(slots);i++) *slots[i]=next[i];
    measureLeaderCaptions();
    if(window) EnumChildWindows(window,refreshControlFont,0);
    for(size_t i=0;i<ARRAYSIZE(slots);i++) if(old[i]) DeleteObject(old[i]);
    return TRUE;
}

static void resizeListRows(void) {
    HIMAGELIST next=ImageList_Create(1,px(CATALOG_ROW),ILC_COLOR32,1,1);
    if(!next) return;
    ListView_SetImageList(hList,next,LVSIL_SMALL);
    if(rowSpacing) ImageList_Destroy(rowSpacing);
    rowSpacing=next;
}

static void layoutAtClientDpi(HWND window) {
    int dpi=clientDpi(window);
    if(dpi==scale){layout(window);return;}
    int prior=scale;
    int top=ListView_GetTopIndex(hList), scroll=detailScroll;
    completeGroupMotion();
    scale=dpi;
    if(!createUiFonts(window)){scale=prior;layout(window);return;}
    resizeListRows();
    SendMessageW(hQuery,EM_SETMARGINS,EC_LEFTMARGIN|EC_RIGHTMARGIN,MAKELPARAM(px(2),px(8)));
    SendMessageW(hProfiles,CB_SETITEMHEIGHT,(WPARAM)-1,px(23));
    SendMessageW(hProfiles,CB_SETITEMHEIGHT,0,px(25));
    SendMessageW(hCollectionSort,CB_SETITEMHEIGHT,(WPARAM)-1,px(23));
    SendMessageW(hCollectionSort,CB_SETITEMHEIGHT,0,px(25));
    measureCatalogColumns();
    layout(window);
    scrollCatalogTo(top);
    detailScroll=MulDiv(scroll,dpi,prior);
    for(size_t i=0;i<ARRAYSIZE(browsePages);i++)
        browsePages[i].detailTop=MulDiv(browsePages[i].detailTop,dpi,prior);
    measureDetail(hDetail);
    RedrawWindow(window,NULL,NULL,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN);
}

static void changeWindowDpi(HWND window,int dpi,const RECT *suggested) {
    if(dpi<=0||!suggested) return;
    frameDpi=dpi;
    movingToDpi=TRUE;
    SetWindowPos(window,NULL,suggested->left,suggested->top,suggested->right-suggested->left,
                 suggested->bottom-suggested->top,SWP_NOZORDER|SWP_NOACTIVATE);
    movingToDpi=FALSE;
    layoutAtClientDpi(window);
}

static LRESULT CALLBACK procedure(HWND window,UINT msg,WPARAM wp,LPARAM lp){
 switch(msg){
 case WM_LBUTTONDOWN:{
  RECT bounds;GetClientRect(window,&bounds);
  PageLayout p=pageLayout(bounds);
  RECT input={p.searchLeft,p.searchTop,p.end-px(119),p.searchTop+px(48)};
  POINT point={GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
  if(!showImportWelcome()&&!compactDetail()&&PtInRect(&input,point)){SetFocus(hQuery);return 0;}
  break;
 }
 case WM_APPCOMMAND:
  if(GET_APPCOMMAND_LPARAM(lp)==APPCOMMAND_BROWSER_BACKWARD){
   goBack(window);
   return TRUE;
  }
  break;
 case WM_ERASEBKGND:return 1;
 case WM_PRINTCLIENT:case WM_PAINT:paintWindow(window,msg==WM_PRINTCLIENT?(HDC)wp:NULL);return 0;
 case WM_DRAWITEM:{
  DRAWITEMSTRUCT *item=(DRAWITEMSTRUCT*)lp;
  if(item->CtlType==ODT_MENU&&themedAction(item->itemID)) drawPopupItem(item);
  else if(item->CtlType==ODT_STATIC&&item->hwndItem==hResultCount) presentButton(item,drawResultCount);
  else if(item->CtlID==ID_GO_BACK||item->CtlID==ID_BACK) presentButton(item,drawBackButton);
  else if(item->CtlID==ID_OVERVIEW_LINK) presentButton(item,drawOverviewLink);
  else if(relatedControl((int)item->CtlID)) presentButton(item,drawRelatedButton);
  else if(item->CtlID==ID_VIEW_GRID||item->CtlID==ID_VIEW_LIST) presentButton(item,drawViewSwitch);
  else if(item->CtlID>=ID_DENSITY_DOWN&&item->CtlID<=ID_DENSITY_UP) presentButton(item,drawDensityButton);
  else if(item->CtlID>=ID_HINT_FIRST&&item->CtlID<ID_HINT_FIRST+HINT_COUNT) presentButton(item,drawHint);
  else if(item->CtlType==ODT_BUTTON) presentButton(item,drawButton);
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
                  ctl==hScopeLabel||ctl==hSnapshot||ctl==hTierLabel||ctl==hOwnershipLabel||ctl==hFilterHelp||ctl==hSortLabel;
  SetBkMode(dc,TRANSPARENT);
  SetTextColor(dc,mutedPanel||ctl==hResultCount?C_MUTED:C_TEXT);
  return (LRESULT)(mutedPanel||ctl==hEmptyTitle?whiteBrush:pageBrush);
 }
 case WM_CTLCOLORLISTBOX:case WM_CTLCOLOREDIT:SetTextColor((HDC)wp,C_TEXT);SetBkColor((HDC)wp,C_SURFACE);return (LRESULT)whiteBrush;
 case WM_CREATE:{
  frameDpi=windowDpi(window);
  scale=clientDpi(window);
  if(!createUiFonts(window)) return -1;
  startThumbnailLoader(window);
  hRailToggle=control(window,L"BUTTON",L"折叠侧栏",WS_TABSTOP,ID_RAIL_TOGGLE,0);
  hArchive=control(window,L"BUTTON",L"皮肤图鉴",WS_TABSTOP,ID_ARCHIVE,0);
  hPersonal=control(window,L"BUTTON",L"我的皮肤",WS_TABSTOP,ID_PERSONAL,0);
  hLineIndex=control(window,L"BUTTON",L"系列图鉴",WS_TABSTOP,ID_LINE_INDEX,0);
  hPatchFeed=control(window,L"BUTTON",PATCH_LABEL L" 新皮肤",WS_TABSTOP,ID_PATCH_FEED,0);
  hGoBack=control(window,L"BUTTON",L"返回上一页",WS_TABSTOP,ID_GO_BACK,0);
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
  hShortcuts=control(window,L"BUTTON",L"快捷键",WS_TABSTOP,ID_SHORTCUTS,0);
  hAppearance=control(window,L"BUTTON",L"切换深色",WS_TABSTOP,ID_APPEARANCE,0);
  hThemeOptions=control(window,L"BUTTON",L"外观选项",WS_TABSTOP,ID_THEME_OPTIONS,0);
  hUpdate=control(window,L"BUTTON",SETTINGS_LABEL,WS_TABSTOP,ID_UPDATE,0);
  hResultsLabel=control(window,L"STATIC",L"查询结果",SS_LEFT|SS_CENTERIMAGE,0,0);SendMessageW(hResultsLabel,WM_SETFONT,(WPARAM)sectionFont,TRUE);
  hResultCount=control(window,L"STATIC",L"",SS_OWNERDRAW,0,0);SendMessageW(hResultCount,WM_SETFONT,(WPARAM)smallFont,TRUE);
  hList=control(window,WC_LISTVIEWW,L"",WS_TABSTOP|LVS_REPORT|LVS_SINGLESEL|LVS_SHOWSELALWAYS|LVS_SHAREIMAGELISTS,ID_RESULTS,0);
  ListView_SetExtendedListViewStyle(hList,LVS_EX_FULLROWSELECT|LVS_EX_DOUBLEBUFFER|LVS_EX_INFOTIP);
  resizeListRows();
  const wchar_t *names[]={L"英雄与皮肤",L"英雄",L"品质",L"价格与兑换"};
  for(size_t c=0;c<ARRAYSIZE(names);c++){LVCOLUMNW col={0};col.mask=LVCF_TEXT|LVCF_WIDTH|LVCF_SUBITEM;col.pszText=(LPWSTR)names[c];col.cx=px(120);col.iSubItem=c;ListView_InsertColumn(hList,c,&col);}
  SetWindowSubclass(ListView_GetHeader(hList),headerSubclass,1,0);
  SetWindowSubclass(hList,catalogHoverProc,1,0);
  hGallery=control(window,L"LoLSkinGallery",L"皮肤画廊",WS_TABSTOP|WS_VSCROLL,ID_GALLERY,0);
  if(!hGallery) return -1;
  showControl(hGallery,FALSE);
  createRelated(window);
  hViewButtons[0]=control(window,L"BUTTON",L"列表视图",WS_TABSTOP,ID_VIEW_LIST,0);
  hViewButtons[1]=control(window,L"BUTTON",L"画廊视图",WS_TABSTOP,ID_VIEW_GRID,0);
  hDensity[0]=control(window,L"BUTTON",L"缩小画廊卡片",WS_TABSTOP,ID_DENSITY_DOWN,0);
  hDensity[1]=control(window,L"BUTTON",L"恢复标准大小",WS_TABSTOP,ID_DENSITY_RESET,0);
  hDensity[2]=control(window,L"BUTTON",L"放大画廊卡片",WS_TABSTOP,ID_DENSITY_UP,0);
  loadGallerySettings();
  enableDensityButtons();
  hOverviewLink=control(window,L"BUTTON",L"返回概览",WS_TABSTOP,ID_OVERVIEW_LINK,0);
  showControl(hOverviewLink,FALSE);
  hDetailLabel=control(window,L"STATIC",L"皮肤详情",SS_LEFT|SS_ENDELLIPSIS|SS_CENTERIMAGE,0,0);SendMessageW(hDetailLabel,WM_SETFONT,(WPARAM)sectionFont,TRUE);
  hSplash=control(window,L"BUTTON",L"查看原画",WS_TABSTOP,ID_SPLASH,0);
  hCopy=control(window,L"BUTTON",L"复制表格",WS_TABSTOP,ID_COPY,0);
  hDetail=control(window,L"LoLSkinDetailsTable",L"",WS_TABSTOP|WS_VSCROLL|WS_CLIPCHILDREN,0,WS_EX_COMPOSITED);
  for(unsigned i=0;i<ARRAYSIZE(hLeader);i++){
   hLeader[i]=control(hDetail,L"BUTTON",L"",WS_TABSTOP|BS_NOTIFY,ID_HERO_SHORTCUT+(int)i,0);
   showControl(hLeader[i],FALSE);
  }
  createPatchButtons();
  createChartActions();
  createSeriesActions();
  createReviewActions();
  createDetailSteps();
  hInspect=control(window,L"BUTTON",L"查看概览",WS_TABSTOP,ID_INSPECT,0);
  hBack=control(window,L"BUTTON",L"返回列表",WS_TABSTOP,ID_BACK,0);
  hEmptyTitle=control(window,L"STATIC",L"",SS_CENTER|SS_CENTERIMAGE,0,0);
  SendMessageW(hEmptyTitle,WM_SETFONT,(WPARAM)sectionFont,TRUE);
  hEmptyText=control(window,L"STATIC",L"",SS_CENTER,0,0);
  hEmptyAction=control(window,L"BUTTON",L"清空搜索",WS_TABSTOP,ID_EMPTY_ACTION,0);
  for(int i=0;i<HINT_COUNT;i++){
   hHints[i]=control(window,L"BUTTON",L"",WS_TABSTOP,ID_HINT_FIRST+i,0);
   showControl(hHints[i],FALSE);
  }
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
  HWND buttons[]={hRailToggle,hArchive,hPersonal,hLineIndex,hPatchFeed,hClientLink,hShortcuts,hAppearance,hThemeOptions,hUpdate,hSearchFocus,hFilter,hClear,hSplash,hCopy,hImport,hCollectionOverview,hEmptyAction,hInspect,hBack,hGoBack,hOverviewLink,hLeader[0],hLeader[1],hLeader[2],
                  hReview[0],hReview[1],hReview[2],hDetailStep[0],hDetailStep[1],
                  hPatch[0],hPatch[1],hPatch[2],hPatch[3],hFeatureStep[0],hFeatureStep[1],hResetFilters,
                  hViewButtons[0],hViewButtons[1],hDensity[0],hDensity[1],hDensity[2],
                  hHints[0],hHints[1],hHints[2],
                  hChart[0],hChart[1],hChart[2],hChart[3],hChart[4],hChart[5],
                  hSeriesNext,hSeries[0],hSeries[1],hSeries[2],hSeries[3],hSeries[4],hSeries[5],hSeries[6],hSeries[7],
                  tierChoices[0],tierChoices[1],tierChoices[2],tierChoices[3],tierChoices[4],tierChoices[5],tierChoices[6],
                  ownershipChoices[0],ownershipChoices[1],ownershipChoices[2],
                  scopeChoices[0],scopeChoices[1],scopeChoices[2],scopeChoices[3],
                  scopeChoices[4],scopeChoices[5],scopeChoices[6]};
  static ButtonMotion motions[ARRAYSIZE(buttons)];
  motionPreference();
  for(size_t i=0;i<ARRAYSIZE(buttons);i++)SetWindowSubclass(buttons[i],buttonSubclass,1,(DWORD_PTR)&motions[i]);
  enableRapidClicks(hGoBack);
  enableRapidClicks(hBack);
  hTooltip=CreateWindowExW(WS_EX_TOPMOST,TOOLTIPS_CLASSW,NULL,WS_POPUP|TTS_ALWAYSTIP|TTS_NOPREFIX,
                               CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,window,NULL,instance,NULL);
  HWND tooltip=hTooltip;
  if(tooltip){
   addTooltip(tooltip,hRailToggle,L"展开或折叠侧栏（Ctrl+B）");
   addTooltip(tooltip,hArchive,L"皮肤图鉴（Ctrl+1）");
   addTooltip(tooltip,hPersonal,L"我的皮肤（Ctrl+2）");
   const wchar_t *scopeHelp[]={
       L"不限制资料类型",L"道聚城 " STORE_SNAPSHOT_DAY L" 网页目录已匹配的皮肤和形态",
       L"本期道聚城目录明确列出展示截止时间的商品",L"采用国服上线、活动、版本或领取等日期",
       L"采用海外发行日期作参考",L"仅能从战利品数值换算点券金额",
       L"至少一项资料仍待核实，展开档案说明可查看具体项目"};
   for(unsigned i=0;i<ARRAYSIZE(scopeChoices);i++) addTooltip(tooltip,scopeChoices[i],scopeHelp[i]);
   addTooltip(tooltip,hLineIndex,L"浏览客户端皮肤系列（Ctrl+3）");
   addTooltip(tooltip,hPatchFeed,L"查看 " PATCH_LABEL L" 版本全部新皮肤");
   addTooltip(tooltip,hClientLink,LPSTR_TEXTCALLBACKW);
   addTooltip(tooltip,hShortcuts,L"查看键盘快捷键（F1）");
   addTooltip(tooltip,hAppearance,L"切换深浅色。右键或 Alt+↓ 打开外观选项");
   addTooltip(tooltip,hThemeOptions,L"跟随系统、浅色或深色");
   addTooltip(tooltip,hUpdate,SETTINGS_LABEL);
   addTooltip(tooltip,hSearchFocus,L"Ctrl+F 定位搜索框，回车或 ↓ 进入结果，F1 查看快捷键");
   addTooltip(tooltip,hClear,L"清空搜索（Esc）");
   addTooltip(tooltip,hFilter,L"按皮肤品质或当前收藏的拥有状态筛选");
   addTooltip(tooltip,hClientStatus,LPSTR_TEXTCALLBACKW);
   addTooltip(tooltip,hProfiles,LPSTR_TEXTCALLBACKW);
   addTooltip(tooltip,hGoBack,LPSTR_TEXTCALLBACKW);
  addTooltip(tooltip,hBack,LPSTR_TEXTCALLBACKW);
  addTooltip(tooltip,hOverviewLink,L"返回上级概览");
   for(unsigned i=0;i<ARRAYSIZE(hChart);i++) addTooltip(tooltip,hChart[i],LPSTR_TEXTCALLBACKW);
   for(unsigned i=0;i<ARRAYSIZE(hReview);i++) addTooltip(tooltip,hReview[i],LPSTR_TEXTCALLBACKW);
   for(unsigned i=0;i<ARRAYSIZE(hDetailStep);i++) addTooltip(tooltip,hDetailStep[i],LPSTR_TEXTCALLBACKW);
   for(unsigned i=0;i<ARRAYSIZE(hSeries);i++) addTooltip(tooltip,hSeries[i],LPSTR_TEXTCALLBACKW);
   addTooltip(tooltip,hSeriesNext,L"换一组系列关键词");
   for(unsigned i=0;i<ARRAYSIZE(hLeader);i++) addTooltip(tooltip,hLeader[i],LPSTR_TEXTCALLBACKW);
   for(unsigned i=0;i<ARRAYSIZE(hPatch);i++) addTooltip(tooltip,hPatch[i],LPSTR_TEXTCALLBACKW);
   addTooltip(tooltip,hFeatureStep[0],L"上一组皮肤");
   addTooltip(tooltip,hFeatureStep[1],L"下一组皮肤");
   addTooltip(tooltip,hCollectionOverview,L"查看当前收藏或筛选结果的品质分布");
   addTooltip(tooltip,hImport,L"读取当前登录的英雄联盟账号的永久皮肤");
   addTooltip(tooltip,hSplash,L"在主窗口放大原画（Ctrl+Enter）");
   addTooltip(tooltip,hCopy,L"复制选中皮肤的信息（Ctrl+Shift+C）");
   addTooltip(tooltip,hDivider,L"拖动调整宽度，双击恢复默认");
   addTooltip(tooltip,hViewButtons[0],L"列表视图（Ctrl+G 切换）");
   addTooltip(tooltip,hViewButtons[1],L"画廊视图（Ctrl+G 切换，Ctrl+滚轮调整图片大小）");
   addTooltip(tooltip,hDensity[0],L"缩小画廊卡片（Ctrl+−）");
   addTooltip(tooltip,hDensity[1],L"恢复标准大小（Ctrl+0）");
   addTooltip(tooltip,hDensity[2],L"放大画廊卡片（Ctrl++）");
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
 case THUMBS_READY:receiveThumbnails();return 0;
 case SELECTION_SETTLED:
  if(selectionPending) showSelected();
  return 0;
 case WM_ENTERSIZEMOVE:
  sizingWindow=TRUE;
  finishListWheel(-1);
  finishGalleryMotion();
  break;
 case WM_EXITSIZEMOVE:
  sizingWindow=FALSE;
  finishGalleryResize();
  break;
 case WM_DISPLAYCHANGE:clearPaintStore();break;
 case WM_DPICHANGED:changeWindowDpi(window,HIWORD(wp),(const RECT*)lp);return 0;
 case WM_SETTINGCHANGE:{
  BOOL animated=animateControls;
  motionPreference();
  if(animateControls&&!animated&&hWorkspace&&workspaceKind==PAGE_LINES)
   layoutWorkspace(hWorkspace);
  if(!animateControls&&hList&&hDetail){
   completeGroupMotion();
   finishListWheel(-1);
   finishGalleryMotion();
   welcomeMotion(window,FALSE);
   reduceWorkspaceMotion();
   tickDetail(hDetail,SCROLL_TIMER);
   finishContentMotion(hDetail);
   if(related.until) tickRelated(window);
   tickNavigation(window,NAV_TIMER);
   tickNavigation(window,FILTER_TIMER);
   tickNavigation(window,SEARCH_TIMER);
   tickCatalogHover(hList);
   redrawSelectionFeedback(window);
   if(hDivider) updateDividerGrip(hDivider,cursorInside(hDivider));
  }
  if(followSystemTheme&&hAppearance){
   BOOL next=systemDarkTheme();
   if(darkMode!=next){darkMode=next;applyPalette(window);}
  }
  break;
 }
 case WM_WINDOWPOSCHANGED:
  if(IsWindowVisible(window)&&!IsIconic(window)&&!IsZoomed(window)) GetWindowRect(window,&normalWindow);
  break;
 case WM_SIZE:
  if(wp==SIZE_MAXIMIZED) windowWasMaximized=TRUE;
  else if(wp==SIZE_RESTORED) windowWasMaximized=FALSE;
  else if(wp==SIZE_MINIMIZED) clearPaintStore();
  if(hList&&!movingToDpi&&wp!=SIZE_MINIMIZED) layoutAtClientDpi(window);
  return 0;
 case WM_CONTEXTMENU:
  if((HWND)wp==hList||(HWND)wp==hGallery){showSkinMenu(window,lp);return 0;}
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
  limits->ptMinTrackSize.x=width<framePx(640)?width:framePx(640);
  limits->ptMinTrackSize.y=height<framePx(580)?height:framePx(580);
  return 0;
 }
 case WM_COMMAND:
  if(LOWORD(wp)==ID_QUERY&&(HIWORD(wp)==EN_SETFOCUS||HIWORD(wp)==EN_KILLFOCUS)){
   animateToggle(window,SEARCH_TIMER,HIWORD(wp)==EN_SETFOCUS);
   return 0;
  }
  if(LOWORD(wp)==ID_QUERY&&HIWORD(wp)==EN_CHANGE){
   if(compactDetail()) inspectCompact(FALSE);
   updateSearchActions();
   if(!queryComposing) SetTimer(window,1,160,NULL);
   return 0;
  }
  if(LOWORD(wp)==ID_CLEAR){SetWindowTextW(hQuery,L"");KillTimer(window,1);renderCatalog(TRUE,INT_MIN);SetFocus(hQuery);return 0;}
  if(relatedControl(LOWORD(wp))){handleRelated(window,LOWORD(wp));return 0;}
  if(LOWORD(wp)>=ID_HINT_FIRST&&LOWORD(wp)<ID_HINT_FIRST+HINT_COUNT){
   if(!queryComposing&&!applyPendingSearch(window)) chooseSearchHint(window,LOWORD(wp)-ID_HINT_FIRST);
   return 0;
  }
  if(LOWORD(wp)==ID_EMPTY_ACTION){
   if(queryComposing||applyPendingSearch(window)) return 0;
   if(emptyState==EMPTY_COLLECTION){switchCatalogTab(window,FALSE);SetFocus(hQuery);return 0;}
   if(emptyState==EMPTY_PROFILE){
    if(profileCount){SetFocus(hProfiles);SendMessageW(hProfiles,CB_SHOWDROPDOWN,TRUE,0);}
    else {switchCatalogTab(window,FALSE);SetFocus(hQuery);}
    return 0;
   }
   if(emptyState==EMPTY_FILTER){
    resetFilters();
   } else if(emptyState==EMPTY_QUERY){
    if(offerCatalogSearch()){
     wchar_t query[ARRAYSIZE(appliedQuery)];
     GetWindowTextW(hQuery,query,ARRAYSIZE(query));
     switchCatalogTab(window,FALSE);
     SetWindowTextW(hQuery,query);
    } else SetWindowTextW(hQuery,L"");
   } else return 0;
   KillTimer(window,1);renderCatalog(TRUE,INT_MIN);SetFocus(hQuery);return 0;
  }
  if(LOWORD(wp)==ID_VIEW_LIST||LOWORD(wp)==ID_VIEW_GRID||LOWORD(wp)==ID_TOGGLE_VIEW){
   changeResultView(window,LOWORD(wp)==ID_TOGGLE_VIEW?!galleryActive():LOWORD(wp)==ID_VIEW_GRID);
   return 0;
  }
  if(LOWORD(wp)>=ID_DENSITY_DOWN&&LOWORD(wp)<=ID_DENSITY_UP){
   int step=(int)LOWORD(wp)-ID_DENSITY_RESET;
   if(galleryActive()&&IsWindowVisible(hGallery)&&!queryComposing)
    changeGalleryLevel(step?galleryLevel+step:GALLERY_NORMAL,NULL);
   return 0;
  }
  if(LOWORD(wp)==ID_LINE_INDEX){
   if(!hWorkspace&&!queryComposing){
    applyPendingSearch(window);
    openWorkspace(window,PAGE_LINES);
   }
   return 0;
  }
  if(LOWORD(wp)==ID_GO_BACK){goBack(window);return 0;}
  if(LOWORD(wp)==ID_PATCH_FEED&&patchReady){
   if(personalPage||wcscmp(appliedQuery,PATCH_LABEL)||filtersActive) rememberLocation(FALSE);
   if(personalPage) navigate(window,FALSE);
   if(compactDetail()) inspectCompact(FALSE);
   resetFilters();
   SetWindowTextW(hQuery,PATCH_LABEL);
   KillTimer(window,1);
   renderCatalog(TRUE,patchIndex[0]);
   SetFocus(resultControl());
   selectionFeedback(window);
   return 0;
  }
  if(LOWORD(wp)==ID_COLLECTION_OVERVIEW&&personalPage&&emptyState==RESULTS_AVAILABLE){
   returnToOverview();
   return 0;
  }
  if(LOWORD(wp)==ID_OVERVIEW_LINK){
   navigateOverview(window);
   return 0;
  }
  if(LOWORD(wp)==ID_INSPECT||LOWORD(wp)==ID_BACK){inspectCompact(LOWORD(wp)==ID_INSPECT);return 0;}
  if(LOWORD(wp)==ID_FILTER){
   if(showImportWelcome()) return 0;
   inspecting=FALSE;
   filtersOpen=!filtersOpen;
   updateFilterCaption();layout(window);
   animateToggle(window,FILTER_TIMER,filtersOpen);
   return 0;
  }
  if((isFilterChoice(LOWORD(wp))||LOWORD(wp)==ID_RESET_FILTERS)&&HIWORD(wp)==BN_CLICKED){
   applyFilterChoice(window,LOWORD(wp));return 0;
  }
  if(LOWORD(wp)==ID_ART_PREVIEW){
   if(queryComposing) return 0;
   applyPendingSearch(window);
   if(emptyState==RESULTS_AVAILABLE) showArtPreview(window);
   return 0;
  }
  if(LOWORD(wp)==ID_SPLASH){
   if(queryComposing||applyPendingSearch(window)||selected<0||!currentSplash) return 0;
   SetFocus(hDetail);
   closeDetailSelection(hDetail);
   resetDetailMotion(hDetail);
   showArtPreview(window);
   return 0;
  }
  if(LOWORD(wp)==ID_COPY){
   if(!queryComposing){applyPendingSearch(window);copyDetail(window,FALSE);}
   return 0;
  }
  if(LOWORD(wp)==ID_APPEARANCE){chooseAppearance(window,darkMode?ID_THEME_LIGHT:ID_THEME_DARK);return 0;}
  if(LOWORD(wp)==ID_THEME_OPTIONS){showThemeOptions(window);return 0;}
  if(LOWORD(wp)>=ID_THEME_AUTO&&LOWORD(wp)<=ID_THEME_DARK){chooseAppearance(window,LOWORD(wp));return 0;}
  if(LOWORD(wp)==ID_UPDATE){showUpdateSettings(window);return 0;}
  if(LOWORD(wp)==ID_SHORTCUTS){showShortcuts(window);return 0;}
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
   switchCatalogTab(window,personal);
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
  if(hdr->code==TTN_GETDISPINFOW&&
     (hdr->idFrom==(UINT_PTR)hGoBack||hdr->idFrom==(UINT_PTR)hBack)){
   NMTTDISPINFOW *tip=(NMTTDISPINFOW*)lp;
   GetWindowTextW((HWND)hdr->idFrom,tip->szText,ARRAYSIZE(tip->szText));return 0;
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
    /* Single-select lists report the old deselection first. Keep the
       current detail until the destination row is known. */
    if(change->uNewState&LVIS_SELECTED){
     showSelected();
     selectionFeedback(window);
    } else if(!selectionPending){
     selectionPending=TRUE;
     if(!PostMessageW(window,SELECTION_SETTLED,0,0)) showSelected();
    }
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
   case 2:KillTimer(window,2);stageCaption(hCopy,L"复制表格");break;
   case 3:pollUpdateCheck(window);break;
   case 4:KillTimer(window,4);startUpdateCheck(window,0);break;
   case 5:startClientJob(window,FALSE);break;
   case 6:pollClientJob(window);break;
   case 7:redrawSelectionFeedback(window);break;
   case ART_ERROR_TIMER:KillTimer(window,ART_ERROR_TIMER);SetWindowTextW(hSplash,L"查看原画");break;
   case WELCOME_TIMER:welcomeMotion(window,FALSE);break;
   case RELATED_TIMER:tickRelated(window);break;
   case GROUP_MOTION_TIMER:groupMotionTick();break;
   case LIST_WHEEL_TIMER:tickListWheel();break;
   case CATALOG_HOVER_TIMER:tickCatalogHover(hList);break;
   case NAV_TIMER:case FILTER_TIMER:case SEARCH_TIMER:tickNavigation(window,wp);break;
  }
  return 0;
 case WM_DESTROY:
  clearPaintStore();
  discardDirectorySheet();
  releaseWheelRows();
  freeRowImages();
  endPageTurn(&featureTurn);
  endPageTurn(&seriesTurn);
  endPageTurn(&related.turn);
  finishCoverFade();
  freeCoverSurface();
  stopThumbnailLoader();
  freePatchArtwork();
  releaseShades();
  if(splashBitmap) DeleteObject(splashBitmap);
  if(portraitsDC) DeleteDC(portraitsDC);
  if(portraitsBitmap) DeleteObject(portraitsBitmap);
  if(clientThread) CloseHandle(clientThread);
  if(updateThread) CloseHandle(updateThread);
  DeleteObject(font);DeleteObject(titleFont);DeleteObject(boldFont);
  DeleteObject(smallFont);DeleteObject(sectionFont);DeleteObject(iconFont);
  DeleteObject(heroFont);DeleteObject(displayFont);DeleteObject(numberFont);DeleteObject(miniFont);DeleteObject(unitFont);
  for(unsigned i=0;i<2;i++){
      if(pageColors[i]) DeleteObject(pageColors[i]);
      if(surfaceColors[i]) DeleteObject(surfaceColors[i]);
  }
  if(rowSpacing) ImageList_Destroy(rowSpacing);
  PostQuitMessage(0);return 0;
 }
 return DefWindowProcW(window,msg,wp,lp);
}
int WINAPI wWinMain(HINSTANCE app,HINSTANCE previous,LPWSTR cmd,int show){
 (void)previous;(void)cmd;instance=app;
#ifdef LOL_INSTALLED
 BOOL checkOnly=!_wcsicmp(cmd,L"--verify-install");
 int status=openLibrary(checkOnly);
 if(checkOnly||status){
  if(!checkOnly&&status){
   wchar_t note[420];
   swprintf(note,ARRAYSIZE(note),L"无法读取 %ls。文件缺失、损坏或与当前程序版本不一致。\n\n"
            L"请重新打开本版安装包并选择「修复」。收藏和设置会保留。",libraryFileName(status));
   MessageBoxW(NULL,note,L"英雄联盟皮肤图鉴 · 需要修复",MB_OK|MB_ICONWARNING);
  }
  closeLibrary();
  return status;
 }
#endif
 INITCOMMONCONTROLSEX controls={sizeof(controls),ICC_LISTVIEW_CLASSES|ICC_BAR_CLASSES};InitCommonControlsEx(&controls);
 WNDCLASSEXW cls={0};cls.cbSize=sizeof(cls);cls.lpfnWndProc=procedure;cls.hInstance=app;cls.lpszClassName=L"LoLSkinQueryOfflineV1";cls.hCursor=LoadCursorW(NULL,IDC_ARROW);cls.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);cls.hIcon=LoadIconW(app,MAKEINTRESOURCEW(1));cls.hIconSm=cls.hIcon;RegisterClassExW(&cls);
 WNDCLASSEXW details={0};details.cbSize=sizeof(details);details.lpfnWndProc=detailProcedure;details.hInstance=app;details.lpszClassName=L"LoLSkinDetailsTable";details.hCursor=LoadCursorW(NULL,IDC_ARROW);RegisterClassExW(&details);
 WNDCLASSEXW divider={.cbSize=sizeof(divider),.style=CS_DBLCLKS,.lpfnWndProc=dividerProcedure,
                      .hInstance=app,.lpszClassName=L"LoLSkinPaneDivider",.hCursor=LoadCursorW(NULL,IDC_SIZEWE)};
 RegisterClassExW(&divider);
 WNDCLASSEXW secondary={.cbSize=sizeof(secondary),.lpfnWndProc=workspaceProcedure,.hInstance=app,
                        .lpszClassName=L"LoLSkinWorkspace",.hCursor=LoadCursorW(NULL,IDC_ARROW)};
 RegisterClassExW(&secondary);
 WNDCLASSEXW galleryClass={.cbSize=sizeof(galleryClass),.style=CS_DBLCLKS,
                          .lpfnWndProc=galleryProcedure,.hInstance=app,.lpszClassName=L"LoLSkinGallery",
                          .hCursor=LoadCursorW(NULL,IDC_ARROW)};
 RegisterClassExW(&galleryClass);
 HDC dc=GetDC(NULL);frameDpi=scale=GetDeviceCaps(dc,LOGPIXELSY);ReleaseDC(NULL,dc);
 loadUpdateSettings();
 UINT preference=settingsFile[0]?GetPrivateProfileIntW(L"Interface",L"DarkMode",2,settingsFile):2;
 followSystemTheme=preference==2;
 darkMode=followSystemTheme?systemDarkTheme():preference!=0;
 if(settingsFile[0]) {
  int legacy=clamp((int)GetPrivateProfileIntW(L"Interface",L"ListShare",DEFAULT_LIST_SHARE/LEGACY_SCALE,settingsFile),0,FULL_PANE_SHARE/LEGACY_SCALE);
  int fine=(int)GetPrivateProfileIntW(L"Interface",L"ListShareFine",legacy*LEGACY_SCALE,settingsFile);
  listShare=fine>=0&&fine<=FULL_PANE_SHARE&&MulDiv(fine,1,LEGACY_SCALE)==legacy?fine:legacy*LEGACY_SCALE;
 }
 RECT workspace={0,0,GetSystemMetrics(SM_CXSCREEN),GetSystemMetrics(SM_CYSCREEN)};
 SystemParametersInfoW(SPI_GETWORKAREA,0,&workspace,0);
 int initialScale=scale;
 RECT bounds=savedWindowBounds(workspace);
 HWND window=CreateWindowExW(0,cls.lpszClassName,L"英雄联盟 · 皮肤图鉴 v" APP_VERSION_W,
     WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,bounds.left,bounds.top,bounds.right-bounds.left,bounds.bottom-bounds.top,
     NULL,NULL,app,NULL);
 if(!window){
#ifdef LOL_INSTALLED
  closeLibrary();
#endif
  return 1;
 }
 if(initialScale!=frameDpi){
  bounds=savedWindowBounds(workspace);
  SetWindowPos(window,NULL,bounds.left,bounds.top,bounds.right-bounds.left,bounds.bottom-bounds.top,SWP_NOZORDER|SWP_NOACTIVATE);
 }
 normalWindow=bounds;
 if(settingsFile[0]&&GetPrivateProfileIntW(L"Window",L"Maximized",0,settingsFile)&&
    (show==SW_SHOWNORMAL||show==SW_SHOWDEFAULT)) show=SW_SHOWMAXIMIZED;
 ShowWindow(window,show);
 beginContentMotion(hDetail);
 UpdateWindow(window);
 MSG msg={0};
 while(GetMessageW(&msg,NULL,0,0)>0){
  if(backMessage(window,&msg)) continue;
  /* A held toggle must not immediately undo the action in the new view. */
  if(msg.message==WM_KEYDOWN&&(msg.lParam&(1L<<30))&&!queryComposing&&
     (msg.wParam==VK_F1||msg.wParam==VK_ESCAPE||msg.wParam==VK_RETURN||
      ((GetKeyState(VK_CONTROL)&0x8000)&&(msg.wParam=='G'||msg.wParam=='B'||msg.wParam=='3')))) continue;
  if(processWorkspaceMessage(&msg)) continue;
  if(msg.message==WM_SYSKEYDOWN&&msg.wParam==VK_DOWN&&GetFocus()==hAppearance){
   SendMessageW(window,WM_COMMAND,ID_THEME_OPTIONS,0);continue;
  }
  if(msg.message==WM_KEYDOWN&&msg.wParam==VK_ESCAPE&&GetCapture()==hDivider){
   SendMessageW(hDivider,WM_CANCELMODE,0,0);continue;
  }
  if(msg.message==WM_KEYDOWN&&msg.wParam==VK_F1&&!queryComposing){
   showShortcuts(window);
   continue;
  }
  if(msg.message==WM_KEYDOWN&&(GetKeyState(VK_CONTROL)&0x8000)){
   if(msg.hwnd==hQuery&&GetFocus()==hQuery&&!queryComposing&&
      !(GetKeyState(VK_SHIFT)&0x8000)&&!(GetKeyState(VK_MENU)&0x8000)){
    if(msg.wParam=='A'){SendMessageW(hQuery,EM_SETSEL,0,-1);continue;}
    if(msg.wParam==VK_BACK||msg.wParam==VK_DELETE){
     eraseSearchWord(hQuery,msg.wParam==VK_BACK);
     continue;
    }
   }
   UINT command=0;
   switch(msg.wParam){
   case VK_RETURN:
    if(!queryComposing&&!showImportWelcome()) command=ID_ART_PREVIEW;
    break;
   case 'F':command=ID_SEARCH_FOCUS;break;
   case 'G':if(!queryComposing) command=ID_TOGGLE_VIEW;break;
   case 'B':command=ID_RAIL_TOGGLE;break;
   case '1':command=ID_ARCHIVE;break;
   case '2':command=ID_PERSONAL;break;
   case '3':if(!queryComposing) command=ID_LINE_INDEX;break;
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
  if(msg.message==WM_KEYDOWN&&GetFocus()==hGallery&&galleryKey(msg.wParam)) continue;
  if(msg.message==WM_KEYDOWN&&detailNavigation(msg.wParam)) continue;
  if(msg.message==WM_KEYDOWN&&overviewNavigation(msg.wParam)) continue;
  if(msg.message==WM_KEYDOWN&&!queryComposing&&relatedNavigation(msg.wParam)) continue;
  if(msg.message==WM_KEYDOWN&&msg.wParam==VK_RETURN&&!queryComposing){
   /* Owner-drawn buttons do not advertise a default dialog action. Bind
      Enter to the focused button only, leaving edits and combo boxes alone. */
   HWND button=GetFocus();
   DWORD_PTR motion;
   if(button==msg.hwnd&&button&&GetWindowSubclass(button,buttonSubclass,1,&motion)){
    if(!(msg.lParam&(1L<<30))&&IsWindowVisible(button)&&IsWindowEnabled(button))
     SendMessageW(button,BM_CLICK,0,0);
    continue;
   }
  }
  if(msg.message==WM_KEYDOWN&&msg.wParam==VK_RETURN&&GetFocus()==hList){
   handleCatalogKey(window,VK_RETURN);
   continue;
  }
  if(msg.message==WM_KEYDOWN&&msg.wParam==VK_ESCAPE&&selectionEdit&&GetFocus()==selectionEdit){
   closeDetailSelection(hDetail);continue;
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
  if(msg.message==WM_KEYDOWN&&msg.wParam==VK_ESCAPE&&!queryComposing&&!compactWindow&&
     emptyState==RESULTS_AVAILABLE&&ListView_GetNextItem(hList,-1,LVNI_SELECTED)>=0&&
     (GetFocus()==resultControl()||GetFocus()==hDetail||IsChild(hDetail,GetFocus())||
      GetFocus()==hCopy||GetFocus()==hSplash)){
   returnToOverview();
   continue;
  }
  if(!IsDialogMessageW(window,&msg)){
   TranslateMessage(&msg);
   DispatchMessageW(&msg);
  }
 }
#ifdef LOL_INSTALLED
 closeLibrary();
#endif
 return (int)msg.wParam;
}
