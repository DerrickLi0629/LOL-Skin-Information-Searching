#ifndef LOL_ART_INFO_H
#define LOL_ART_INFO_H

/* A separate row above the filmstrip, never composited over the image.
   Read the viewer's current skin, not the selection behind the workspace.
   Use the full field values, including price notes and unconfirmed dates. */
typedef struct {
    int field;
    const wchar_t *name;
    wchar_t glyph;
    RECT box;
} ArtFact;

enum { ART_FACTS=5 };

static int artFacts(int width,ArtFact facts[ART_FACTS]) {
    BOOL wide=width>=px(786);
    int count=wide?5:4;
    int edge=px(wide?18:12),gap=px(wide?22:16);
    int span=min(width-2*edge,px(1220));
    int body=span-(count-1)*gap;
    int rarity=wide?max(px(96),body*15/100):0;
    int remaining=body-rarity;
    int price=remaining*31/100,date=remaining*21/100;
    int limited=max(px(63),remaining*12/100);
    int access=remaining-price-date-limited;
    const int widths[]={price,date,access,limited,rarity};
    const int fields[]={FIELD_PRICE,FIELD_DATE,FIELD_ACCESS,FIELD_LIMITED,FIELD_RARITY};
    const wchar_t *names[]={L"价格与兑换",L"资料日期",L"获取方式",L"是否限定",L"官服稀有度"};
    const wchar_t icons[]={0xE8EC,0xE787,0xE7BF,0xE823,0xE734};
    int x=(width-span)/2;
    for(int i=0;i<count;i++){
        facts[i]=(ArtFact){fields[i],names[i],icons[i],boxAt(x,0,widths[i],px(ART_INFO_HEIGHT))};
        x+=widths[i]+gap;
    }
    return count;
}

static CardLines artFactValue(HDC dc,const ArtFact *slot,const Skin *skin) {
    int w=slot->box.right-slot->box.left;
    const wchar_t *value=skin->cells[slot->field];
    CardLines lines=cardTitle(dc,value,w,w,TRUE);
    /* A full historical price can contain a second date. Prefer the
       parenthetical note as a unit over a line ending with a separator. */
    if(lines.line[1][0]&&(slot->field==FIELD_PRICE||slot->field==FIELD_DATE)){
        const wchar_t *note=wcschr(value,L'（');
        if(note&&note>value&&wcslen(value)<ARRAYSIZE(lines.line[0])){
            HFONT fonts[]={smallFont,miniFont};
            for(unsigned i=0;i<ARRAYSIZE(fonts);i++){
                int w2=labelWidth(dc,fonts[i],note);
                if(w2>w) continue;
                wchar_t first[ARRAYSIZE(lines.line[0])];
                lstrcpynW(first,value,(int)(note-value)+1);
                int w1=labelWidth(dc,fonts[i],first);
                if(w1>w) continue;
                lines.face=fonts[i];
                lines.height=cardLineHeight(dc,lines.face);
                lines.widths[0]=w1;lines.widths[1]=w2;
                wcscpy(lines.line[0],first);
                wcscpy(lines.line[1],note);
                break;
            }
        }
    }
    if(!lines.height) lines.height=cardLineHeight(dc,lines.face);
    return lines;
}

static void paintArtInfo(HDC dc,RECT box) {
    if(box.bottom<=box.top||box.right<=box.left) return;
    ArtFact facts[ART_FACTS];
    int n=artFacts(box.right-box.left,facts);
    const Skin *item=&skins[artView.rows[artView.index]];
    int saved=SaveDC(dc);
    IntersectClipRect(dc,box.left,box.top,box.right,box.bottom);
    OffsetViewportOrgEx(dc,box.left,box.top,NULL);
    fillColor(dc,boxAt(0,0,box.right-box.left,px(ART_INFO_HEIGHT)),C_SURFACE);
    ArtFact *previous=NULL;
    for(int i=0;i<n;i++){
        ArtFact *slot=facts+i;
        if(slot->field==FIELD_PRICE) slot->name=item->review.priceBasis;
        if(slot->field==FIELD_DATE) slot->name=item->review.dateBasis;
        RECT cell=slot->box;
        int w=cell.right-cell.left;
        if(previous){
            int border=(cell.left+previous->box.right)/2;
            fillColor(dc,boxAt(border,px(17),1,px(50)),C_LINE);
        }
        previous=slot;
        int x=cell.left;
        if(w>=labelWidth(dc,smallFont,slot->name)+px(24)){
            symbol(dc,boxAt(x,px(9),px(17),px(21)),slot->glyph,C_MUTED);
            x+=px(23);
        }
        labelLine(dc,(RECT){x,px(9),cell.right,px(30)},smallFont,C_MUTED,slot->name,DT_LEFT);
        CardLines value=artFactValue(dc,slot,item);
        int rows=value.line[1][0]?2:1;
        int y=px(53)-value.height*rows/2;
        COLORREF ink=wcsstr(item->cells[slot->field],L"待核实")?palette->warning:
            slot->field==FIELD_PRICE?focusInk():C_TEXT;
        for(int j=0;j<rows;j++,y+=value.height)
            labelLine(dc,boxAt(cell.left,y,w,value.height),value.face,ink,value.line[j],DT_LEFT);
    }
    RestoreDC(dc,saved);
}
#endif
