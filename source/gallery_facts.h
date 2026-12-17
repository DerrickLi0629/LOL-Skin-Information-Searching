#ifndef LOL_GALLERY_FACTS_H
#define LOL_GALLERY_FACTS_H

/* Additional text is part of the same clickable result. Never derive
   availability from a price, or a release date from a patch number. */
typedef struct {
    RECT date,calendar,tag,basket,access,basis;
    HFONT dateFace;
    const wchar_t *when,*limited,*region;
    CardLines method;
    BOOL unknown;
} GalleryFacts;

static GalleryFacts galleryFacts(HDC dc,RECT box,int skin) {
    GalleryFacts b={0};
    int height=box.bottom-box.top,width=box.right-box.left;
    if(height<=0||skin<0||skin>=SKIN_COUNT) return b;
    const Skin *item=&skins[skin];
    int x=box.left+px(9),end=box.right-px(9);
    BOOL tall=height>=px(70);
    int cy=box.top+(tall?px(18):height/2);
    const wchar_t *status=item->cells[FIELD_LIMITED];
    b.unknown=wcscmp(status,L"是")&&wcscmp(status,L"否");
    b.limited=b.unknown?L"限定待核实":*status==L'是'?L"限定":L"非限定";
    b.when=item->cells[FIELD_DATE];
    int tagWidth=max(px(46),labelWidth(dc,miniFont,b.limited)+px(13));
    const wchar_t *basis=item->review.dateBasis;
    BOOL uncertain=wcsstr(b.when,L"待核")!=NULL;
    const wchar_t *brief=!wcscmp(basis,L"海外参考")?L"海外":L"国服";
    int shortWidth=uncertain?0:labelWidth(dc,miniFont,brief)+px(7);
    int right=end-tagWidth-px(6);
    b.dateFace=width>=px(220)?smallFont:miniFont;
    if(labelWidth(dc,b.dateFace,b.when)+shortWidth>right-x) b.dateFace=miniFont;
    int text=labelWidth(dc,b.dateFace,b.when);
    /* Give even the smallest date a region. Drop the redundant limited
       badge before letting a reference date read as a Chinese release. */
    if(text+shortWidth<=right-x) b.tag=boxAt(end-tagWidth,cy-px(11),tagWidth,px(22));
    else right=end;
    int dateX=x;
    if(!uncertain){
        b.region=labelWidth(dc,miniFont,basis)+px(10)+text<=right-x?basis:brief;
        int n=labelWidth(dc,miniFont,b.region);
        b.basis=boxAt(x,cy-px(11),n+px(1),px(22));
        dateX+=n+px(7);
    } else if(text+px(23)<=right-x){
        b.calendar=boxAt(x,cy-px(10),px(17),px(20));
        dateX+=px(23);
    }
    b.date=(RECT){dateX,cy-px(12),right,cy+px(12)};
    if(!tall) return b;
    const wchar_t *method=item->cells[FIELD_ACCESS];
    int available=end-x-px(23),mid=box.top+px(48);
    CardLines *lines=&b.method;
    HFONT faces[]={smallFont,miniFont};
    for(unsigned i=0;i<ARRAYSIZE(faces);i++){
        lines->face=faces[i];
        lines->height=cardLineHeight(dc,lines->face);
        int length=labelWidth(dc,lines->face,method);
        if(length<=available||i+1==ARRAYSIZE(faces)){
            lstrcpynW(lines->line[0],method,ARRAYSIZE(lines->line[0]));
            lines->widths[0]=length;
            lines->line[1][0]=0;
            if(length>available) splitCardTitle(dc,method,available,lines);
            break;
        }
        if(lines->height<=px(19)&&splitCardTitle(dc,method,available,lines)) break;
    }
    int h=lines->height,y=mid-(lines->line[1][0]?h:h/2);
    b.basket=boxAt(x,y+h/2-px(10),px(17),px(20));
    b.access=boxAt(x+px(23),y,available,h);
    return b;
}

static void paintGalleryFacts(HDC dc,RECT box,int skin,unsigned hot,BOOL selectedCard) {
    GalleryFacts b=galleryFacts(dc,box,skin);
    if(!b.when) return;
    COLORREF accent=personalPage?collectionInk():focusInk();
    COLORREF tone=selectedCard?accent:blendColor(C_MUTED,accent,hot);
    COLORREF date=wcsstr(b.when,L"待核实")?palette->warning:C_TEXT;
    if(!IsRectEmpty(&b.calendar)) symbol(dc,b.calendar,0xE787,tone);
    if(b.region) labelLine(dc,b.basis,miniFont,*b.region==L'国'?collectionInk():C_MUTED,b.region,DT_LEFT);
    labelLine(dc,b.date,b.dateFace,date,b.when,DT_LEFT);
    if(!IsRectEmpty(&b.tag)){
        COLORREF ink=b.unknown?palette->warning:*b.limited==L'限'?accent:C_MUTED;
        COLORREF fill=blendColor(C_SURFACE,ink,darkMode?12:8);
        rounded(dc,b.tag,fill,fill,10);
        labelLine(dc,b.tag,miniFont,ink,b.limited,DT_CENTER);
    }
    if(!IsRectEmpty(&b.access)){
        symbol(dc,b.basket,0xE7BF,tone);
        COLORREF ink=wcsstr(b.method.line[0],L"待核实")?palette->warning:C_MUTED;
        cardInk(dc,b.access,&b.method,0,ink);
        if(b.method.line[1][0]){
            OffsetRect(&b.access,0,b.method.height);
            cardInk(dc,b.access,&b.method,1,ink);
        }
    }
}
#endif
