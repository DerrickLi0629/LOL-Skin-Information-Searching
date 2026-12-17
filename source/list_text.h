#ifndef LOL_LIST_TEXT_H
#define LOL_LIST_TEXT_H
#include "card_text.h"

/* The price column should not reserve room for the longest bundle on every
   row. Keep the name readable before adding the duplicate hero column. */
typedef struct { int name,hero,tier,price; } CatalogColumns;
static inline CatalogColumns catalogColumns(int available,int heroWidth,int priceWidth) {
    CatalogColumns c={0};
    c.tier=px(58);
    c.hero=available>=px(250+58+124)+heroWidth?heroWidth:0;
    int remaining=available-c.hero-c.tier;
    c.price=clamp(remaining-px(178),px(99),px(124));
    if(remaining>px(414)) c.price=clamp(remaining-px(290),c.price,priceWidth);
    c.name=max(px(128),remaining-c.price);
    return c;
}

static inline int listArtWidth(int column) {
    if(column<px(235)) return 0;
    return px(column<px(302)?46:54);
}

static inline RECT listTitleBox(RECT r,int artWidth) {
    r.left+=px(20);
    if(artWidth) r.left+=artWidth+px(9);
    return r;
}

/* Keep numbers intact and bind the plus to one of the component prices.
   All other labels use the same punctuation-aware breaker as gallery cards. */
static BOOL splitListPrice(HDC dc,const wchar_t *label,int room,CardLines *lines) {
    const wchar_t *plus=wcschr(label,L'＋');
    if(!plus||plus==label||wcslen(label)>=ARRAYSIZE(lines->line[0]))
        return splitCardTitle(dc,label,room,lines);
    int cut=(int)(plus-label);
    for(int i=0;i<2;i++,cut++){
        wmemcpy(lines->line[0],label,cut);
        lines->line[0][cut]=0;
        wcscpy(lines->line[1],label+cut);
        for(int n=0;n<2;n++)
            lines->widths[n]=labelWidth(dc,lines->face,lines->line[n]);
        if(max(lines->widths[0],lines->widths[1])<=room) return TRUE;
    }
    return FALSE;
}

static inline CardLines listText(HDC dc,const wchar_t *text,int room,int height,
                                 BOOL price,BOOL chosen) {
    CardLines result={0};
    HFONT faces[]={chosen&&!price?heroFont:font,smallFont,miniFont};
    for(unsigned i=0;i<ARRAYSIZE(faces);i++){
        result.face=faces[i];
        int width=labelWidth(dc,result.face,text);
        if(width<=room){
            result.widths[0]=width;
            result.line[1][0]=0;
            lstrcpynW(result.line[0],text,ARRAYSIZE(result.line[0]));
            return result;
        }
        /* Long titles get two readable lines. Short unit prices prefer
           a single line even if that requires the smaller type size. */
        if(!i||(price&&i==1&&!wcschr(text,L'＋'))) continue;
        result.height=cardLineHeight(dc,result.face);
        if(2*result.height>height) continue;
        if(price?splitListPrice(dc,text,room,&result):splitCardTitle(dc,text,room,&result))
            return result;
    }
    result.line[1][0]=0;
    lstrcpynW(result.line[0],text,ARRAYSIZE(result.line[0]));
    return result;
}
#endif
