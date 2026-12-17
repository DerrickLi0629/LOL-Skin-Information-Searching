#ifndef LOL_EMPTY_VIEW_H
#define LOL_EMPTY_VIEW_H
#include "search_hints.h"

typedef struct {
    RECT art,title,text,action,heading,chips[HINT_COUNT];
    int visible;
} EmptyLayout;

static EmptyLayout emptyLayout(PageLayout p) {
    int w=p.end-p.left,top=p.top-px(40),h=p.bottom-top;
    int mid=(p.left+p.end)/2;
    int line=max(1,min(w-px(22),px(560)));
    int art=h>=px(428)?px(94):h>=px(315)?px(68):h>=px(212)?px(50):0;
    int buttons=h>=px(324)?hintCount:0;
    int gap=h<px(386)?px(12):px(27),chipH=px(h<px(386)?50:60);
    int body=px(132)+(buttons?gap+px(38)+chipH:0);
    int y=top+max(0,MulDiv(h-body-art,43,100));
    int x=mid-line/2;
    EmptyLayout layout={.art=boxAt(mid-px(118),y,px(236),art),.visible=buttons};
    y+=art;
    layout.title=boxAt(x,y,line,px(38));
    layout.text=boxAt(x,y+px(43),line,px(44));
    layout.action=boxAt(mid-px(72),y+px(91),px(144),px(38));
    if(buttons){
        int span=min(w-px(34),px(646)),space=px(10);
        int cardW=min(px(212),(span-(buttons-1)*space)/buttons);
        int area=cardW*buttons+(buttons-1)*space;
        int left=mid-area/2;
        y+=px(132)+gap;
        layout.heading=boxAt(mid-span/2,y,span,px(29));
        for(int i=0;i<buttons;i++)
            layout.chips[i]=boxAt(left+(space+cardW)*i,y+px(38),cardW,chipH);
    }
    return layout;
}

static void placeEmptyControls(PageLayout p,Placements *moves) {
    if(showImportWelcome()){
        placeWelcome(p,moves);
        return;
    }
    EmptyLayout page=emptyLayout(p);
    RECT boxes[]={page.title,page.text,page.action};
    HWND controls[]={hEmptyTitle,hEmptyText,hEmptyAction};
    for(unsigned i=0;i<ARRAYSIZE(controls);i++){
        RECT r=boxes[i];place(moves,controls[i],r.left,r.top,r.right-r.left,r.bottom-r.top);
    }
    for(int i=0;i<page.visible;i++){
        RECT r=page.chips[i];place(moves,hHints[i],r.left,r.top,r.right-r.left,r.bottom-r.top);
    }
}

static void showEmptyHints(PageLayout p) {
    int count=emptyState==RESULTS_AVAILABLE||showImportWelcome()?0:emptyLayout(p).visible;
    for(int i=0;i<HINT_COUNT;i++){
        if(i>=count&&GetFocus()==hHints[i]&&IsWindowVisible(hQuery)) SetFocus(hQuery);
        showControl(hHints[i],i<count);
    }
}

static void paintEmptyGraphic(HDC dc,RECT box) {
    int h=box.bottom-box.top;
    if(h<1) return;
    int cx=(box.left+box.right)/2,cy=(box.top+box.bottom)/2;
    int side=h*72/100;
    COLORREF ink=focusInk(),tint=blendColor(C_SURFACE,ink,darkMode?10:7);
    COLORREF arc=blendColor(C_SURFACE,ink,darkMode?26:33);
    COLORREF secondary=personalPage?darkMode?C_GOLD:RGB(132,96,34):collectionInk();
    int span=min(px(109),h*139/100);
    ringShape(dc,cx,cy,span,h/4,arc,1);
    gleam(dc,cx-span,cy,h/16,h/10,secondary);
    gleam(dc,cx+span,cy,h/17,h/12,ink);
    gleam(dc,cx+h*49/100,cy-h*26/100,h/13,h/10,secondary);
    ringShape(dc,cx,cy,side/2+px(5),side/2+px(5),arc,1);
    RECT badge=boxAt(cx-side/2,cy-side/2,side,side);
    int diameter=MulDiv(side,96,scale);
    rounded(dc,badge,tint,arc,diameter);
    int d=max(1,px(2));
    if(emptyState==EMPTY_QUERY){
        int radius=side/6;
        int ox=cx-radius/3,oy=cy-radius/3;
        ringShape(dc,ox,oy,radius,radius,ink,d);
        POINT handle[]={{ox+radius*7/10,oy+radius*7/10},{ox+radius*17/10,oy+radius*17/10}};
        linePath(dc,handle,2,ink,d);
        gleam(dc,ox,oy,max(1,radius/3),max(1,radius/2),ink);
    } else if(emptyState==EMPTY_FILTER){
        int r=side/4;
        for(int i=-1;i<=1;i++){
            int y=cy+i*side/7,x=cx+(i==0?r/2:-r/3);
            fillColor(dc,boxAt(cx-r,y-d/2,2*r,d),ink);
            rounded(dc,boxAt(x-d*2,y-d*2,d*4,d*4),tint,ink,9);
        }
    } else drawCollectionAlbum(dc,badge);
}

static void paintEmptyPanel(HDC dc,PageLayout p) {
    if(showImportWelcome()){paintWelcome(dc,p);return;}
    EmptyLayout page=emptyLayout(p);
    paintEmptyGraphic(dc,page.art);
    if(!page.visible) return;
    RECT row=page.heading;
    int width=labelWidth(dc,smallFont,hintHeading)+px(28);
    int x=(row.left+row.right)/2,y=(row.top+row.bottom)/2;
    fillColor(dc,(RECT){row.left,y,x-width/2,y+1},C_LINE);
    fillColor(dc,(RECT){x+width/2,y,row.right,y+1},C_LINE);
    labelLine(dc,row,smallFont,C_MUTED,hintHeading,DT_CENTER);
}

static void drawHint(const DRAWITEMSTRUCT *item) {
    HDC dc=item->hDC;
    RECT r=item->rcItem;
    fillColor(dc,r,C_SURFACE);
    unsigned index=item->CtlID-ID_HINT_FIRST;
    if(index>=(unsigned)hintCount) return;
    const SearchHint *hint=hints+index;
    ButtonState state=buttonState(item->hwndItem,item->itemState&ODS_SELECTED,FALSE);
    int inset=MulDiv(px(2),state.press,100);
    InflateRect(&r,-inset,-inset);
    COLORREF ink=hint->kind==HINT_TIER?tierColor(hint->word):focusInk();
    COLORREF fill=blendColor(palette->header,ink,(state.hover+state.press)/9);
    rounded(dc,r,fill,blendColor(C_LINE,ink,19+state.hover*57/100),17);
    int w=r.right-r.left,mid=(r.top+r.bottom)/2;
    int available=w-px(20);
    HFONT face=w<px(156)?smallFont:boldFont;
    int tw=labelWidth(dc,face,hint->word);
    if(tw>available) face=miniFont;
    BOOL withIcon=w>=px(158)&&tw<=available-px(47);
    BOOL withArrow=withIcon&&tw<=available-px(72);
    int start=r.left+px(10);
    if(withIcon){
        RECT iconBox=boxAt(start+px(2),mid-px(16),px(32),px(32));
        if(hint->kind==HINT_SEARCH&&hint->skin>=0&&
           (hint->count==1||!wcscmp(skins[hint->skin].hero,hint->word))){
            drawPortrait(dc,portraitIndex(skins[hint->skin].id),iconBox);
        } else {
            COLORREF base=blendColor(fill,ink,15);
            rounded(dc,iconBox,base,base,12);
            if(hint->kind==HINT_TIER) lozenge(dc,boxAt(iconBox.left+px(11),mid-px(7),px(10),px(14)),ink);
            else symbol(dc,iconBox,hint->kind==HINT_SEARCH?0xE721:0xE73E,ink);
        }
        start+=px(45);
    }
    int end=r.right-px(withArrow?32:10);
    int align=withIcon?DT_LEFT:DT_CENTER;
    labelLine(dc,(RECT){start,mid-px(21),end,mid+px(1)},face,
              hint->kind==HINT_TIER?ink:C_TEXT,hint->word,align);
    wchar_t count[32];swprintf(count,ARRAYSIZE(count),L"%d 款皮肤",hint->count);
    labelLine(dc,(RECT){start,mid,end,mid+px(21)},miniFont,C_MUTED,count,align);
    if(withArrow){
        int shift=MulDiv(px(3),state.hover,100);
        symbol(dc,boxAt(r.right-px(31)+shift,mid-px(10),px(20),px(20)),0xE76C,ink);
    }
    if((item->itemState&ODS_FOCUS)&&!(item->itemState&ODS_NOFOCUSRECT))
        focusOutline(dc,r,ink,3);
}

static BOOL offerCatalogSearch(void) {
    return personalPage&&emptyState==EMPTY_QUERY&&searchCounts.catalog>0;
}

static void emptyCopy(EmptyState state) {
    const wchar_t *title=L"",*message=L"",*action=L"";
    wchar_t reason[160];
    switch(state){
    case EMPTY_PROFILE:
        if(!profileCount){
            title=L"导入你的皮肤收藏";
            message=L"登录英雄联盟客户端并进入大厅，导入永久皮肤。\n收藏按账号保存在本机，离线也能查看。";
            action=L"浏览图鉴";
        } else {
            title=L"选择要浏览的收藏";
            message=L"选择一个已保存的账号，离线也能浏览它的皮肤。";
            action=L"选择账号";
        }
        break;
    case EMPTY_COLLECTION:
        title=L"这份收藏还没有皮肤";
        message=L"进入游戏大厅后，使用上方的导入按钮刷新收藏。";
        action=L"浏览图鉴";
        break;
    case EMPTY_FILTER:
        title=L"当前筛选没有结果";
        swprintf(reason,ARRAYSIZE(reason),L"重置筛选后可查看 %d 款皮肤。%ls",
                 searchCounts.beforeFilters,*displayedQuery.words?L"搜索词会保留。":L"");
        message=reason;action=L"重置筛选";
        break;
    case EMPTY_QUERY:
        title=personalPage?L"当前收藏没有匹配的皮肤":L"未找到匹配的皮肤";
        message=displayedQuery.exactId?L"请核对完整的皮肤 ID，或试试皮肤名。":
                L"试试英雄名、系列名或完整的皮肤 ID。";
        action=L"清空搜索";
        if(offerCatalogSearch()){
            swprintf(reason,ARRAYSIZE(reason),L"图鉴中有 %d 款皮肤符合这个关键词。",searchCounts.catalog);
            message=reason;action=L"在图鉴中查找";
        }
        break;
    default:break;
    }
    SendMessageW(hEmptyTitle,WM_SETFONT,(WPARAM)displayFont,FALSE);
    SetWindowTextW(hEmptyTitle,title);
    SetWindowTextW(hEmptyText,message);
    SetWindowTextW(hEmptyAction,action);
}

#endif
