#ifndef LOL_SHORTCUT_VIEW_H
#define LOL_SHORTCUT_VIEW_H

typedef struct { const wchar_t *name,*keys; } Shortcut;
typedef struct {
    const wchar_t *title;
    wchar_t glyph;
    int rows;
    Shortcut items[8];
} ShortcutGroup;

static const ShortcutGroup shortcutGroups[]={
    {L"搜索与浏览",0xE721,8,{
        {L"定位搜索框",L"Ctrl + F"},{L"进入搜索结果",L"Enter / ↓"},
        {L"展开或收起英雄",L"→ / ←"},{L"切换列表和画廊",L"Ctrl + G"},
        {L"选择卡片",L"方向键"},{L"调整画廊卡片大小",L"Ctrl + 滚轮"},
        {L"恢复画廊标准大小",L"Ctrl + 0"},{L"概览卡片翻页",L"PgUp / PgDn"}}},
    {L"原画预览",0xEB9F,8,{
        {L"打开或关闭原画",L"Ctrl + Enter"},{L"上一张或下一张",L"← / →"},
        {L"第一张或最后一张",L"Home / End"},{L"缩放或复位原画",L"+ / − / 0"},
        {L"放大后平移",L"Shift + 方向键"},{L"放大后显示定位图",L"M"},
        {L"展开或收起资料",L"I"},{L"收起或显示工具栏",L"F"}}},
    {L"详情与操作",0xE8C8,7,{
        {L"在详情中切换皮肤",L"← / →"},{L"首张或末张卡片",L"Home / End"},
        {L"复制皮肤表格",L"Ctrl + Shift + C"},{L"执行选中按钮",L"Enter / 空格"},
        {L"系列图鉴翻页",L"PgUp / PgDn"},
        {L"返回上一页",L"Alt + ←"},{L"清空搜索或返回",L"Esc"}}},
    {L"窗口与分栏",0xE765,7,{
        {L"图鉴 / 我的皮肤",L"Ctrl + 1 / 2"},{L"系列图鉴",L"Ctrl + 3"},
        {L"展开或折叠侧栏",L"Ctrl + B"},
        {L"调整分栏宽度",L"← / →"},{L"恢复默认分栏",L"Home"},
        {L"外观菜单",L"Alt + ↓"},{L"快捷键帮助",L"F1"}}}
};

typedef struct {
    RECT group[4],footer;
    int row,inset,header;
} ShortcutLayout;

static ShortcutLayout shortcutLayout(RECT rc) {
    ShortcutLayout p={0};
    int available=rc.bottom-px(64);
    BOOL compact=available<px(523);
    int gap=px(compact?10:15);
    int w=min(px(472),(rc.right-3*gap)/2);
    int left=(rc.right-2*w-gap)/2;
    int topPad=gap,bottom=px(compact?31:44);
    int foot=px(compact?7:12);
    p.inset=px(w<px(252)?9:w<px(325)?13:20);
    p.header=px(compact?37:51);
    int lines=shortcutGroups[0].rows+shortcutGroups[2].rows;
    int body=available-topPad-gap-bottom-2*(p.header+foot);
    if(body<lines*px(20)){
        p.header=px(28);topPad=gap=px(5);foot=px(3);bottom=px(24);
        body=available-topPad-gap-bottom-2*(p.header+foot);
    }
    p.row=clamp(body/lines,px(17),px(43));
    int top=px(64)+topPad+max(0,body-lines*p.row)/3;
    for(unsigned i=0;i<ARRAYSIZE(p.group);i++){
        int h=p.header+p.row*shortcutGroups[i].rows+foot;
        p.group[i]=boxAt(left+(i%2)*(w+gap),top,w,h);
        if(i%2) top+=h+gap;
    }
    p.footer=(RECT){left,p.group[3].bottom,rc.right-left,min(rc.bottom,p.group[3].bottom+bottom)};
    return p;
}

typedef struct { RECT action,cap; HFONT face,keyFace; const wchar_t *keys; } ShortcutLine;

static ShortcutLine shortcutLine(HDC dc,ShortcutLayout p,int group,int row) {
    ShortcutLine line={0};
    RECT box=p.group[group];
    int w=box.right-box.left,x=box.left+p.inset,end=box.right-p.inset;
    int y=box.top+p.header+p.row*row;
    const Shortcut *entry=&shortcutGroups[group].items[row];
    line.keys=entry->keys;
    if(group==1&&row==1&&w>=px(384)) line.keys=L"← / →    或    PgUp / PgDn";
    if(group==2&&row==5&&w>=px(330)) line.keys=w>=px(414)?
        L"Alt + ←  /  退格键  /  鼠标后退键":L"Alt + ←  /  鼠标后退键";
    line.keyFace=w<px(261)||p.row<px(23)?miniFont:smallFont;
    line.face=w<px(261)||p.row<px(21)?miniFont:w<px(335)||p.row<px(27)?smallFont:font;
    int pad=px(w<px(261)?10:17);
    int keyWidth=max(px(39),labelWidth(dc,line.keyFace,line.keys)+pad);
    int capHeight=min(px(24),max(p.row-px(3),cardLineHeight(dc,line.keyFace)));
    line.cap=boxAt(end-keyWidth,y+(p.row-capHeight)/2,keyWidth,capHeight);
    line.action=(RECT){x,y,line.cap.left-px(6),y+p.row};
    if(labelWidth(dc,line.face,entry->name)>line.action.right-x) line.face=miniFont;
    return line;
}

enum { SHORTCUT_TIMER=31,SHORTCUT_MS=205 };
static uint64_t shortcutStart;

static void tickShortcuts(HWND page) {
    if(!shortcutStart) return;
    if(!animateControls||motionNow()-shortcutStart>=SHORTCUT_MS||!IsWindowVisible(page)){
        shortcutStart=0;
        KillTimer(page,SHORTCUT_TIMER);
    }
    RECT rc;GetClientRect(page,&rc);
    rc.top=px(64);
    InvalidateRect(page,&rc,FALSE);
}

static void paintShortcutPage(HDC dc,RECT rc) {
    ShortcutLayout p=shortcutLayout(rc);
    COLORREF accents[]={focusInk(),collectionInk(),collectionInk(),focusInk()};
    unsigned phase=shortcutStart&&animateControls?motionPhase(motionNow()-shortcutStart,SHORTCUT_MS):MOTION_FULL;
    for(unsigned i=0;i<ARRAYSIZE(shortcutGroups);i++){
        const ShortcutGroup *group=&shortcutGroups[i];
        unsigned eased=easeOut(staggeredPhase(phase,i*62));
        int rise=mixPosition(px(7),0,eased);
        RECT box=p.group[i];
        OffsetRect(&box,0,rise);
        COLORREF accent=accents[i];
        int x=box.left+p.inset;
        rounded(dc,box,C_SURFACE,C_LINE,19);
        symbol(dc,boxAt(x,box.top,px(20),p.header),group->glyph,accent);
        RECT title={x+px(29),box.top,box.right-p.inset,box.top+p.header};
        labelLine(dc,title,p.header<px(42)?heroFont:sectionFont,C_TEXT,group->title,DT_LEFT);
        fillColor(dc,boxAt(x,title.bottom-1,title.right-x,1),C_LINE);
        COLORREF paper=blendColor(palette->header,accent,3);
        for(int j=0;j<group->rows;j++){
            ShortcutLine row=shortcutLine(dc,p,(int)i,j);
            OffsetRect(&row.cap,0,rise);OffsetRect(&row.action,0,rise);
            rounded(dc,row.cap,paper,C_LINE,9);
            labelLine(dc,row.cap,row.keyFace,accent,row.keys,DT_CENTER);
            labelLine(dc,row.action,row.face,C_TEXT,group->items[j].name,DT_LEFT);
        }
    }
    OffsetRect(&p.footer,0,mixPosition(px(7),0,easeOut(staggeredPhase(phase,186))));
    labelLine(dc,p.footer,smallFont,C_MUTED,
              L"玩家独立制作  ·  英雄头像及皮肤原画版权归 Riot Games 所有",DT_CENTER);
}
#endif
