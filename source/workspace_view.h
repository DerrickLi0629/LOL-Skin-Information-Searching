#ifndef LOL_WORKSPACE_VIEW_H
#define LOL_WORKSPACE_VIEW_H

/* Secondary tasks share the client area. Keep the catalog alive (and fully
   clipped) underneath so the user's selection, scroll range and query survive. */
enum { ART_ERROR_TIMER=46 };
enum { PAGE_ART=1,PAGE_HELP,PAGE_SETTINGS,PAGE_LINES };
enum { PAGE_BACK=350, PAGE_REPO=301,PAGE_SAVE=302,PAGE_RELEASE=303,PAGE_DEFAULT=304 };
static HWND hWorkspace,workspaceOrigin;
static int workspaceKind;
#include "line_index.h"
static ButtonMotion pageButtons[10+SHELF_SLOTS+STRIP_COUNT];
static unsigned pageButtonCount;
#include "art_toolbar.h"
#include "art_info.h"

static void describeArtInfo(HWND page) {
    wchar_t text[320]=L"展开皮肤资料（I）";
    if(artView.infoTrack.to){
        const Skin *skin=&skins[artView.rows[artView.index]];
        const wchar_t **fields=skin->cells;
        swprintf(text,ARRAYSIZE(text),L"收起皮肤资料（I） · %ls %ls，%ls %ls，"
                 L"获取方式 %ls，是否限定 %ls，官服稀有度 %ls",
                 skin->review.priceBasis,fields[FIELD_PRICE],skin->review.dateBasis,
                 fields[FIELD_DATE],fields[FIELD_ACCESS],
                 fields[FIELD_LIMITED],fields[FIELD_RARITY]);
    }
    SetDlgItemTextW(page,ART_INFO,text);
}

static void changeArtTitle(HWND page) {
    wchar_t text[280];
    const Skin *skin=&skins[artView.rows[artView.index]];
    swprintf(text,ARRAYSIZE(text),L"%ls  ·  %ls  %d / %d",skin->name,
             artView.fromRelated?L"其他皮肤原画":L"原画预览",artView.index+1,artView.count);
    SetWindowTextW(page,text);
    if(artView.infoTrack.to) describeArtInfo(page);
    clearStripHint(page);
    arrangeFilmstrip(page);
}

static HWND pageButton(HWND page,int id,const wchar_t *text) {
    HWND h=control(page,L"BUTTON",text,WS_TABSTOP,id,0);
    if(h&&pageButtonCount<ARRAYSIZE(pageButtons))
        SetWindowSubclass(h,buttonSubclass,1,(DWORD_PTR)&pageButtons[pageButtonCount++]);
    return h;
}

static void closeWorkspace(void);
#include "line_view.h"

static void refreshArtControls(HWND page) {
    int scaleValue=artView.scaleTrack.to;
    wchar_t label[24];
    if(scaleValue%10) swprintf(label,ARRAYSIZE(label),L"%d.%d%%",scaleValue/10,scaleValue%10);
    else swprintf(label,ARRAYSIZE(label),L"%d%%",scaleValue/10);
    SetDlgItemTextW(page,ART_FIT,label);
    RECT rc;GetClientRect(page,&rc);
    RECT area=artArea(page);
    RECT top=rc;top.bottom=area.top;
    InvalidateRect(page,&top,FALSE);
    if(artView.count==1){
        rc.top=area.bottom;
        InvalidateRect(page,&rc,FALSE);
    }
    EnableWindow(GetDlgItem(page,ART_PLUS),scaleValue<MAX_SCALE);
    EnableWindow(GetDlgItem(page,ART_MINUS),scaleValue>FIT_SCALE);
}

/* A draft can outlive a background request. Show the last check (and its
   release link) only while it describes the field shown on this page. */
typedef struct {
    wchar_t name[ARRAYSIZE(repository)];
    BOOL valid,changed,saveFailed;
} UpdateDraft;
static UpdateDraft updateDraft;
#ifdef LOL_INSTALLED
static BOOL onLocalPane(void);
#endif

static void refreshSettingsPage(void) {
    if(!hWorkspace||workspaceKind!=PAGE_SETTINGS) return;
    HWND edit=GetDlgItem(hWorkspace,PAGE_REPO),save=GetDlgItem(hWorkspace,PAGE_SAVE);
    if(!edit||!save) return;
    wchar_t raw[256];
    GetWindowTextW(edit,raw,ARRAYSIZE(raw));
    UpdateDraft *d=&updateDraft;
    d->valid=parseRepositoryInput(raw,d->name,ARRAYSIZE(d->name));
    d->changed=!d->valid||wcscmp(repository,canonicalUpdateRepository(d->name))!=0;
    BOOL checking=updateThread!=NULL;
    BOOL allowed=!checking&&d->valid&&(d->changed||*d->name);
    const wchar_t *action=checking?L"正在检查…":!d->valid?L"保存并检查":
        !*d->name?(d->changed?L"暂停检查":L"已暂停"):
        d->changed?L"保存并检查":L"立即检查";
    EnableWindow(save,allowed);
    SetWindowTextW(save,action);
    EnableWindow(GetDlgItem(hWorkspace,PAGE_DEFAULT),!checking);
    BOOL release=!d->changed&&updateURL[0]!=0;
#ifdef LOL_INSTALLED
    release=release&&!onLocalPane();
#endif
    showControl(GetDlgItem(hWorkspace,PAGE_RELEASE),release);
    InvalidateRect(hWorkspace,NULL,FALSE);
}

static void commitUpdateDraft(HWND page) {
    if(updateThread) return;
    if(!updateDraft.valid){
        SetFocus(GetDlgItem(page,PAGE_REPO));
        return;
    }
    updateDraft.saveFailed=FALSE;
    if(!updateDraft.changed){
        if(*repository) startUpdateCheck(GetParent(page),TRUE);
    } else if(!applyUpdateSettings(GetParent(page),updateDraft.name)){
        updateDraft.saveFailed=TRUE;
        refreshSettingsPage();
        return;
    }
    SetDlgItemTextW(page,PAGE_REPO,repository);
}

typedef struct {
    RECT card,title,summary,caption,field,hint,note;
    int actions;
} SettingsLayout;

static SettingsLayout settingsLayout(RECT rc) {
    int w=min(rc.right-px(42),px(660)),h=min(rc.bottom-px(92),px(385));
    int y=px(64)+max(px(14),(rc.bottom-px(64)-h)/3);
    SettingsLayout p={0};
    p.card=boxAt((rc.right-w)/2,y,w,h);
    /* Save height in whitespace before shortening the status message. The
       editor and its painted outline must move together on DPI changes. */
    BOOL tight=h<px(368);
    int x=p.card.left+px(26),end=p.card.right-px(26);
    p.title=(RECT){x,y+px(tight?10:18),end,y+px(tight?42:52)};
    p.summary=(RECT){x,y+px(tight?42:54),end,y+px(tight?66:82)};
    p.caption=(RECT){x,y+px(tight?69:89),end,y+px(tight?97:119)};
    p.field=(RECT){x,y+px(tight?98:123),end,y+px(tight?144:169)};
    p.hint=(RECT){x,y+px(tight?145:172),end,y+px(tight?171:201)};
    p.actions=p.card.bottom-px(tight?54:64);
    p.note=(RECT){x,y+px(tight?180:216),end,p.actions-px(tight?12:26)};
    return p;
}

#ifdef LOL_INSTALLED
#include "runtime/maintenance_view.h"
static BOOL onLocalPane(void) {return localFiles.visible;}
#endif

static void refreshThumbnail(int skin) {
    if(hWorkspace&&workspaceKind==PAGE_LINES){refreshShelfArt(skin);return;}
    if(hWorkspace&&workspaceKind==PAGE_ART){
        for(int i=0;i<stripLength;i++)
            if(artView.rows[stripStart+i]==skin)
                InvalidateRect(GetDlgItem(hWorkspace,ART_THUMB+i),NULL,FALSE);
        return;
    }
    refreshLeaderImages(skin);
    refreshSeriesImage(skin);
    refreshDetailSteps(skin);
    refreshRelatedThumbnail(skin);
    if(galleryActive()) refreshGalleryThumbnail(skin);
    else refreshListArtwork(skin);
    for(int i=0;i<visibleFeatures();i++)
        if(featureAt(i)==skin&&hPatch[i]) InvalidateRect(hPatch[i],NULL,FALSE);
}

static void layoutArtPage(HWND page) {
    RECT area=artArea(page);
    if(IsRectEmpty(&area)) return;
    clearStripHint(page);
    resizeArt(page,area);
    ArtTools tools=artTools(area.right,artView.count);
    Placements moves={0};
    const int ids[]={PAGE_BACK,ART_INFO,ART_PURE,ART_MINUS,ART_FIT,ART_PLUS,ART_PREV,ART_NEXT};
    RECT client;GetClientRect(page,&client);
    int y=artRailTop(client)+px(19);
    const RECT boxes[]={tools.back,tools.info,tools.mode,tools.minus,tools.fit,tools.plus,
                        boxAt(px(18),y,px(102),px(36)),
                        boxAt(area.right-px(120),y,px(102),px(36))};
    for(unsigned i=0;i<ARRAYSIZE(ids);i++){
        RECT r=boxes[i];
        if(ids[i]!=ART_PREV&&ids[i]!=ART_NEXT) OffsetRect(&r,0,area.top-px(64));
        place(&moves,GetDlgItem(page,ids[i]),r.left,r.top,r.right-r.left,r.bottom-r.top);
    }
    applyPlacements(&moves);
    for(unsigned i=0;i<ARRAYSIZE(ids);i++){
        HWND h=GetDlgItem(page,ids[i]);
        if(!h) continue;
        showControl(h,artView.hidden<MOTION_FULL);
        if(artView.hidden<MOTION_FULL) InvalidateRect(h,NULL,FALSE);
    }
    arrangeFilmstrip(page);
    InvalidateRect(page,NULL,FALSE);
}

static void dismissArtHint(HWND page) {
    if(!artView.pureHint) return;
    artView.pureHint=FALSE;
    KillTimer(page,ART_HINT_TIMER);
    RECT bar;GetClientRect(page,&bar);
    bar.bottom=px(78);
    InvalidateRect(page,&bar,FALSE);
}

enum { PURE_HINT_MS=2050, HINT_SHOW_MS=128,HINT_HIDE_MS=234 };

static void tickPureHint(HWND page) {
    if(!artView.pureHint) return;
    uint64_t age=motionNow()-artView.hintStart;
    if(age>=PURE_HINT_MS){dismissArtHint(page);return;}
    unsigned delay=MOTION_FRAME;
    if(!animateControls) delay=(unsigned)(PURE_HINT_MS-age);
    else if(age>=HINT_SHOW_MS&&age<PURE_HINT_MS-HINT_HIDE_MS)
        delay=(unsigned)(PURE_HINT_MS-HINT_HIDE_MS-age);
    if(!SetTimer(page,ART_HINT_TIMER,delay,NULL)){dismissArtHint(page);return;}
    RECT bar=artArea(page);
    bar.bottom=bar.top+px(78);
    InvalidateRect(page,&bar,FALSE);
}

static void buildPureHint(ArtInset *in,HDC dc,HDC frame,RECT bounds) {
    if(artView.hidden!=MOTION_FULL) return;
    uint64_t age=motionNow()-artView.hintStart;
    if(age>=PURE_HINT_MS) return;
    int phase=100;
    if(animateControls){
        unsigned from=easeOut(motionPhase(age,HINT_SHOW_MS));
        unsigned to=easeOut(motionPhase(PURE_HINT_MS-age,HINT_HIDE_MS));
        phase=MulDiv(min(from,to),100,MOTION_FULL);
    }
    const wchar_t *tip=L"移到左上角显示返回键    ·    右键显示工具栏";
    int width=min(bounds.right-px(20),labelWidth(dc,smallFont,tip)+px(40)),h=px(37);
    RECT box=boxAt((bounds.right-width)/2,px(23),width,h);
    HDC layer=beginArtInset(in,dc,frame,box,phase);
    if(!layer) return;
    RECT caption=boxAt(0,0,width,h);
    rounded(layer,caption,RGB(13,25,41),RGB(83,109,135),18);
    labelLine(layer,caption,smallFont,RGB(236,242,250),tip,DT_CENTER);
}

static void tickArtTools(HWND page,BOOL finish) {
    ArtPreview *v=&artView;
    uint64_t now=motionNow();
    BOOL done=finish||!animateControls||motionDone(&v->toolsTrack,now);
    v->hidden=done?v->toolsTrack.to:motionValue(&v->toolsTrack,now);
    if(done){
        KillTimer(page,ART_TOOLS_TIMER);
        v->toolsTrack.duration=0;
    }
    layoutArtPage(page);
    if(done&&v->hidden==MOTION_FULL){
        v->hintStart=motionNow();
        v->pureHint=SetTimer(page,ART_HINT_TIMER,animateControls?MOTION_FRAME:PURE_HINT_MS,NULL)!=0;
    } else if(done&&GetFocus()==page) SetFocus(GetDlgItem(page,PAGE_BACK));
}

static void tickArtInfo(HWND page,BOOL finish) {
    Motion *track=&artView.infoTrack;
    uint64_t now=motionNow();
    BOOL done=finish||!animateControls||motionDone(track,now);
    int next=done?track->to:motionValue(track,now);
    if(done){
        KillTimer(page,ART_INFO_TIMER);
        track->duration=0;
    }
    if(artView.info!=next){
        artView.info=next;
        layoutArtPage(page);
    }
}

static void setPureArt(HWND page,BOOL pure) {
    int target=pure?MOTION_FULL:0;
    if(artView.dragging||artMap.dragging||artView.toolsTrack.to==target) return;
    dismissArtHint(page);
    if(pure) SetFocus(page);
    if(artView.infoTrack.duration) tickArtInfo(page,TRUE);
    tickArtScale(page,TRUE);
    clearArtMap(page);
    unsigned ms=animateControls?205:0;
    artView.toolsTrack=(Motion){motionNow(),artView.hidden,target,ms};
    tickArtTools(page,!ms||!SetTimer(page,ART_TOOLS_TIMER,MOTION_FRAME,NULL));
}

static void toggleArtInfo(HWND page) {
    if(artView.dragging||artMap.dragging) return;
    BOOL reveal=artView.toolsTrack.to!=0;
    int target=reveal||!artView.infoTrack.to?MOTION_FULL:0;
    HWND button=GetDlgItem(page,ART_INFO);
    SendMessageW(button,BM_SETCHECK,target?BST_CHECKED:BST_UNCHECKED,0);
    dismissArtHint(page);
    tickArtScale(page,TRUE);
    clearArtMap(page);
    unsigned ms=animateControls&&!reveal?188:0;
    artView.infoTrack=(Motion){motionNow(),artView.info,target,ms};
    describeArtInfo(page);
    tickArtInfo(page,!ms||!SetTimer(page,ART_INFO_TIMER,MOTION_FRAME,NULL));
    if(reveal) setPureArt(page,FALSE);
}

static void layoutWorkspace(HWND page) {
    RECT rc;GetClientRect(page,&rc);
    if(workspaceKind==PAGE_ART){
        layoutArtPage(page);
        return;
    }
    RECT back=backButtonBox();
    MoveWindow(GetDlgItem(page,PAGE_BACK),back.left,back.top,back.right-back.left,back.bottom-back.top,TRUE);
    if(workspaceKind==PAGE_LINES){
        stopShelfMotion(page);
        layoutShelf(page,TRUE);
        return;
    }
    if(workspaceKind==PAGE_SETTINGS){
        SettingsLayout p=settingsLayout(rc);
#ifdef LOL_INSTALLED
        layoutMaintenance(page,&p,rc.right);
#endif
        MoveWindow(GetDlgItem(page,PAGE_REPO),p.field.left+px(14),p.field.top+px(11),
                   p.field.right-p.field.left-px(28),px(25),TRUE);
        MoveWindow(GetDlgItem(page,PAGE_DEFAULT),p.field.left,p.actions,px(112),px(38),TRUE);
        MoveWindow(GetDlgItem(page,PAGE_SAVE),p.field.right-px(134),p.actions,px(134),px(38),TRUE);
        MoveWindow(GetDlgItem(page,PAGE_RELEASE),p.field.right-px(272),p.actions,px(126),px(38),TRUE);
    }
    InvalidateRect(page,NULL,FALSE);
}

static void paintPageButton(const DRAWITEMSTRUCT *item) {
    if(item->CtlID==PAGE_BACK){drawBackButton(item);return;}
    if(workspaceKind==PAGE_LINES&&item->CtlID>=SHELF_QUERY){
        paintShelfButton(item);return;
    }
    if(item->CtlID>=ART_THUMB&&item->CtlID<ART_THUMB+STRIP_COUNT){
        paintStripItem(item);
        return;
    }
    HWND h=item->hwndItem;
    int id=item->CtlID;
    HDC dc=item->hDC;
    RECT box=item->rcItem;
    BOOL disabled=(item->itemState&ODS_DISABLED)!=0;
    ButtonState state=buttonState(h,item->itemState&ODS_SELECTED,FALSE);
    COLORREF ink=focusInk();
    BOOL primary=id==PAGE_SAVE||id==PAGE_RELEASE||(id==ART_INFO&&artView.infoTrack.to);
#ifdef LOL_INSTALLED
    if(workspaceKind==PAGE_SETTINGS)
        primary=primary||id==SET_VERIFY||id==(localFiles.visible?SET_LOCAL:SET_UPDATES);
#endif
    COLORREF fill=primary?blendColor(C_SURFACE,ink,17):palette->header;
    COLORREF edge=primary?blendColor(C_LINE,ink,55):C_LINE;
    COLORREF text=disabled?C_MUTED:primary?ink:C_TEXT;
    if(disabled&&primary){fill=palette->disabled;edge=C_LINE;}
    fillColor(dc,box,C_SURFACE);
    rounded(dc,box,blendColor(fill,ink,(state.hover+state.press)/9),
            blendColor(edge,ink,state.hover*7/10),14);
    OffsetRect(&box,0,MulDiv(px(1),state.press,100));
    if(id==ART_PURE||id==ART_INFO){
        wchar_t glyph=id==ART_INFO?0xE946:0xE740;
        if(box.right-box.left<=px(45)) symbol(dc,box,glyph,ink);
        else {
            symbol(dc,boxAt(box.left+px(7),box.top,px(21),box.bottom-box.top),glyph,ink);
            labelLine(dc,boxAt(box.left+px(31),box.top,px(34),box.bottom-box.top),boldFont,text,
                      id==ART_INFO?L"资料":L"纯图",DT_LEFT);
            RECT cap=boxAt(box.right-px(27),(box.top+box.bottom)/2-px(10),px(19),px(20));
            rounded(dc,cap,C_SURFACE,C_LINE,7);
            labelLine(dc,cap,miniFont,C_MUTED,id==ART_INFO?L"I":L"F",DT_CENTER);
        }
    } else if(id==ART_MINUS||id==ART_PLUS){
        symbol(dc,box,id==ART_PLUS?0xE710:0xE738,disabled?blendColor(C_SURFACE,C_MUTED,50):ink);
    } else {
        if(id==ART_PREV||id==ART_NEXT){
            BOOL right=id==ART_NEXT;
            RECT part=box;
            if(right){part.left=box.right-px(35);box.right-=px(23);}
            else{part.right=box.left+px(35);box.left+=px(23);}
            int delta=MulDiv(px(3),state.hover,100);
            OffsetRect(&part,right?delta:-delta,0);
            symbol(dc,part,right?0xE76C:0xE76B,ink);
        }
        wchar_t label[80];GetWindowTextW(h,label,ARRAYSIZE(label));
        labelLine(dc,box,boldFont,text,label,DT_CENTER);
    }
    if((item->itemState&ODS_FOCUS)&&!(item->itemState&ODS_NOFOCUSRECT))
        focusOutline(dc,item->rcItem,ink,3);
}

static void paintPageHeading(HDC dc,RECT rc) {
    fillColor(dc,boxAt(0,0,rc.right,px(64)),C_SURFACE);
    fillColor(dc,boxAt(0,px(64)-1,rc.right,1),C_LINE);
    int x=px(72),end=rc.right-px(24);
    if(workspaceKind==PAGE_ART){
        drawArtHeading(dc,rc.right);
    } else {
        labelLine(dc,(RECT){x,0,end-px(160),px(64)},sectionFont,C_TEXT,
                  workspaceKind==PAGE_HELP?L"键盘快捷键":SETTINGS_LABEL,DT_LEFT);
        if(workspaceKind==PAGE_HELP&&rc.right>=px(536)){
            RECT note={x+px(145),0,end-px(108),px(64)};
            labelLine(dc,note,smallFont,C_MUTED,rc.right>=px(760)?
                      L"按 Tab 切换焦点，按 Shift + Tab 返回上一项。":L"Tab 切换焦点",DT_CENTER);
        }
        labelLine(dc,(RECT){end-px(100),0,end,px(64)},smallFont,C_MUTED,L"Esc  返回",DT_RIGHT);
    }
}

static void paintArtPage(HWND page,HDC dc,RECT rc,RECT dirty) {
    RECT area=artArea(page);
    if(dirty.top<area.top){
        int header=px(64);
        RECT bar=boxAt(0,area.top-header,rc.right,header);
        PaintLayer frame=beginLayer(dc,bar);
        OffsetViewportOrgEx(frame.dc,0,bar.top,NULL);
        paintPageHeading(frame.dc,rc);
        endLayer(frame);
    }
    if(dirty.top<area.bottom&&dirty.bottom>area.top){
        int saved=SaveDC(dc);
        OffsetViewportOrgEx(dc,0,area.top,NULL);
        RECT bounds=boxAt(0,0,area.right,area.bottom-area.top);
        paintArtFrame(dc,bounds,&artView);
        RestoreDC(dc,saved);
    }
    if(dirty.bottom>area.bottom){
        int rail=artRailTop(rc);
        if(rail>area.bottom){
            RECT band={0,area.bottom,rc.right,rail};
            PaintLayer layer=beginLayer(dc,band);
            paintArtInfo(layer.dc,band);
            endLayer(layer);
            fillColor(dc,boxAt(0,area.bottom,rc.right,1),C_LINE);
        }
        fillColor(dc,(RECT){0,rail,rc.right,rc.bottom},C_SURFACE);
        fillColor(dc,boxAt(0,rail,rc.right,1),C_LINE);
        if(artView.count==1){
            labelLine(dc,(RECT){px(12),rail,rc.right-px(12),rail+px(54)},smallFont,C_MUTED,
                      artView.scaleTrack.to>FIT_SCALE?L"拖动平移    ·    M 显示定位图    ·    0 恢复完整画幅    ·    Esc 返回":
                      L"单击放大    ·    滚轮缩放    ·    Esc 返回",DT_CENTER);
        }
    }
}

#include "shortcut_view.h"

static void paintUpdateNote(HDC dc,RECT note) {
    const UpdateDraft *d=&updateDraft;
    const wchar_t *title,*body;
    COLORREF tone=C_MUTED;
    wchar_t glyph=0xE946;
    if(!d->valid){
        title=L"请检查仓库地址";
        body=L"请填写仓库所有者和项目名，例如 owner/repository。当前设置未改变。";
        tone=palette->warning;glyph=0xE7BA;
    } else if(d->saveFailed){
        title=L"设置未保存";body=L"请检查用户目录是否可写，然后重试。";
        tone=palette->warning;glyph=0xE7BA;
    } else if(d->changed){
        title=L"更改尚未保存";
        body=updateThread?L"检查结束后即可保存。返回将放弃本次更改。":
            *d->name?L"保存后立即检查新版本，并在以后启动时自动检查。":
                     L"点击「暂停检查」后，启动时将不再连接 GitHub。";
        tone=focusInk();glyph=0xE70F;
    } else if(updateThread){
        title=L"正在检查新版本";body=L"可以先返回图鉴，检查结果会显示在这里。";
        glyph=0xE895;
    } else if(updateProblem){
        title=L"未能完成检查";body=updateStatus;
        tone=palette->warning;glyph=0xE7BA;
    } else if(!*repository){
        title=L"自动检查已暂停";body=L"填写仓库地址并保存，即可恢复启动时检查。";
        glyph=0xE769;
    } else {
        title=updateURL[0]?L"有新版本":L"自动检查已启用";
        body=updateStatus[0]?updateStatus:L"可随时点击「立即检查」查询最新正式版本。";
        tone=collectionInk();glyph=0xE73E;
    }
    COLORREF color=blendColor(C_SURFACE,tone,8);
    rounded(dc,note,color,color,15);
    int center=(note.bottom+note.top)/2;
    symbol(dc,boxAt(note.left+px(12),center-px(14),px(26),px(28)),glyph,tone);
    note.left+=px(49);note.right-=px(13);
    int saved=SaveDC(dc);
    SelectObject(dc,smallFont);SetBkMode(dc,TRANSPARENT);
    RECT measured=note;
    DrawTextW(dc,body,-1,&measured,DT_WORDBREAK|DT_CALCRECT|DT_NOPREFIX);
    int bodyHeight=measured.bottom-measured.top;
    int titleHeight=note.bottom-note.top>=px(55)?px(25):0;
    note.top+=max(0,(note.bottom-note.top-titleHeight-bodyHeight)/2);
    if(titleHeight){
        RECT line=note;line.bottom=line.top+titleHeight;
        labelLine(dc,line,boldFont,tone,title,DT_LEFT);
        note.top+=titleHeight;
    }
    SelectObject(dc,smallFont);SetTextColor(dc,C_TEXT);
    DrawTextW(dc,body,-1,&note,DT_WORDBREAK|DT_NOPREFIX|DT_END_ELLIPSIS);
    RestoreDC(dc,saved);
}

static void paintSettingsPage(HDC dc,RECT rc) {
    SettingsLayout p=settingsLayout(rc);
    rounded(dc,p.card,C_SURFACE,C_LINE,24);
#ifdef LOL_INSTALLED
    if(localFiles.visible){paintMaintenance(dc,&p);return;}
#endif
    labelLine(dc,p.title,sectionFont,C_TEXT,L"GitHub 版本检查",DT_LEFT);
    labelLine(dc,p.title,boldFont,focusInk(),L"当前版本   v" APP_VERSION_W,DT_RIGHT);
    labelLine(dc,p.summary,smallFont,C_MUTED,L"发现新版本时会在侧栏提示，由你决定是否下载。",DT_LEFT);
    labelLine(dc,p.caption,boldFont,C_TEXT,L"GitHub 仓库",DT_LEFT);
    BOOL focused=GetFocus()==GetDlgItem(hWorkspace,PAGE_REPO);
    COLORREF border=!updateDraft.valid?palette->warning:focused?focusInk():C_LINE;
    rounded(dc,p.field,C_PAGE,border,14);
    labelLine(dc,p.hint,smallFont,C_MUTED,
              L"支持 owner/repository 或完整的 GitHub 仓库链接。留空可暂停检查。",DT_LEFT);
    paintUpdateNote(dc,p.note);
}

static void paintWorkspace(HWND page,HDC output) {
    PAINTSTRUCT ps;
    HDC screen=startSurface(page,&ps,output);
    RECT rc; GetClientRect(page,&rc);
    /* Artwork has a dedicated surface already. Only double-buffer the pages
       with text; there is no need for a third large copy on each zoom tick. */
    if(workspaceKind==PAGE_ART) paintArtPage(page,screen,rc,ps.rcPaint);
    else {
        PaintLayer frame=beginLayer(screen,ps.rcPaint);
        fillColor(frame.dc,ps.rcPaint,C_PAGE);
        if(workspaceKind==PAGE_LINES){
            paintShelfHeading(frame.dc,rc);
            RECT r=shelf.viewport;
            if(haveShelfFrame()&&RectVisible(frame.dc,&r)) paintShelfSpread(frame.dc,r.left,r.top);
        }
        else {
            paintPageHeading(frame.dc,rc);
            if(workspaceKind==PAGE_SETTINGS) paintSettingsPage(frame.dc,rc);
            else paintShortcutPage(frame.dc,rc);
        }
        endLayer(frame);
    }
    stopSurface(page,&ps,output);
}

/* Finish at the requested state synchronously on a system animation change.
   Hints keep their dwell time. Do not discard the selected art or its pan. */
static void reduceWorkspaceMotion(void) {
    HWND page=hWorkspace;
    if(!page) return;
    if(workspaceKind==PAGE_HELP) tickShortcuts(page);
    if(workspaceKind==PAGE_LINES) stopShelfMotion(page);
    if(workspaceKind!=PAGE_ART) return;
    if(artView.previous){
        finishArtFade(page,&artView);
        RECT area=artArea(page);
        InvalidateRect(page,&area,FALSE);
    }
    tickArtScale(page,TRUE);
    if(artView.infoTrack.duration) tickArtInfo(page,TRUE);
    if(artView.toolsTrack.duration) tickArtTools(page,TRUE);
    if(artMap.fade.duration) tickArtMap(page,MAP_FADE_TIMER);
    if(stripHint.fade.duration) tickStripHint(page,STRIP_FADE_TIMER);
    if(artView.pureHint) tickPureHint(page);
}

#include "page_present.h"

static void closeWorkspace(void) {
    HWND page=hWorkspace;
    if(!page) return;
#ifdef LOL_INSTALLED
    if(workspaceKind==PAGE_SETTINGS&&localFiles.visible){
        setLocalPane(page,FALSE);return;
    }
#endif
    HWND owner=GetParent(page),origin=workspaceOrigin;
    BOOL fromRelated=workspaceKind==PAGE_ART&&artView.fromRelated;
    DestroyWindow(page);
    if(!IsWindow(origin)||!IsWindowVisible(origin)||!IsWindowEnabled(origin))
        origin=compactDetail()?hDetail:fromRelated&&IsWindowVisible(resultControl())?resultControl():
               IsWindowVisible(hQuery)?hQuery:hArchive;
    if(IsWindowVisible(origin)) SetFocus(origin);
    if(hTooltip) SendMessageW(hTooltip,TTM_ACTIVATE,TRUE,0);
    if(!pageChanges){
        presentPage(owner);
        RedrawWindow(owner,NULL,NULL,RDW_INVALIDATE|RDW_ALLCHILDREN);
    }
}

static BOOL pageKey(HWND page,WPARAM key) {
    if(workspaceKind==PAGE_LINES){
        if(shelf.composing) return FALSE;
        if(key!=VK_ESCAPE) return shelfKey(page,key);
    }
    if(key==VK_ESCAPE||(key==VK_F1&&workspaceKind==PAGE_HELP)){
        closeWorkspace();return TRUE;
    }
    if(workspaceKind==PAGE_ART){
        if(key=='I'&&!(GetKeyState(VK_CONTROL)&0x8000)){
            toggleArtInfo(page);return TRUE;
        }
        if(key=='F'&&!(GetKeyState(VK_CONTROL)&0x8000)){
            setPureArt(page,artView.toolsTrack.to==0);return TRUE;
        }
        if(key==VK_TAB&&artView.toolsTrack.to){
            setPureArt(page,FALSE);return TRUE;
        }
        if(key!=VK_SHIFT&&key!=VK_CONTROL) dismissArtHint(page);
        if((GetKeyState(VK_SHIFT)&0x8000)&&key>=VK_LEFT&&key<=VK_DOWN){
            RECT area=artArea(page);
            int sx=max(px(48),(area.right-area.left)/8);
            int sy=max(px(48),(area.bottom-area.top)/8);
            panArtBy(page,key==VK_LEFT?sx:key==VK_RIGHT?-sx:0,key==VK_UP?sy:key==VK_DOWN?-sy:0);
            return TRUE;
        }
        switch(key){
        case VK_LEFT:case VK_RIGHT:case VK_PRIOR:case VK_NEXT:
            changePreview(page,&artView,key==VK_LEFT||key==VK_PRIOR?-1:1);return TRUE;
        case 'M':showArtMap(page);return TRUE;
        case VK_HOME:case VK_END:{
            int target=key==VK_HOME?0:artView.count-1;
            if(target!=artView.index) changePreview(page,&artView,target-artView.index);
            return TRUE;
        }
        case VK_OEM_PLUS:case VK_ADD:stepArtZoom(page,1,NULL);return TRUE;
        case VK_OEM_MINUS:case VK_SUBTRACT:stepArtZoom(page,-1,NULL);return TRUE;
        case '0':case VK_NUMPAD0:zoomArt(page,FIT_SCALE,NULL);return TRUE;
        case VK_RETURN:if(GetKeyState(VK_CONTROL)&0x8000){closeWorkspace();return TRUE;}break;
        }
    }
    if(workspaceKind==PAGE_SETTINGS&&GetFocus()==GetDlgItem(page,PAGE_REPO)){
        if(key=='A'&&(GetKeyState(VK_CONTROL)&0x8000)){
            SendMessageW(GetFocus(),EM_SETSEL,0,-1);return TRUE;
        }
        if(key==VK_RETURN){
            SendMessageW(page,WM_COMMAND,PAGE_SAVE,0);return TRUE;
        }
    }
    if(key==VK_RETURN&&GetFocus()&&IsChild(page,GetFocus())){
        SendMessageW(GetFocus(),BM_CLICK,0,0);return TRUE;
    }
    return FALSE;
}

static LRESULT CALLBACK workspaceProcedure(HWND page,UINT msg,WPARAM wp,LPARAM lp) {
    switch(msg){
    case WM_CREATE:{
        hWorkspace=page;
        pageButtonCount=0;
        memset(pageButtons,0,sizeof(pageButtons));
        enableRapidClicks(pageButton(page,PAGE_BACK,L"返回"));
        if(workspaceKind==PAGE_ART){
            if(artView.count>1) pageButton(page,ART_PREV,L"上一张");
            pageButton(page,ART_INFO,L"展开皮肤资料（I）");
            pageButton(page,ART_PURE,L"纯图模式（F）");
            pageButton(page,ART_MINUS,L"缩小");
            pageButton(page,ART_FIT,L"100%");
            pageButton(page,ART_PLUS,L"放大");
            if(artView.count>1){
                pageButton(page,ART_NEXT,L"下一张");
                for(int i=0;i<min(artView.count,STRIP_COUNT);i++){
                    HWND thumb=pageButton(page,ART_THUMB+i,L"");
                    SetWindowSubclass(thumb,stripSubclass,2,0);
                    SetWindowLongPtrW(thumb,GWL_STYLE,GetWindowLongPtrW(thumb,GWL_STYLE)&~WS_TABSTOP);
                }
            }
            changeArtTitle(page);
            resetArtViewport(page,&artView);
        } else if(workspaceKind==PAGE_LINES){
            createShelf(page);
        } else if(workspaceKind==PAGE_SETTINGS){
            updateDraft=(UpdateDraft){0};
            HWND edit=control(page,L"EDIT",repository,WS_TABSTOP|ES_AUTOHSCROLL,PAGE_REPO,0);
            SetWindowTheme(edit,darkMode?L"DarkMode_Explorer":L"Explorer",NULL);
            SendMessageW(edit,EM_SETLIMITTEXT,254,0);
            pageButton(page,PAGE_DEFAULT,L"恢复默认");
            pageButton(page,PAGE_RELEASE,L"前往发布页");
            pageButton(page,PAGE_SAVE,L"保存并检查");
#ifdef LOL_INSTALLED
            createMaintenance(page);
#endif
            refreshSettingsPage();
        }
        return 0;
    }
    case WM_SIZE:layoutWorkspace(page);return 0;
    case WM_PRINT:
        if(workspaceKind==PAGE_LINES&&(lp&PRF_CLIENT)&&(lp&PRF_CHILDREN)&&wp&&haveShelfFrame()){
            drawPageTree(page,(HDC)wp);
            return 0;
        }
        break;
    case WM_ERASEBKGND:return 1;
    case WM_PRINTCLIENT:case WM_PAINT:paintWorkspace(page,msg==WM_PRINTCLIENT?(HDC)wp:NULL);return 0;
    case WM_CTLCOLOREDIT:
        SetTextColor((HDC)wp,C_TEXT);SetBkColor((HDC)wp,C_PAGE);
        return (LRESULT)pageBrush;
    case WM_DRAWITEM:
        if(workspaceKind==PAGE_LINES&&shelf.staging&&wp>=SHELF_FIRST) return TRUE;
        presentButton((const DRAWITEMSTRUCT*)lp,paintPageButton);return TRUE;
    case SHELF_PREPARE:
        if(workspaceKind==PAGE_LINES){
            shelf.preparing=FALSE;
            prepareShelf(page);
        }
        return 0;
    case WM_KEYDOWN:if(pageKey(page,wp)) return 0;break;
    case WM_COMMAND:
        if(workspaceKind==PAGE_LINES&&LOWORD(wp)>=SHELF_QUERY){
            shelfCommand(page,LOWORD(wp),HIWORD(wp));return 0;
        }
        switch(LOWORD(wp)){
        case PAGE_BACK:case IDCANCEL:case IDOK:closeWorkspace();return 0;
#ifdef LOL_INSTALLED
        case SET_LOCAL:case SET_UPDATES:
            if(workspaceKind==PAGE_SETTINGS) setLocalPane(page,LOWORD(wp)==SET_LOCAL);
            return 0;
        case SET_APP_DIR:case SET_USER_DIR:case SET_GUIDE:
            if(workspaceKind==PAGE_SETTINGS&&localFiles.visible) openLocalItem(page,LOWORD(wp));
            return 0;
        case SET_VERIFY:
            if(workspaceKind==PAGE_SETTINGS&&localFiles.visible) beginAssetCheck(page);
            return 0;
#endif
        case PAGE_REPO:
            if(HIWORD(wp)==EN_CHANGE){
                updateDraft.saveFailed=FALSE;
                refreshSettingsPage();
            } else if(HIWORD(wp)==EN_SETFOCUS||HIWORD(wp)==EN_KILLFOCUS)
                InvalidateRect(page,NULL,FALSE);
            return 0;
        case PAGE_DEFAULT:
            SetDlgItemTextW(page,PAGE_REPO,DEFAULT_GITHUB_REPOSITORY);
            SetFocus(GetDlgItem(page,PAGE_REPO));
            return 0;
        case PAGE_SAVE:commitUpdateDraft(page);return 0;
        case PAGE_RELEASE:
            if(!updateDraft.changed&&updateURL[0]&&(INT_PTR)ShellExecuteW(page,L"open",updateURL,NULL,NULL,SW_SHOWNORMAL)<=32)
                updateMessage(L"无法打开发布页，请检查系统的默认浏览器。",TRUE);
            return 0;
        }
        if(workspaceKind!=PAGE_ART) return 0;
        if(LOWORD(wp)>=ART_THUMB&&LOWORD(wp)<ART_THUMB+stripLength){
            int jump=stripStart+LOWORD(wp)-ART_THUMB-artView.index;
            if(jump) changePreview(page,&artView,jump);
            return 0;
        }
        switch(LOWORD(wp)){
        case ART_NEXT:case ART_PREV:changePreview(page,&artView,LOWORD(wp)==ART_NEXT?1:-1);break;
        case ART_MINUS:case ART_PLUS:stepArtZoom(page,LOWORD(wp)==ART_PLUS?1:-1,NULL);break;
        case ART_FIT:zoomArt(page,FIT_SCALE,NULL);break;
        case ART_INFO:toggleArtInfo(page);break;
        case ART_PURE:setPureArt(page,artView.toolsTrack.to==0);break;
        }
        return 0;
    case WM_TIMER:
#ifdef LOL_INSTALLED
        if(workspaceKind==PAGE_SETTINGS&&wp==VERIFY_TIMER){pollAssetCheck(page);return 0;}
#endif
        if(workspaceKind==PAGE_LINES&&wp==SHELF_WARM){warmShelfPresenter(page);return 0;}
        if(workspaceKind==PAGE_LINES&&wp==SHELF_TIMER){tickShelf(page);return 0;}
        if(workspaceKind==PAGE_HELP&&wp==SHORTCUT_TIMER){tickShortcuts(page);return 0;}
        if(workspaceKind!=PAGE_ART) break;
        if(wp==ART_TIMER&&artView.previous){
            if(!animateControls||motionNow()-artView.started>=ART_MS) finishArtFade(page,&artView);
            RECT area=artArea(page);InvalidateRect(page,&area,FALSE);
        }
        if(wp==ART_SCALE_TIMER) tickArtScale(page,FALSE);
        if(wp==MAP_TIMER||wp==MAP_FADE_TIMER) tickArtMap(page,wp);
        if(wp==ART_TOOLS_TIMER&&artView.toolsTrack.duration) tickArtTools(page,FALSE);
        if(wp==ART_INFO_TIMER&&artView.infoTrack.duration) tickArtInfo(page,FALSE);
        if(wp==ART_HINT_TIMER) tickPureHint(page);
        if(wp==STRIP_WAIT_TIMER||wp==STRIP_FADE_TIMER) tickStripHint(page,wp);
        return 0;
    case WM_MOUSEWHEEL:{
        if(workspaceKind==PAGE_LINES){wheelShelf(page,GET_WHEEL_DELTA_WPARAM(wp));return 0;}
        if(workspaceKind!=PAGE_ART) return 0;
        POINT pt={GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
        ScreenToClient(page,&pt);
        RECT area=artArea(page);
        dismissArtHint(page);
        int target=artZoomForWheel(artView.wheel+GET_WHEEL_DELTA_WPARAM(wp));
        zoomArt(page,target,PtInRect(&area,pt)?&pt:NULL);
        return 0;
    }
    case WM_SETCURSOR:
        if(workspaceKind==PAGE_LINES&&LOWORD(lp)==HTCLIENT&&(HWND)wp==page){
            POINT pt;GetCursorPos(&pt);ScreenToClient(page,&pt);
            if(shelfTargetPage(&shelf.grid,pt)){
                SetCursor(LoadCursorW(NULL,IDC_HAND));return TRUE;
            }
        }
        if(workspaceKind==PAGE_ART&&LOWORD(lp)==HTCLIENT&&(HWND)wp==page){
            POINT pt;GetCursorPos(&pt);ScreenToClient(page,&pt);
            RECT area=artArea(page);
            if(PtInRect(&area,pt)){
                SetCursor(LoadCursorW(NULL,artView.zoom>FIT_SCALE&&!pointInMap(page,pt)?IDC_SIZEALL:IDC_HAND));
                return TRUE;
            }
        }
        break;
    case WM_LBUTTONDOWN:{
        POINT pt={GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
        if(workspaceKind==PAGE_LINES){
            int target=shelfTargetPage(&shelf.grid,pt);
            if(target) changeShelfPage(page,target-1-shelf.grid.first/shelf.grid.capacity);
            return 0;
        }
        RECT area=artArea(page);
        if(workspaceKind==PAGE_ART&&PtInRect(&area,pt)){
            dismissArtHint(page);
            BOOL onMap=pointInMap(page,pt);
            tickArtScale(page,TRUE);
            if(onMap){
                if(pointInMap(page,pt)) grabArtMap(page,pt);
                return 0;
            }
            SetCapture(page);
            if(GetCapture()!=page) return 0;
            artView.dragOrigin=pt;
            artView.panOrigin=(POINT){artView.panX,artView.panY};
            artView.dragMoved=FALSE;
            artView.dragging=TRUE;
        }
        return 0;
    }
    case WM_MOUSEMOVE:
        if(workspaceKind==PAGE_LINES){
            POINT pt={GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
            hoverShelfTrack(page,shelfTargetPage(&shelf.grid,pt));
        } else if(workspaceKind==PAGE_ART){
            POINT pt={GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
            if(artMap.dragging){moveArtMap(page,pt);return 0;}
            hoverArtMap(page,!artView.dragging&&pointInMap(page,pt));
            RECT corner=backButtonBox();
            corner.left=corner.top=0;
            if(artView.hidden==MOTION_FULL&&!artView.dragging&&
               (PtInRect(&corner,pt)||(pt.y>=0&&pt.y<px(6)))) setPureArt(page,FALSE);
            else moveArt(page,pt);
        }
        return 0;
    case WM_MOUSELEAVE:
        if(workspaceKind==PAGE_LINES) hoverShelfTrack(page,0);
        if(workspaceKind==PAGE_ART) hoverArtMap(page,FALSE);
        return 0;
    case WM_RBUTTONUP:
        if(workspaceKind==PAGE_ART&&artView.toolsTrack.to) setPureArt(page,FALSE);
        return 0;
    case WM_LBUTTONUP:
        if(workspaceKind==PAGE_LINES&&shelf.mouseEntry){
            releaseMovingShelf(page,(POINT){GET_X_LPARAM(lp),GET_Y_LPARAM(lp)});
            return 0;
        }
        if(workspaceKind==PAGE_ART&&artMap.dragging){
            moveArtMap(page,(POINT){GET_X_LPARAM(lp),GET_Y_LPARAM(lp)});
            releaseArtMap(page);
            return 0;
        }
        if(workspaceKind==PAGE_ART&&artView.dragging){
            POINT pt={GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
            moveArt(page,pt);
            artView.dragging=FALSE;
            ReleaseCapture();
            if(!artView.dragMoved) zoomArt(page,artView.zoom==FIT_SCALE?2000:FIT_SCALE,&pt);
        }
        return 0;
    case WM_CAPTURECHANGED:case WM_CANCELMODE:
        if(workspaceKind==PAGE_LINES) shelf.mouseEntry=0;
        if(workspaceKind==PAGE_ART) releaseArtMap(page);
        artView.dragging=FALSE;
        if(msg==WM_CANCELMODE&&GetCapture()==page) ReleaseCapture();
        return 0;
    case WM_CLOSE:closeWorkspace();return 0;
    case WM_DESTROY:
#ifdef LOL_INSTALLED
        if(workspaceKind==PAGE_SETTINGS) endAssetCheck(page);
#endif
        if(workspaceKind==PAGE_LINES) destroyShelf(page);
        if(workspaceKind==PAGE_HELP){KillTimer(page,SHORTCUT_TIMER);shortcutStart=0;}
        if(workspaceKind==PAGE_ART){
            clearStripHint(page);
            stripStart=stripLength=0;
            clearArtMap(page);
            cancelQueuedThumbnails();
            freeArtPreview(page);
        }
        workspaceKind=0;
        hWorkspace=workspaceOrigin=NULL;
        return 0;
    }
    return DefWindowProcW(page,msg,wp,lp);
}

static BOOL openWorkspace(HWND owner,int kind) {
    if(hWorkspace||!owner) return FALSE;
    RECT client;GetClientRect(owner,&client);
    workspaceOrigin=GetFocus();
    workspaceKind=kind;
    HWND page=CreateWindowExW(WS_EX_CONTROLPARENT,L"LoLSkinWorkspace",
            kind==PAGE_ART?L"原画预览":kind==PAGE_HELP?L"键盘快捷键":kind==PAGE_LINES?L"系列图鉴":L"更新设置",
            WS_CHILD|WS_CLIPCHILDREN|WS_CLIPSIBLINGS,0,0,client.right,client.bottom,
            owner,(HMENU)(INT_PTR)300,instance,NULL);
    if(!page){workspaceKind=0;workspaceOrigin=NULL;return FALSE;}
    if(hTooltip) SendMessageW(hTooltip,TTM_ACTIVATE,FALSE,0);
    if(kind==PAGE_HELP&&animateControls&&SetTimer(page,SHORTCUT_TIMER,MOTION_FRAME,NULL))
        shortcutStart=motionNow();
    SetWindowPos(page,HWND_TOP,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_SHOWWINDOW|SWP_NOACTIVATE);
    if(kind==PAGE_LINES){
        int slot=shelf.anchor-shelf.grid.first;
        if(resumeShelf>=0&&slot>=0&&slot<shelf.grid.shown) SetFocus(shelf.tiles[slot]);
        else {
            SetFocus(shelf.edit);
            SendMessageW(shelf.edit,EM_SETSEL,0,-1);
        }
    } else SetFocus(GetDlgItem(page,kind==PAGE_SETTINGS?PAGE_REPO:PAGE_BACK));
    if(!pageChanges) presentPage(owner);
    return TRUE;
}

static void showShortcuts(HWND owner) { openWorkspace(owner,PAGE_HELP); }
static void showUpdateSettings(HWND owner) { openWorkspace(owner,PAGE_SETTINGS); }

static void showArtPreview(HWND owner) {
    if(hWorkspace||selected<0||!currentSplash) return;
    if(!preparePreview()){
        SetWindowTextW(hSplash,L"加载失败");
        SetTimer(owner,ART_ERROR_TIMER,1600,NULL);
        return;
    }
    if(!openWorkspace(owner,PAGE_ART)) freeArtPreview(owner);
}

static BOOL processWorkspaceMessage(MSG *msg) {
    if(!hWorkspace) return FALSE;
    if(workspaceKind==PAGE_ART&&msg->message==WM_KEYDOWN&&(msg->wParam=='F'||msg->wParam=='I')&&
       (msg->lParam&(1L<<30))) return TRUE;
    if(msg->message==WM_KEYDOWN&&pageKey(hWorkspace,msg->wParam)) return TRUE;
    if(workspaceKind==PAGE_LINES&&(msg->message==WM_LBUTTONDOWN||msg->message==WM_LBUTTONDBLCLK)&&
       (msg->hwnd==hWorkspace||IsChild(hWorkspace,msg->hwnd))&&
       pressMovingShelf(hWorkspace,msg->hwnd,(POINT){GET_X_LPARAM(msg->lParam),GET_Y_LPARAM(msg->lParam)}))
        return TRUE;
    if(msg->message==WM_MOUSEWHEEL){
        SendMessageW(hWorkspace,WM_MOUSEWHEEL,msg->wParam,msg->lParam);return TRUE;
    }
    if(!IsDialogMessageW(hWorkspace,msg)){
        TranslateMessage(msg);DispatchMessageW(msg);
    }
    return TRUE;
}
#endif
