#ifndef LOL_REVIEW_VIEW_H
#define LOL_REVIEW_VIEW_H

/* All review information comes from the selected catalog row. The source
   snapshot is embedded. Opening or changing a record never contacts a shop. */
enum { REVIEW_FIRST=250, REVIEW_MORE=252, REVIEW_ACTIONS=3, REVIEW_ROWS=6 };
typedef struct {
    RECT name,value;
    const wchar_t *label,*text;
    BOOL warning;
} EvidenceRow;

typedef struct {
    RECT action[REVIEW_ACTIONS];
    EvidenceRow row[REVIEW_ROWS];
    int count,split,pending;
    wchar_t shop[96],button[48];
} ReviewLayout;
static ReviewLayout reviewLayout;
static HWND hReview[REVIEW_ACTIONS];
static BOOL reviewOpen;

static BOOL reviewAction(UINT id) {
    return id>=REVIEW_FIRST&&id<=REVIEW_MORE;
}

/* A label such as “精粹折算” already explains the number above the
   fold. Preserve the full string in the original row and TSV export. */
static wchar_t detailAmount[96];

static void formatDetailAmount(const Skin *skin) {
    const wchar_t *input=skin->price;
    const wchar_t *note=wcschr(input,L'（');
    int n=(int)wcsspn(input,L"0123456789");
    if(!n||n>8||wcslen(input)+5>=ARRAYSIZE(detailAmount)||wcschr(input,L'＋')){
        lstrcpynW(detailAmount,input,ARRAYSIZE(detailAmount));
        return;
    }
    const wchar_t *end=note?note:input+wcslen(input);
    int len=0;
    for(int i=0;i<n;i++){
        if(i&&(n-i)%3==0) detailAmount[len++]=L',';
        detailAmount[len++]=input[i];
    }
    if(input+n<end) detailAmount[len++]=L' ';
    while(input+n<end) detailAmount[len++]=input[n++];
    detailAmount[len]=0;
}

static const wchar_t *detailFieldName(const Skin *skin,int field) {
    if(field==FIELD_PRICE){
        if(wcsstr(skin->price,L"（2012标价）")) return L"2012 年标价";
        if(wcsstr(skin->price,L"（26.24 兑换价）")) return L"26.24 兑换价";
        if(!wcscmp(skin->review.priceBasis,L"通行证")) return L"通行证费用";
        return skin->review.priceBasis;
    }
    if(field==FIELD_DATE) return skin->review.dateBasis;
    if(field==FIELD_TIER) return L"参考品质";
    if(field==FIELD_RARITY) return L"官方稀有度";
    if(field==FIELD_NOTE) return L"档案说明";
    return detailLabels[field];
}

static COLORREF lineInk(void) {
    return darkMode?RGB(151,208,247):RGB(36,92,139);
}

static COLORREF reviewPaper(void) {
    return blendColor(C_SURFACE,lineInk(),darkMode?6:5);
}

static void createReviewActions(void) {
    for(unsigned i=0;i<ARRAYSIZE(hReview);i++){
        hReview[i]=control(hDetail,L"BUTTON",L"",WS_TABSTOP|BS_NOTIFY,REVIEW_FIRST+(int)i,0);
        showControl(hReview[i],FALSE);
    }
}

/* Use the free half of the limited-status row if possible. Long and dual
   memberships flow to the next line without reducing the main value area. */
static int layoutLineActions(HDC dc,int left,int right,int y) {
    const Skin *skin=skins+selected;
    const SkinReview *record=&skin->review;
    ReviewLayout *p=&reviewLayout;
    *p=(ReviewLayout){0};
    if(!record->lines[0]) return y;
    RECT *value=&detailFields[FIELD_LIMITED].value;
    int used=labelWidth(dc,font,skin->limited);
    int gap=px(6),width[2]={0},need=0,count=record->lines[1]?2:1;
    for(int i=0;i<count;i++){
        width[i]=min(right-left,labelWidth(dc,smallFont,record->lines[i]->name)+px(56));
        need+=width[i]+(i?gap:0);
    }
    int top=(value->top+value->bottom-px(28))/2;
    int x=right-need;
    if(x>=value->left+used+px(21)){
        value->right=x-px(8);
    } else {
        x=left;top=y+px(2);
        y=top+px(32);
    }
    for(int i=0;i<count;i++){
        if(i&&x+width[i]>right){
            top+=px(33);x=left;y=top+px(32);
        }
        p->action[i]=boxAt(x,top,width[i],px(28));
        x+=width[i]+gap;
    }
    return y;
}

static int addEvidence(HDC dc,ReviewLayout *p,int left,int right,int y,
                       const wchar_t *label,const wchar_t *text,BOOL warning) {
    if(!text||!*text||p->count>=REVIEW_ROWS) return y;
    EvidenceRow *row=p->row+p->count++;
    *row=(EvidenceRow){.label=label,.text=text,.warning=warning};
    int split=left+px(74);
    SelectObject(dc,smallFont);
    row->name=(RECT){left,y,split-px(5),0};
    row->name.bottom=y+wrapped(dc,label,row->name,FALSE);
    row->value=(RECT){split,y,right,0};
    row->value.bottom=y+wrapped(dc,text,row->value,FALSE);
    return max(row->name.bottom,row->value.bottom)+px(8);
}

static int layoutReviewNote(HDC dc,int left,int right,int top,int end) {
    const SkinReview *record=&skins[selected].review;
    ReviewLayout *p=&reviewLayout;
    for(const wchar_t *ch=record->pending;*ch;ch++)
        if(ch==record->pending||*ch==L'、') p->pending++;
    if(reviewOpen) wcscpy(p->button,L"收起依据");
    else if(p->pending) swprintf(p->button,ARRAYSIZE(p->button),L"%d 项待核",p->pending);
    else wcscpy(p->button,L"资料依据");
    FieldLayout *note=&detailFields[FIELD_NOTE];
    int name=labelWidth(dc,smallFont,detailFieldName(skins+selected,FIELD_NOTE));
    int button=labelWidth(dc,smallFont,p->button)+px(57);
    int x=right-px(8)-button;
    int y=top+px(7);
    note->label.right=note->label.left+name+px(2);
    if(x<note->label.right+px(3)){
        button-=px(20);x=right-px(8)-button;
    }
    p->action[2]=boxAt(x,y,button,px(28));
    int dy=(2*y+px(28)-note->label.top-note->label.bottom)/2;
    OffsetRect(&note->label,0,dy);
    dy=max(0,y+px(31)-note->value.top);
    OffsetRect(&note->value,0,dy);
    end+=dy;
    if(!reviewOpen) return end;
    p->split=end-px(1);
    y=end+px(11);left+=px(14);right-=px(14);
    if(!record->lines[0]) y=addEvidence(dc,p,left,right,y,L"皮肤系列",L"未收录系列资料",FALSE);
    y=addEvidence(dc,p,left,right,y,L"价格资料",record->priceSource,FALSE);
    if(!wcscmp(record->dateBasis,L"海外参考"))
        y=addEvidence(dc,p,left,right,y,L"日期说明",L"海外发行日，国服上线时间可能不同",FALSE);
    else if(*record->overseas)
        y=addEvidence(dc,p,left,right,y,L"海外参考",record->overseas,FALSE);
    else if(!wcscmp(record->dateBasis,L"发放待核"))
        y=addEvidence(dc,p,left,right,y,L"日期说明",L"版本号仅表示收录版本",FALSE);
    swprintf(p->shop,ARRAYSIZE(p->shop),L"%ls  %ls",STORE_SNAPSHOT_DAY,
             *record->shopDate?L"已匹配商品":L"未匹配商品，客户端状态未知");
    y=addEvidence(dc,p,left,right,y,L"道聚城",p->shop,FALSE);
    if(*record->until) y=addEvidence(dc,p,left,right,y,L"展示至",record->until,FALSE);
    if(p->pending) y=addEvidence(dc,p,left,right,y,L"待核实",record->pending,TRUE);
    y=addEvidence(dc,p,left,right,y,L"品质说明",
                  !wcscmp(skins[selected].cells[FIELD_RARITY],L"未收录稀有度")
                  ?L"T 级为图鉴参考分级，暂无客户端稀有度记录"
                  :L"T 级为图鉴参考分级，稀有度取自客户端资料",FALSE);
    return y+px(5);
}

static void offsetReviewLayout(int dy) {
    ReviewLayout *p=&reviewLayout;
    for(int i=0;i<REVIEW_ACTIONS;i++)
        if(!IsRectEmpty(&p->action[i])) OffsetRect(&p->action[i],0,dy);
    for(int i=0;i<p->count;i++){
        OffsetRect(&p->row[i].name,0,dy);
        OffsetRect(&p->row[i].value,0,dy);
    }
    p->split+=dy;
}

static void paintEvidence(HDC dc,RECT note) {
    ReviewLayout *p=&reviewLayout;
    COLORREF bg=reviewPaper();
    rounded(dc,note,bg,blendColor(bg,lineInk(),darkMode?15:23),16);
    if(!p->count) return;
    fillColor(dc,boxAt(note.left+px(14),p->split,note.right-note.left-px(28),1),blendColor(C_LINE,lineInk(),12));
    HGDIOBJ saved=SelectObject(dc,smallFont);
    for(int i=0;i<p->count;i++){
        EvidenceRow *row=p->row+i;
        SetTextColor(dc,row->warning?palette->warning:C_MUTED);
        wrapped(dc,row->label,row->name,TRUE);
        SetTextColor(dc,row->warning?palette->warning:C_TEXT);
        wrapped(dc,row->text,row->value,TRUE);
    }
    SelectObject(dc,saved);
}

/* Keep buttons reachable with Tab even while they are offscreen. Clip
   their visible region at the fixed artwork heading while scrolling. */
static BOOL placeReviewActions(HWND h) {
    static int lastClip[REVIEW_ACTIONS],lastW[REVIEW_ACTIONS],lastH[REVIEW_ACTIONS];
    BOOL active=FALSE;
    Placements moves={0};
    for(int i=0;i<REVIEW_ACTIONS;i++){
        HWND button=hReview[i];
        if(!button) continue;
        RECT r=reviewLayout.action[i];
        if(selected<0||IsRectEmpty(&r)){
            if(button==GetFocus()) SetFocus(h);
            if(hWorkspace&&workspaceOrigin==button) workspaceOrigin=h;
            showControl(button,FALSE);
            continue;
        }
        active=TRUE;
        wchar_t name[112],old[112]={0};
        if(i<2){
            const SkinLine *line=skins[selected].review.lines[i];
            swprintf(name,ARRAYSIZE(name),L"查看「%ls」系列",line->name);
        } else if(reviewOpen) wcscpy(name,L"收起资料依据");
        else if(reviewLayout.pending)
            swprintf(name,ARRAYSIZE(name),L"展开资料依据，待核实 %ls",skins[selected].review.pending);
        else wcscpy(name,L"展开资料依据");
        GetWindowTextW(button,old,ARRAYSIZE(old));
        if(wcscmp(name,old)) SetWindowTextW(button,name);
        int width=r.right-r.left,height=r.bottom-r.top;
        int top=r.top+detailHeadingHeight-detailScroll;
        int clip=clamp(visibleCoverHeight()-top,0,height);
        if(clip!=lastClip[i]||(clip&&(width!=lastW[i]||height!=lastH[i]))){
            HRGN region=clip?CreateRectRgn(0,clip,width,height):NULL;
            if(!SetWindowRgn(button,region,FALSE)&&region) DeleteObject(region);
            lastClip[i]=clip;lastW[i]=width;lastH[i]=height;
        }
        place(&moves,button,r.left,top,width,height);
    }
    applyPlacements(&moves);
    if(active) for(int i=0;i<REVIEW_ACTIONS;i++){
        if(!hReview[i]||IsRectEmpty(&reviewLayout.action[i])) continue;
        showControl(hReview[i],TRUE);
        InvalidateRect(hReview[i],NULL,FALSE);
    }
    return active;
}

static void drawReviewAction(const DRAWITEMSTRUCT *item) {
    int i=(int)item->CtlID-REVIEW_FIRST;
    if(selected<0||i<0||i>=REVIEW_ACTIONS) return;
    HDC dc=item->hDC;
    RECT box=item->rcItem;
    BOOL more=i==2;
    const SkinLine *line=more?NULL:skins[selected].review.lines[i];
    COLORREF paper=more?reviewPaper():C_SURFACE;
    fillColor(dc,box,paper);
    if(!more&&!line) return;
    ButtonState state=buttonState(item->hwndItem,(item->itemState&ODS_SELECTED)!=0,more&&reviewOpen);
    COLORREF ink=more?(reviewLayout.pending?palette->warning:lineInk()):lineInk();
    int hover=state.hover,press=state.press;
    COLORREF bg=blendColor(paper,ink,(more?3:8)+hover/10+press/13);
    COLORREF border=blendColor(bg,ink,(more?4:14)+hover/3);
    if(animateControls&&press>48) InflateRect(&box,-1,-1);
    rounded(dc,box,bg,border,12);
    const wchar_t *text=more?reviewLayout.button:line->name;
    int room=box.right-box.left;
    HFONT face=labelWidth(dc,smallFont,text)+px(25)<=room?smallFont:miniFont;
    int n=labelWidth(dc,face,text);
    BOOL icon=room>=n+px(45);
    int left=box.left+max(px(4),(room-n-px(icon?39:18))/2);
    int cy=(box.top+box.bottom)/2;
    if(icon){
        wchar_t glyph=more?(reviewLayout.pending?0xE7BA:0xE946):0xE8F1;
        symbol(dc,boxAt(left,cy-px(10),px(17),px(20)),glyph,ink);
        left+=px(21);
    }
    labelLine(dc,(RECT){left,box.top,box.right-px(16),box.bottom},face,ink,text,DT_LEFT);
    int delta=animateControls?MulDiv(px(2),hover,100):0;
    int x=min((int)box.right-px(16),left+n+px(5)+(!more?delta:0));
    int dy=more?(reviewOpen?-delta:delta):0;
    symbol(dc,boxAt(x,cy-px(10)+dy,px(15),px(20)),more?(reviewOpen?0xE70E:0xE70D):0xE76C,ink);
    if((item->itemState&ODS_FOCUS)&&!(item->itemState&ODS_NOFOCUSRECT))
        focusOutline(dc,box,ink,2);
}
#endif

