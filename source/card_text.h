#ifndef LOL_CARD_TEXT_H
#define LOL_CARD_TEXT_H

typedef struct {
    HFONT face;
    wchar_t line[2][96];
    int widths[2],height;
} CardLines;

static BOOL wordLetter(wchar_t c) {
    return (c>=L'A'&&c<=L'Z')||(c>=L'a'&&c<=L'z')||(c>=L'0'&&c<=L'9');
}

/* Find a balanced, two-line title. A word or hero boundary is preferable
   to wrapping just the last letter, year or closing quote onto another line. */
static BOOL splitCardTitle(HDC dc,const wchar_t *name,int available,CardLines *out) {
    int n=(int)wcslen(name);
    if(n<2||n>=(int)ARRAYSIZE(out->line[0])) return FALSE;
    int dx[ARRAYSIZE(out->line[0])];
    HGDIOBJ previous=SelectObject(dc,out->face);
    SIZE size={0};
    BOOL ok=GetTextExtentExPointW(dc,name,n,INT_MAX,NULL,dx,&size);
    SelectObject(dc,previous);
    if(!ok) return FALSE;
    int best=-1,score=INT_MAX,depth=0;
    for(int cut=1;cut<n;cut++){
        if(wcschr(L"（(“‘《【「『",name[cut-1])) depth++;
        else if(depth&&wcschr(L"）)”’》】」』",name[cut-1])) depth--;
        if(separator(name[cut-1])||(name[cut]>=0xDC00&&name[cut]<=0xDFFF)) continue;
        int start=cut;
        while(start<n&&separator(name[start])) start++;
        if(start==n) continue;
        int first=dx[cut-1],last=size.cx-dx[start-1];
        if(first>available||last>available) continue;
        int cost=abs(first-last);
        if(start==cut) cost+=clamp(available/2,px(48),px(100));
        if(depth) cost+=px(95);
        if(wordLetter(name[cut-1])&&wordLetter(name[cut])) cost+=px(80);
        if(wcschr(L"（(“‘《【",name[cut-1])||wcschr(L"）)？！?!：:·”’》】",name[start]))
            cost+=px(68);
        if(min(first,last)<available/4) cost+=px(36);
        if(cost<score){best=cut;score=cost;}
    }
    if(best<0) return FALSE;
    wmemcpy(out->line[0],name,best);
    out->line[0][best]=0;
    while(separator(name[best])) best++;
    lstrcpynW(out->line[1],name+best,ARRAYSIZE(out->line[1]));
    out->widths[0]=labelWidth(dc,out->face,out->line[0]);
    out->widths[1]=labelWidth(dc,out->face,out->line[1]);
    return max(out->widths[0],out->widths[1])<=available;
}

static int cardLineHeight(HDC dc,HFONT face) {
    HGDIOBJ saved=SelectObject(dc,face);
    TEXTMETRICW metrics;
    BOOL ok=GetTextMetricsW(dc,&metrics);
    SelectObject(dc,saved);
    return ok?(int)metrics.tmHeight:px(18);
}

static CardLines cardTitle(HDC dc,const wchar_t *name,int width,int available,BOOL allowWrap) {
    CardLines lines={.face=width>=px(208)?heroFont:boldFont};
    HFONT faces[]={lines.face,smallFont,miniFont};
    for(unsigned i=0;i<ARRAYSIZE(faces);i++){
        lines.face=faces[i];
        lines.widths[0]=labelWidth(dc,lines.face,name);
        if(lines.widths[0]<=available) break;
    }
    if(allowWrap&&lines.widths[0]>available){
        for(unsigned i=1;i<ARRAYSIZE(faces);i++){
            lines.face=faces[i];
            if(splitCardTitle(dc,name,available,&lines)){
                lines.height=cardLineHeight(dc,lines.face);
                return lines;
            }
        }
        lines.line[1][0]=0;
    }
    lstrcpynW(lines.line[0],name,ARRAYSIZE(lines.line[0]));
    return lines;
}

typedef struct {
    CardLines text;
    BOOL lozenge,topTier;
    int badgeWidth;
} CardPrice;

static CardPrice cardPrice(HDC dc,const Skin *skin,int width,int available,BOOL showTier) {
    wchar_t price[96];
    const wchar_t *value=wcsstr(skin->access,L"排位")?L"排位奖励":
                         listPrice(skin->price,price,ARRAYSIZE(price));
    int badgeWidth=showTier?px(width<px(162)?27:31):0;
    int room=available-(showTier?badgeWidth+px(5):0);
    HFONT face=width<px(186)?miniFont:smallFont;
    int needed=labelWidth(dc,face,value);
    if(needed>room&&face!=miniFont){
        face=miniFont;
        needed=labelWidth(dc,face,value);
    }
    /* Reserve the compact unit font for a complete currency that is only
       a few pixels too long. Do not downsize the entire card or a bundle. */
    if(needed>available&&!wcschr(value,L'＋')&&labelWidth(dc,unitFont,value)<=available){
        face=unitFont;
        needed=labelWidth(dc,face,value);
    }
    CardPrice p={.text={.face=face},.badgeWidth=badgeWidth};
    lstrcpynW(p.text.line[0],value,ARRAYSIZE(p.text.line[0]));
    const wchar_t *plus=wcschr(value,L'＋');
    if(needed>room&&plus&&plus>value&&(size_t)(plus-value)<ARRAYSIZE(p.text.line[0])){
        p.text.line[0][plus-value]=0;
        lstrcpynW(p.text.line[1],plus,ARRAYSIZE(p.text.line[1]));
        p.text.widths[1]=labelWidth(dc,face,p.text.line[1]);
        p.text.height=cardLineHeight(dc,face);
        needed=labelWidth(dc,face,p.text.line[0]);
    }
    /* Long event tokens stay complete. Keep the quantity on one line
       and the full currency on the next when even the small font is tight. */
    if(!plus&&needed>available){
        int cut=(int)wcsspn(value,L"0123456789");
        if(cut&&value[cut]&&wcslen(value)<ARRAYSIZE(p.text.line[0])){
            p.text.line[0][cut]=0;
            wcscpy(p.text.line[1],value+cut);
            p.text.widths[1]=labelWidth(dc,face,p.text.line[1]);
            p.text.height=cardLineHeight(dc,face);
            needed=labelWidth(dc,face,p.text.line[0]);
        }
    }
    p.text.widths[0]=needed;
    needed=max(needed,p.text.widths[1]);
    if(needed>room&&showTier){p.topTier=TRUE;room=available;}
    p.lozenge=needed+px(11)<=room;
    return p;
}
typedef struct {
    CardLines title;
    CardPrice price;
    RECT label,sub;
    int inkEnd;
} CardCaption;

/* Measure the actual caption before shading. A second title or price line
   needs a higher fade. Compact horizontal cards keep the right side clear
   for the illustration and its ownership mark. */
static CardCaption cardCaption(HDC dc,const Skin *skin,RECT r,BOOL narrow,BOOL showTier,int rise) {
    int w=r.right-r.left,margin=px(w<px(190)?10:13);
    int left=r.left+margin,right=r.right-margin;
    int end=right;
    if(narrow) end=min(right-px(18),left+max(px(122),MulDiv(w,57,100)));
    CardLines title=cardTitle(dc,skin->name,w,end-left,TRUE);
    CardPrice price=cardPrice(dc,skin,w,(narrow?end:right)-left,showTier);
    int titleH=title.line[1][0]?title.height*2:px(narrow?23:26);
    int priceH=px(20)+price.text.height;
    int y=r.bottom-px(6)-priceH-titleH+px(1)+rise;
    if(narrow){
        int space=max(0,(r.bottom-r.top-titleH-priceH)/2);
        y=r.top+space+clamp(rise,-space,space);
    }
    RECT label=boxAt(left,y,end-left,titleH);
    RECT sub=boxAt(left,label.bottom-(narrow?0:px(1)),(narrow?end:right)-left,px(20));
    int nameW=max(title.widths[0],title.widths[1]);
    int priceW=max(price.text.widths[0],price.text.widths[1])+(price.lozenge?px(11):0);
    if(narrow&&showTier&&!price.topTier){
        sub.right=min(sub.right,sub.left+priceW+px(12)+price.badgeWidth);
        priceW=sub.right-sub.left;
    }
    return (CardCaption){title,price,label,sub,left+max(nameW,priceW)};
}
#endif
