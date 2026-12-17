#ifndef LOL_ART_TOOLBAR_H
#define LOL_ART_TOOLBAR_H
#include "card_text.h"

/* Work in the expanded header's coordinate system. The complete header and
   its native controls travel together when the reader hides the tools. */
typedef struct {
    RECT back,mode,info,minus,fit,plus,avatar;
    int textLeft,textRight,stepRight;
} ArtTools;

static ArtTools artTools(int width,int count) {
    ArtTools tools={0};
    BOOL small=width<px(772);
    int margin=px(small?12:18),top=px(14),button=px(36),gap=px(5);
    int fit=px(small?68:80),mode=px(width<px(832)?36:95);
    tools.back=backButtonBox();
    tools.plus=boxAt(width-margin-button,top,button,button);
    tools.fit=boxAt(tools.plus.left-gap-fit,top,fit,button);
    tools.minus=boxAt(tools.fit.left-gap-button,top,button,button);
    tools.mode=boxAt(tools.minus.left-px(12)-mode,top,mode,button);
    int info=width<px(924)?button:px(95);
    tools.info=boxAt(tools.mode.left-px(6)-info,top,info,button);
    tools.stepRight=tools.info.left-px(small?11:18);
    tools.textRight=tools.stepRight;
    if(count>1) tools.textRight-=px(count>=1000?105:count>=100?91:count>=10?74:56);
    tools.textLeft=tools.back.right+px(small?7:18);
    if(width>=px(895)){
        tools.avatar=boxAt(tools.textLeft,px(12),px(40),px(40));
        tools.textLeft=tools.avatar.right+px(13);
    }
    return tools;
}

static CardLines artHeadingTitle(HDC dc,int room,const wchar_t *name) {
    int title=labelWidth(dc,sectionFont,name);
    if(title>room) return cardTitle(dc,name,room,room,TRUE);
    CardLines result={.face=sectionFont,.widths={title,0}};
    lstrcpynW(result.line[0],name,ARRAYSIZE(result.line[0]));
    return result;
}

/* Reserve the lower 24 logical pixels for the secondary line. At 96 DPI a
   two-line CJK title can be 38 physical pixels tall. Center it in what is
   left, rounding toward the top so the two bounding boxes never overlap. */
static int artHeadingTop(int lineHeight) {
    return max(0,(px(40)-2*lineHeight)/2);
}

static void artDescription(HDC dc,const Skin *skin,int room,wchar_t text[180]) {
    wchar_t price[100];
    const wchar_t *cost=wcsstr(skin->access,L"排位")?L"排位奖励":
                        listPrice(skin->price,price,ARRAYSIZE(price));
    swprintf(text,180,L"%ls   ·   %ls   ·   ID %ls",skin->hero,cost,skin->id);
    if(labelWidth(dc,smallFont,text)>room)
        swprintf(text,180,L"%ls   ·   ID %ls",cost,skin->id);
    if(labelWidth(dc,smallFont,text)>room)
        swprintf(text,180,L"ID %ls",skin->id);
}

static void drawArtHeading(HDC dc,int width) {
    ArtTools p=artTools(width,artView.count);
    int key=artView.rows[artView.index];
    const Skin *skin=skins+key;
    if(!IsRectEmpty(&p.avatar)&&drawPortrait(dc,portraitIndex(skin->id),p.avatar))
        outline(dc,p.avatar,blendColor(C_LINE,focusInk(),45),10,1);
    int room=p.textRight-p.textLeft;
    CardLines title=artHeadingTitle(dc,room,skin->name);
    int x=p.textLeft;
    int longest=max(title.widths[0],title.widths[1]);
    BOOL wrap=title.line[1][0]!=0;
    for(int i=0;i<(wrap?2:1);i++){
        int y=wrap?artHeadingTop(title.height)+i*title.height:px(6);
        RECT label=boxAt(x,y,room,wrap?title.height:px(27));
        labelLine(dc,label,title.face,C_TEXT,title.line[i],DT_LEFT);
    }
    if(skinIsOwned(key)&&!wrap&&room-longest>=px(74)){
        RECT owned=boxAt(x+longest+px(9),px(10),px(61),px(20));
        rounded(dc,owned,collectionTint(),collectionTint(),9);
        labelLine(dc,owned,miniFont,collectionInk(),L"已拥有",DT_CENTER);
        longest+=px(71);
    }
    int mid=wrap?px(51):px(44);
    RECT tag=boxAt(x,mid-px(9),px(29),px(18));
    COLORREF tier=tierColor(skin->quality);
    COLORREF chip=blendColor(C_SURFACE,tier,darkMode?15:9);
    rounded(dc,tag,chip,chip,8);
    labelLine(dc,tag,miniFont,tier,skin->quality,DT_CENTER);
    wchar_t meta[180];
    int start=tag.right+px(9);
    artDescription(dc,skin,p.textRight-start,meta);
    labelLine(dc,(RECT){start,mid-px(11),p.textRight,mid+px(11)},smallFont,C_MUTED,meta,DT_LEFT);
    longest=max(longest,start-x+labelWidth(dc,smallFont,meta));
    if(artView.count<=1) return;
    wchar_t step[52];
    swprintf(step,ARRAYSIZE(step),L"%d / %d",artView.index+1,artView.count);
    HFONT face=width>=px(772)?boldFont:smallFont;
    int stepW=max(px(38),labelWidth(dc,face,step));
    RECT number={p.stepRight-stepW-px(1),px(13),p.stepRight,px(39)};
    labelLine(dc,number,face,C_TEXT,step,DT_CENTER);
    RECT track=boxAt(number.left,px(42),number.right-number.left,px(3));
    rounded(dc,track,palette->soft,palette->soft,4);
    track.right=track.left+max(px(2),MulDiv(track.right-track.left,artView.index+1,artView.count));
    rounded(dc,track,focusInk(),focusInk(),4);
    const wchar_t *help=artView.scaleTrack.to>FIT_SCALE?
                        L"拖动平移   ·   M 定位图   ·   0 复位":L"单击放大   ·   滚轮缩放";
    RECT hint={x+longest+px(22),0,number.left-px(28),px(64)};
    if(hint.right-hint.left>=labelWidth(dc,smallFont,help))
        labelLine(dc,hint,smallFont,C_MUTED,help,DT_RIGHT);
}
#endif
