#ifndef LOL_SKIN_CARD_H
#define LOL_SKIN_CARD_H
#include "card_text.h"
/* Artwork tiles are shared by the edition, hero overview and gallery. All
   captions are laid out in device pixels after cropping the original art. */
typedef struct {
    int index;
    HBITMAP image;
    int width,height;
    unsigned hover,press,entry;
    BOOL focus,selected,showTier,waiting;
    const ArtRaster *prepared;
    const ArtSample *sample;
    BYTE sampleOpacity;
} SkinCard;
#include "gallery_sample.h"

/* Native buttons should never blur an already cached picture. Record the
   ID only if a sample was actually shown. A fresh paint can reuse the
   button's hover timer until the original has fully replaced that sample.
   Pass no window when composing the final frame of a page turn. */
static BOOL loadCardArt(HWND button,SkinCard *tile) {
    Thumbnail *image=thumbnail(tile->index);
    DWORD_PTR data=0;
    ButtonMotion *track=button&&GetWindowSubclass(button,buttonSubclass,1,&data)?
                        (ButtonMotion *)data:NULL;
    int key=tile->index+1;
    BOOL reveal=track&&track->sampleKey==key;
    if(track) track->sampleKey=0;
    if(!image||!image->bitmap){
        tile->sample=artSample(tile);
        tile->sampleOpacity=255;
        if(track&&tile->sample&&!image&&animateControls) track->sampleKey=key;
        return tile->sample!=NULL;
    }
    tile->image=image->bitmap;
    tile->width=image->width;tile->height=image->height;
    if(reveal&&animateControls&&GetCapture()!=hDivider&&IsWindowVisible(button)){
        uint64_t now=motionNow();
        unsigned phase=motionPhase(now>=image->ready?now-image->ready:0,120);
        BYTE opacity=(BYTE)mixPosition(255,0,easeInOut(phase));
        if(opacity&&SetTimer(button,BUTTON_MOTION_TIMER,MOTION_FRAME,NULL)){
            tile->sample=artSample(tile);
            tile->sampleOpacity=opacity;
            track->sampleKey=key;
        }
    }
    return TRUE;
}

static void cardCheck(HDC dc,RECT box) {
    COLORREF fill=RGB(11,63,57);
    rounded(dc,box,fill,RGB(94,198,168),20);
    symbol(dc,box,0xE73E,RGB(179,255,226));
}

/* A lone card on a wide last page can be six times wider than tall.
   Keep the face clear by moving its caption to the side. */
static BOOL sideCaption(int w,int h) {
    return h<=px(95)||(w>=px(394)&&w*10>=h*33);
}

static RECT cardArtBounds(RECT box,int index,BOOL narrow) {
    if(narrow){
        int x=skinFocus(index).x;
        int gap=clamp(100-2300/max(1,100-x),34,66);
        box.left+=MulDiv(box.right-box.left,gap,100);
    }
    return box;
}

typedef struct { RECT stamp,arrow; } CardCorners;

/* Pick a corner from the resting crop. Re-evaluating the anchor from the
   animated zoom would make the check jump when the pointer moves in. */
static CardCorners cardCorners(RECT base,RECT box,const SkinCard *tile,BOOL narrow,
                               BOOL owned,int topTierWidth) {
    CardCorners out={0};
    if(!owned&&!tile->hover&&!tile->selected&&!tile->focus) return out;
    RECT art=cardArtBounds(base,tile->index,narrow);
    SkinFrame rest=skinFrame(tile->width,tile->height,art,tile->index,
                             narrow?frameCompact:frameCard,1000);
    BOOL high=tile->width>0&&rest.subject.y<base.top+px(42);
    BOOL leftFace=high&&rest.subject.x<base.left+px(43);
    int space=topTierWidth?topTierWidth+px(6):0;
    BOOL rightFace=high&&rest.subject.x>base.right-px(48)-space;
    BOOL stampRight=narrow||leftFace;
    if(owned){
        int x=stampRight?box.right-px(31)-space:box.left+px(9);
        int y=narrow&&rightFace?box.bottom-px(30):box.top+px(9);
        out.stamp=boxAt(x,y,px(21),px(21));
    }
    /* A long currency label moves the tier to the upper right. At the
       smallest width the remaining arrow would land over the face when
       the bottom caption pulls the crop up. Keep the tier and check. */
    BOOL roomForArrow=!topTierWidth||narrow||base.right-base.left>=px(176);
    if(roomForArrow&&(tile->hover||tile->selected||tile->focus)&&!rightFace&&!(stampRight&&owned)){
        int delta=space+MulDiv(px(4),100-tile->hover,100);
        out.arrow=boxAt(box.right-px(32)-delta,box.top+px(9),px(23),px(23));
    }
    return out;
}

static BOOL paintCardArtwork(HDC dc,const SkinCard *tile,SkinFrame frame) {
    const ArtRaster *r=tile->prepared;
    RECT dest=frame.dest;
    if(r&&r->pixels&&r->width==dest.right-dest.left&&r->height==dest.bottom-dest.top&&
       EqualRect(&r->sample,&frame.sample)&&copyArtPixels(dc,dest,r->pixels)) return TRUE;
    BOOL drawn=tile->image&&drawArtFrame(dc,tile->image,dest,frame.sample);
    if(!tile->sample) return drawn;
    return paintSample(dc,tile->sample,tile,frame,TRUE,0,drawn?tile->sampleOpacity:255)||drawn;
}

/* The breaker has already measured and split these captions. Reuse that
   work for each line. Unusually narrow controls still get an ellipsis. */
static void cardInk(HDC dc,RECT box,const CardLines *text,int index,COLORREF color) {
    const wchar_t *value=text->line[index];
    if(text->widths[index]>box.right-box.left){
        labelLine(dc,box,text->face,color,value,DT_LEFT);
        return;
    }
    HGDIOBJ saved=SelectObject(dc,text->face);
    COLORREF ink=SetTextColor(dc,color);
    int mode=SetBkMode(dc,TRANSPARENT);
    TEXTMETRICW metrics;
    if(GetTextMetricsW(dc,&metrics)){
        int y=box.top+(box.bottom-box.top-metrics.tmHeight)/2;
        ExtTextOutW(dc,box.left,y,ETO_CLIPPED,&box,value,(UINT)wcslen(value),NULL);
    } else labelLine(dc,box,text->face,color,value,DT_LEFT);
    SetBkMode(dc,mode);SetTextColor(dc,ink);SelectObject(dc,saved);
}

/* Return the height above the caption for the gallery entrance shade. */
static int drawSkinCard(HDC dc,RECT bounds,SkinCard tile) {
    if(tile.index<0||tile.index>=SKIN_COUNT) return 0;
    const Skin *skin=&skins[tile.index];
    BOOL narrow=sideCaption(bounds.right-bounds.left,bounds.bottom-bounds.top);
    RECT baseBox=bounds;
    int dy=MulDiv(px(2),tile.press,100);
    InflateRect(&bounds,-dy,-dy);
    int step=1000+MulDiv(55,tile.hover,100)+mixPosition(24,0,tile.entry);
    COLORREF dark=RGB(6,13,25);
    int rise=mixPosition(px(narrow?3:5),0,tile.entry)-MulDiv(px(2),tile.hover,100);
    CardCaption caption=cardCaption(dc,skin,bounds,narrow,tile.showTier,rise);
    CardPrice price=caption.price;
    CardLines title=caption.title;
    RECT label=caption.label,sub=caption.sub;
    const ArtSample *proxy=tile.waiting?artSample(&tile):NULL;
    BOOL empty=tile.waiting&&!proxy;
    int saved=empty?0:clipRounded(dc,bounds,18);
    RECT art=cardArtBounds(bounds,tile.index,narrow);
    if(narrow) fillColor(dc,bounds,dark);
    SkinFrame frame=skinFrame(tile.width,tile.height,art,tile.index,
                              narrow?frameCompact:frameCard,step);
    if(!narrow) reserveCaption(&frame,label.top-rise);
    if(frame.dest.bottom<bounds.bottom)
        fillColor(dc,(RECT){bounds.left,frame.dest.bottom,bounds.right,bounds.bottom},dark);
    if(empty||(proxy&&!paintSample(dc,proxy,&tile,frame,narrow,label.top,255))){
        COLORREF base=personalPage?RGB(15,42,46):RGB(19,34,54);
        rounded(dc,bounds,base,base,18);
    } else if(!proxy&&!paintCardArtwork(dc,&tile,frame)){
        gradient(dc,bounds,RGB(23,56,78),RGB(13,22,39),FALSE);
        int x=bounds.right-px(57),y=bounds.top+px(12);
        drawPortrait(dc,portraitIndex(skin->id),boxAt(x,y,px(43),px(43)));
    }
    if(narrow){
        /* A short title can end before the artwork starts. Always give
           the dark edge a ramp and let the light return at the face. */
        int span=art.right-art.left;
        RECT fade=art;
        fade.right=clamp(caption.inkEnd,art.left+max(1,span/6),art.right-px(7));
        shadeOverlay(dc,fade,dark,255,181,FALSE);
        fade.left=fade.right;
        fade.right=clamp(frame.subject.x,fade.left+span/5,art.right);
        shadeOverlay(dc,fade,dark,181,0,FALSE);
    } else if(!tile.waiting){
        RECT fade=bounds;
        fade.bottom=max(bounds.top+1,label.top);
        fade.top=max(bounds.top,fade.bottom-px(32));
        shadeOverlay(dc,fade,dark,0,151,TRUE);
        fade.top=fade.bottom;fade.bottom=frame.dest.bottom;
        shadeOverlay(dc,fade,dark,151,fade.bottom<bounds.bottom?255:251,TRUE);
    }
    if(!tile.waiting&&tile.entry<MOTION_FULL){
        int tint=mixPosition(85,0,tile.entry);
        shadeOverlay(dc,bounds,dark,tint,tint,TRUE);
    }
    if(saved) RestoreDC(dc,saved);
    COLORREF accent=personalPage?RGB(139,240,208):RGB(251,216,151);
    for(int i=0;i<2&&title.line[i][0];i++){
        RECT line=label;
        if(title.line[1][0]){
            line.top=label.top+title.height*i;
            line.bottom=line.top+title.height;
        }
        if(!tile.waiting){
            RECT shadow=line;OffsetRect(&shadow,0,px(1));
            cardInk(dc,shadow,&title,i,dark);
        }
        cardInk(dc,line,&title,i,RGB(255,255,255));
    }
    if(tile.showTier){
        int y=price.topTier?bounds.top+px(10):sub.top+price.text.height-px(1);
        RECT badge=boxAt(sub.right-price.badgeWidth,y,price.badgeWidth,px(19));
        COLORREF tier=tierColor(skin->quality);
        if(!darkMode) tier=blendColor(tier,RGB(255,255,255),63);
        COLORREF bg=blendColor(RGB(10,19,29),tier,17);
        rounded(dc,badge,bg,blendColor(bg,tier,23),10);
        labelLine(dc,badge,miniFont,tier,skin->quality,DT_CENTER);
        if(!price.topTier) sub.right=badge.left-px(5);
    }
    if(price.lozenge){
        int cy=(sub.top+sub.bottom)/2;
        lozenge(dc,boxAt(sub.left,cy-px(4),px(6),px(8)),accent);
        sub.left+=px(11);
    }
    cardInk(dc,sub,&price.text,0,accent);
    if(price.text.line[1][0]){
        OffsetRect(&sub,0,price.text.height);
        cardInk(dc,sub,&price.text,1,accent);
    }
    CardCorners pins=cardCorners(baseBox,bounds,&tile,narrow,
                                  !personalPage&&skinIsOwned(tile.index),
                                  price.topTier?price.badgeWidth:0);
    if(!IsRectEmpty(&pins.stamp)) cardCheck(dc,pins.stamp);
    if(!IsRectEmpty(&pins.arrow)){
        rounded(dc,pins.arrow,RGB(17,30,45),RGB(103,124,139),22);
        symbol(dc,pins.arrow,0xE76C,accent);
    }
    COLORREF edge=tile.selected||tile.focus?focusInk():blendColor(C_LINE,focusInk(),tile.hover*8/10);
    outline(dc,bounds,edge,18,1);
    if(tile.selected||tile.focus){
        RECT inside=bounds;
        InflateRect(&inside,-px(2),-px(2));
        outline(dc,inside,accent,15,px(2));
    }
    return narrow?0:max(0,label.top-bounds.top);
}
#endif
