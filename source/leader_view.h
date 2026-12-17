#ifndef LOL_LEADER_VIEW_H
#define LOL_LEADER_VIEW_H

/* The three collection shortcuts are native buttons. One cached thumbnail
   represents each hero, chosen from this profile's actual collection. */
static void refreshLeaderImages(int skin) {
    if(!showLeaders()) return;
    for(unsigned i=0;i<leaderCount;i++)
        if(hLeader[i]&&(skin<0||leaders[i].art==skin)) InvalidateRect(hLeader[i],NULL,FALSE);
}

typedef struct {
    RECT art,rank,title,count,track;
    BOOL row;
} LeaderBox;

static LeaderBox leaderBounds(RECT r) {
    int w=r.right-r.left,h=r.bottom-r.top;
    int mid=(r.top+r.bottom)/2;
    LeaderBox b={.row=h<px(60),.art=r};
    if(b.row){
        b.art.left=r.left+px(19);
        b.art.right=r.left+clamp(MulDiv(w,41,100),px(82),px(127));
        b.rank=boxAt(r.left+px(4),mid-px(11),px(20),px(22));
        int x=b.art.right+px(2);
        b.title=(RECT){x,mid-px(21),r.right-px(8),mid+px(1)};
        b.count=(RECT){x,mid+px(1),x+px(54),mid+px(20)};
        b.track=(RECT){b.count.right+px(5),mid+px(9),r.right-px(11),mid+px(13)};
    } else {
        b.rank=boxAt(r.left+px(7),r.top+px(7),px(21),px(21));
        b.title=(RECT){r.left+px(6),r.bottom-px(55),r.right-px(6),r.bottom-px(31)};
        b.count=(RECT){b.title.left,b.title.bottom,b.title.right,r.bottom-px(13)};
        int pad=clamp(w/6,px(13),px(32));
        b.track=(RECT){r.left+pad,r.bottom-px(10),r.right-pad,r.bottom-px(7)};
    }
    return b;
}

static HFONT leaderTitleFace(HDC dc,RECT title,const wchar_t *name) {
    int room=title.right-title.left;
    if(labelWidth(dc,boldFont,name)<=room) return boldFont;
    return labelWidth(dc,smallFont,name)<=room?smallFont:miniFont;
}

static void leaderArt(HWND button,HDC dc,RECT box,LeaderBox *b,const CollectionLeader *hero,
                      COLORREF ink,unsigned phase,unsigned hover) {
    SkinCard tile={.index=hero->art};
    if(!loadCardArt(button,&tile)){
        int side=px(b->row?36:43);
        int x=(b->art.right+b->art.left-side)/2;
        int y=b->row?(box.top+box.bottom-side)/2:box.top+px(11);
        RECT face=boxAt(x,y,side,side);
        if(!drawPortrait(dc,hero->portrait,face)) drawCollectionAlbum(dc,face);
        outline(dc,face,C_LINE,10,1);
        return;
    }
    int zoom=1000+MulDiv(60,(int)hover,100)+mixPosition(35,0,phase);
    SkinFrame frame=skinFrame(tile.width,tile.height,b->art,hero->art,
                              b->row?frameRow:frameCard,zoom);
    if(!b->row){
        reserveCaption(&frame,b->title.top);
        if(skinFocus(hero->art).x<36) OffsetRect(&b->rank,box.right-b->rank.right-px(7),0);
    }
    int clip=clipRounded(dc,box,17);
    paintCardArtwork(dc,&tile,frame);
    RECT fade=frame.dest;
    if(b->row){
        fade.right=fade.left+px(16);
        shadeOverlay(dc,fade,ink,255,0,FALSE);
        fade.right=frame.dest.right;
        fade.left=fade.right-px(18);
        shadeOverlay(dc,fade,ink,0,255,FALSE);
    } else {
        fade.top=max(box.top,b->title.top-px(27));
        fade.bottom=b->title.top;
        shadeOverlay(dc,fade,ink,0,160,TRUE);
        fade.top=fade.bottom;
        fade.bottom=frame.dest.bottom;
        shadeOverlay(dc,fade,ink,160,255,TRUE);
    }
    if(phase<MOTION_FULL){
        int tint=mixPosition(92,0,phase);
        shadeOverlay(dc,frame.dest,ink,tint,tint,TRUE);
    }
    if(clip) RestoreDC(dc,clip);
}

static void drawLeaderButton(const DRAWITEMSTRUCT *item) {
    unsigned slot=item->CtlID-ID_HERO_SHORTCUT;
    if(slot>=leaderCount) return;
    const CollectionLeader *hero=leaders+slot;
    HDC dc=item->hDC;
    RECT box=item->rcItem;
    ButtonState state=buttonState(item->hwndItem,(item->itemState&ODS_SELECTED)!=0,FALSE);
    BOOL focused=(item->itemState&ODS_FOCUS)&&!(item->itemState&ODS_NOFOCUSRECT);
    fillColor(dc,box,C_SURFACE);
    int inset=MulDiv(px(1),state.press,100);
    InflateRect(&box,-inset,-inset);
    LeaderBox b=leaderBounds(box);
    unsigned phase=barProgress(slot+1);
    COLORREF accent=b.row?collectionInk():RGB(158,245,219);
    COLORREF ink=b.row?blendColor(palette->header,collectionTint(),(state.hover+state.press)/3):
                      blendColor(RGB(6,19,30),RGB(11,43,52),state.hover);
    COLORREF title=b.row?C_TEXT:RGB(255,255,255);
    rounded(dc,box,ink,ink,17);
    leaderArt(item->hwndItem,dc,box,&b,hero,ink,phase,state.hover);
    const COLORREF medallion[]={RGB(255,219,147),RGB(211,231,252),RGB(251,189,155)};
    COLORREF color=medallion[slot],rim=RGB(16,29,43);
    rounded(dc,b.rank,rim,blendColor(rim,color,62),20);
    wchar_t number[8],count[32];
    swprintf(number,ARRAYSIZE(number),L"%u",slot+1);
    labelLine(dc,b.rank,smallFont,color,number,DT_CENTER);
    int align=b.row?DT_LEFT:DT_CENTER;
    labelLine(dc,b.title,leaderTitleFace(dc,b.title,hero->name),title,hero->name,align);
    swprintf(count,ARRAYSIZE(count),b.row?L"%d / %d":L"%d / %d 款",hero->owned,hero->total);
    labelLine(dc,b.count,miniFont,accent,count,align);
    if(b.track.right-b.track.left>=px(19)){
        COLORREF bg=blendColor(ink,accent,24);
        rounded(dc,b.track,bg,bg,5);
        if(phase&&hero->owned&&hero->total){
            int span=MulDiv(b.track.right-b.track.left,hero->owned,hero->total);
            b.track.right=b.track.left+max(1,MulDiv(span,phase,MOTION_FULL));
            rounded(dc,b.track,accent,accent,5);
        }
    }
    outline(dc,box,focused?collectionInk():blendColor(C_LINE,collectionInk(),state.hover*3/4),17,1);
    if(focused) focusOutline(dc,box,accent,3);
}
#endif
