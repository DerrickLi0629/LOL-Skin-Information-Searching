/* Run against the same GDI typefaces as the application. No window or
   clipboard access is needed. The narrowest size includes the press inset. */
#define wWinMain catalogMainUnused
#include "../main.c"
#undef wWinMain
#include <assert.h>

static int errors;
static void cardFailure(const char *kind,const Skin *item,int available,int used) {
    if(errors++<18)
        printf("FAIL %s id=%lu dpi=%d available=%d used=%d\n",kind,
               wcstoul(item->id,NULL,10),scale,available,used);
}

static int compactLength(const wchar_t *s) {
    int n=0;
    while(*s) n+=!separator(*s++);
    return n;
}

static void checkLabels(HDC dc,int width,int height,const Skin *item) {
    int margin=px(width<px(190)?10:13);
    int area=width-2*margin;
    CardLines title=cardTitle(dc,item->name,width,area,TRUE);
    int characters=0;
    for(int line=0;line<2;line++){
        const wchar_t *part=title.line[line];
        characters+=compactLength(part);
        int used=labelWidth(dc,title.face,part);
        if(used>area) cardFailure("title",item,area,used);
    }
    if(characters!=compactLength(item->name))
        cardFailure("incomplete title",item,compactLength(item->name),characters);
    CardPrice price=cardPrice(dc,item,width,area,TRUE);
    int room=area-(price.topTier?0:price.badgeWidth+px(5))-(price.lozenge?px(11):0);
    wchar_t quote[96],shortened[96];
    const wchar_t *expected=wcsstr(item->access,L"排位")?L"排位奖励":
                            listPrice(item->price,shortened,ARRAYSIZE(shortened));
    int done=swprintf(quote,ARRAYSIZE(quote),L"%ls%ls",price.text.line[0],price.text.line[1]);
    if(done<0||wcscmp(quote,expected)) cardFailure("incomplete price",item,room,done);
    for(int line=0;line<2;line++){
        int needed=labelWidth(dc,price.text.face,price.text.line[line]);
        if(needed>room) cardFailure("price",item,room,needed);
    }
    int textHeight=title.line[1][0]?title.height*2:px(26);
    int upper=height-px(25)-price.text.height-textHeight-px(2);
    if(upper<px(32)) cardFailure("top badges",item,height,upper);
}

static unsigned factFields;

static void checkArtFacts(HDC dc,int width,const Skin *item) {
    ArtFact facts[ART_FACTS];
    int n=artFacts(px(width),facts);
    int last=0;
    for(int j=0;j<n;j++){
        ArtFact f=facts[j];
        int w=f.box.right-f.box.left;
        if(f.box.left<=last||f.box.right>=px(width)||labelWidth(dc,smallFont,f.name)>w)
            cardFailure("art field width",item,w,labelWidth(dc,smallFont,f.name));
        last=f.box.right;
        CardLines v=artFactValue(dc,&f,item);
        int h=v.height*(v.line[1][0]?2:1);
        if(px(53)-h/2<px(30)||px(53)+h-h/2>px(ART_INFO_HEIGHT)-px(2))
            cardFailure("art field height",item,px(46),h);
        int actual=compactLength(v.line[0])+compactLength(v.line[1]);
        int target=compactLength(item->cells[f.field]);
        if(actual!=target)
            cardFailure("art field missing text",item,target,actual);
        for(int k=0;k<2;k++) if(v.line[k][0]){
            int used=labelWidth(dc,v.face,v.line[k]);
            if(used>w) cardFailure("art field wrap",item,w,used);
        }
        factFields++;
    }
}

static void checkArtHeading(HDC dc,int width,int count,const Skin *item) {
    ArtTools bar=artTools(px(width),count);
    if(bar.back.right>=bar.textLeft||bar.textRight>bar.stepRight||
       bar.stepRight>=bar.info.left||bar.info.right>=bar.mode.left||
       bar.mode.right>=bar.minus.left||bar.plus.right>px(width))
        cardFailure("art toolbar collision",item,width,count);
    int room=bar.textRight-bar.textLeft;
    CardLines title=artHeadingTitle(dc,room,item->name);
    int characters=0;
    for(int line=0;line<2;line++){
        characters+=compactLength(title.line[line]);
        int used=labelWidth(dc,title.face,title.line[line]);
        if(used>room) cardFailure("viewer title",item,room,used);
    }
    if(characters!=compactLength(item->name))
        cardFailure("viewer title missing letters",item,compactLength(item->name),characters);
    if(title.line[1][0]){
        int y=artHeadingTop(title.height),end=y+2*title.height,meta=px(51)-px(11);
        if(y<0||end>meta) cardFailure("two-line preview heading",item,meta,end);
    }
    wchar_t text[180];
    int sub=room-px(29)-px(9);
    artDescription(dc,item,sub,text);
    if(!wcsstr(text,item->id)||labelWidth(dc,smallFont,text)>sub)
        cardFailure("preview ID",item,sub,labelWidth(dc,smallFont,text));
    if(count>1){
        swprintf(text,ARRAYSIZE(text),L"%d / %d",count,count);
        int hintRoom=px(width)-2*px(14)-max(px(116),px(width)/6)-px(16);
        int caption=labelWidth(dc,smallFont,text)+labelWidth(dc,boldFont,item->name)+px(52);
        if(caption>hintRoom)
            cardFailure("filmstrip label beside inset",item,hintRoom,caption);
        int stepW=labelWidth(dc,width>=772?boldFont:smallFont,text);
        if(stepW>bar.stepRight-bar.textRight)
            cardFailure("position indicator",item,bar.stepRight-bar.textRight,stepW);
    }
}

static void checkCompact(HDC dc,int width,const Skin *item) {
    int inset=px(2);
    RECT r={inset,inset,px(width)-inset,px(81)-inset};
    int delta[]={-px(2),px(3)};
    for(unsigned i=0;i<ARRAYSIZE(delta);i++){
        CardCaption c=cardCaption(dc,item,r,TRUE,FALSE,delta[i]);
        int area=c.label.right-c.label.left;
        if(max(c.title.widths[0],c.title.widths[1])>area)
            cardFailure("compact title",item,area,max(c.title.widths[0],c.title.widths[1]));
        if(c.inkEnd>c.label.right)
            cardFailure("compact amount",item,area,c.inkEnd-c.label.left);
        if(c.label.top<r.top||c.sub.top<c.label.bottom||
           c.sub.bottom+c.price.text.height>r.bottom)
            cardFailure("compact height",item,r.bottom-r.top,c.sub.bottom+c.price.text.height-c.label.top);
        if(c.inkEnd>r.right-px(32))
            cardFailure("compact stamp",item,r.right-px(32),c.inkEnd);
    }
}

/* Validate the crop, caption and both button corners against the actual
   packed artwork dimensions, including a gallery tile during hover. */
static unsigned framesTested,protectedPhotos,detailPhotos;
static void checkSubject(int index,int iw,int ih,SkinFrame frame) {
    RECT r=frame.sample;
    SplashPoint p=skinFocus(index);
    int x=MulDiv(iw,p.x,100),y=MulDiv(ih,p.y,100);
    if(IsRectEmpty(&r)||r.left<0||r.top<0||r.right>iw||r.bottom>ih||
       x<r.left||x>=r.right||y<r.top||y>=r.bottom)
        cardFailure("sample",skins+index,iw,r.right);
    RECT view=frame.dest;
    if(!PtInRect(&view,frame.subject))
        cardFailure("subject outside view",skins+index,view.bottom,frame.subject.y);
    int w=view.right-view.left,h=view.bottom-view.top;
    if(r.right>r.left&&r.bottom>r.top){
        int a=view.left+MulDiv(x-r.left,w,r.right-r.left);
        int b=view.top+MulDiv(y-r.top,h,r.bottom-r.top);
        int tolerance=2+h/(r.bottom-r.top);
        if(a!=frame.subject.x||abs(b-frame.subject.y)>tolerance)
            cardFailure("caption scale",skins+index,b,frame.subject.y);
    }
    framesTested++;
}

static void checkButtons(int index,POINT subject,RECT one,RECT two) {
    RECT both;
    if(IntersectRect(&both,&one,&two))
        cardFailure("overlapping indicators",skins+index,one.left,two.right);
    if(!IsRectEmpty(&one)) InflateRect(&one,px(3),px(3));
    if(!IsRectEmpty(&two)) InflateRect(&two,px(3),px(3));
    if(PtInRect(&one,subject)||PtInRect(&two,subject))
        cardFailure("covered subject",skins+index,subject.x,subject.y);
}

static void checkFrames(HDC dc,int index) {
    const Skin *skin=skins+index;
    const Splash *original=findSplash(wcstoul(skin->id,NULL,10));
    int iw=original->width,ih=original->height;
    RECT full=artFrame(iw,ih,iw,ih,50,50,framePlain,1000);
    if(full.left||full.top||full.right!=iw||full.bottom!=ih)
        cardFailure("changed original",skin,iw,full.right-full.left);
    const int covers[][3]={{250,139,57},{267,163,69},{375,185,108},{517,245,165},{1080,304,246}};
    for(unsigned c=0;c<ARRAYSIZE(covers);c++){
        int width=px(covers[c][0]),height=px(covers[c][1]),cap=px(covers[c][2]);
        SkinFrame f=coverFrame(iw,ih,width,height,cap,index);
        checkSubject(index,iw,ih,f);
        CoverCorners pins=coverCorners(width,TRUE,f.subject);
        checkButtons(index,f.subject,pins.badge,pins.zoom);
        if(f.subject.y>=cap) cardFailure("cover title",skin,cap,f.subject.y);
    }
    checkSubject(index,iw,ih,skinFrame(iw,ih,boxAt(-4,9,px(44),px(29)),index,frameRow,1000));
    checkSubject(index,iw,ih,skinFrame(iw,ih,boxAt(7,5,px(83),px(46)),index,frameStrip,1075));
    checkSubject(index,iw,ih,skinFrame(iw,ih,boxAt(0,0,px(170),px(82)),index,frameSeries,1050));
    const int moves[][2]={{151,69},{164,85},{206,145},{279,114},{412,175},{639,86}};
    for(unsigned i=0;i<ARRAYSIZE(moves);i++){
        int w=px(moves[i][0]),h=px(moves[i][1]);
        RECT r=boxAt(px(1),px(1),w,h);
        int inset=px(w<px(183)?10:13);
        int edge=r.left+inset+labelWidth(dc,smallFont,L"下一款")+px(24);
        CardLines title=cardTitle(dc,skin->name,w,w-2*inset,TRUE);
        if(max(title.widths[0],title.widths[1])>w-2*inset)
            cardFailure("detail navigation title",skin,w-2*inset,title.widths[0]);
        int caption=r.bottom-(title.line[1][0]?2*title.height:px(23))-px(6);
        if(caption<r.top+px(24)) cardFailure("direction and title",skin,h,caption);
        SkinFrame f=stepArtwork(iw,ih,r,index,i%2?1054:1000,caption,edge);
        checkSubject(index,iw,ih,f);
        if(f.subject.y>=caption-px(2)||f.subject.x<edge+px(10))
            cardFailure("obscured detail navigation subject",skin,edge,f.subject.x);
        detailPhotos++;
    }
    const int cards[][2]={{201,81},{256,81},{134,111},{140,115},{169,130},{216,154},{338,214},
                         {153,240},{311,394},{394,115},{650,158},{1250,191}};
    for(unsigned i=0;i<ARRAYSIZE(cards);i++){
        RECT box=boxAt(px(6),px(7),px(cards[i][0]),px(cards[i][1]));
        BOOL narrow=sideCaption(box.right-box.left,box.bottom-box.top);
        CardCaption c=cardCaption(dc,skin,box,narrow,cards[i][1]>95,0);
        SkinCard tile={.index=index,.image=(HBITMAP)(uintptr_t)1,.width=iw,.height=ih,.selected=TRUE};
        int tier=c.price.topTier?c.price.badgeWidth:0;
        CardCorners pins=cardCorners(box,box,&tile,narrow,TRUE,tier);
        for(int hot=0;hot<=100;hot+=50){
            RECT art=cardArtBounds(box,index,narrow);
            SkinFrame frame=skinFrame(iw,ih,art,index,narrow?frameCompact:frameCard,
                                      1000+MulDiv(55,hot,100));
            if(!narrow) reserveCaption(&frame,c.label.top);
            if(frame.dest.bottom!=box.bottom) protectedPhotos++;
            if(!narrow&&frame.subject.y>=c.label.top-px(2))
                cardFailure("card title",skin,c.label.top,frame.subject.y);
            if(narrow&&frame.subject.x<=c.inkEnd)
                cardFailure("compact art",skin,c.inkEnd,frame.subject.x);
            checkSubject(index,iw,ih,frame);
            tile.hover=hot;
            CardCorners active=cardCorners(box,box,&tile,narrow,TRUE,tier);
            if(!EqualRect(&pins.stamp,&active.stamp))
                cardFailure("moving stamp",skin,pins.stamp.left,active.stamp.left);
            checkButtons(index,frame.subject,active.stamp,active.arrow);
        }
    }
}

static unsigned guideLabels;

static void checkGuide(HDC dc) {
    const wchar_t *heroes[]={L"安妮",L"努努和威朗普",L"烈娜塔 · 戈拉斯克",L"暂无档案"};
    const int widths[]={23,35,40,47,61,70,85,100,120,140,149,174,194,221,257,265,266,312};
    const int counts[]={4,51,SKIN_COUNT,MAX_OWNED_SKINS};
    for(unsigned n=0;n<ARRAYSIZE(counts);n++){
        GalleryGrid g=galleryGrid(px(611),px(406),scale,counts[n],GALLERY_NORMAL);
        int positions[]={0,galleryMaximum(g)/3,galleryMaximum(g)};
        for(unsigned p=0;p<ARRAYSIZE(positions);p++){
            int pos=positions[p];
            GalleryRange span=galleryReadingRange(g,pos);
            for(unsigned j=0;j<ARRAYSIZE(heroes);j++) for(unsigned k=0;k<ARRAYSIZE(heroes);k++)
                for(unsigned i=0;i<ARRAYSIZE(widths);i++){
                    RECT box=boxAt(px(9),px(3),px(widths[i]),px(30));
                    RangeLabel label=rangeLabel(dc,box,g,pos,span,heroes[j],heroes[k],j==3?-1:16);
                    RECT items[]={label.face,label.name,label.number,label.rail,label.marker};
                    for(unsigned z=0;z<ARRAYSIZE(items);z++){
                        RECT r=items[z];
                        if(IsRectEmpty(&r)) continue;
                        if(r.left<box.left||r.right>box.right||r.top<box.top||r.bottom>box.bottom)
                            cardFailure("range outside header",skins,box.right,r.right);
                        if(z==4) continue;
                        RECT overlap;
                        for(unsigned t=0;t<z;t++)
                            if(IntersectRect(&overlap,&items[t],&r))
                                cardFailure("range labels overlap",skins,r.left,items[t].right);
                    }
                    if(!IsRectEmpty(&label.name)&&labelWidth(dc,smallFont,label.caption)>label.name.right-label.name.left)
                        cardFailure("truncated group",skins,box.right,label.name.right);
                    if(labelWidth(dc,smallFont,label.value)>label.number.right-label.number.left)
                        cardFailure("truncated range",skins,box.right,label.number.right);
                    if(!IsRectEmpty(&label.rail)&&
                       ((!pos&&label.marker.left!=label.rail.left)||
                        (pos==galleryMaximum(g)&&label.marker.right!=label.rail.right)))
                        cardFailure("range endpoint",skins,pos,label.marker.right);
                    guideLabels++;
                }
        }
    }
}

static unsigned factChecks;
static void checkFacts(HDC dc,int index,int width,int height) {
    RECT body=boxAt(px(8),px(133),px(width),px(height));
    GalleryFacts b=galleryFacts(dc,body,index);
    const Skin *skin=skins+index;
    int room=b.date.right-b.date.left;
    int text=labelWidth(dc,b.dateFace,b.when);
    if(wcscmp(b.when,skin->cells[FIELD_DATE])||text>room||
       cardLineHeight(dc,b.dateFace)>b.date.bottom-b.date.top||
       b.date.top<body.top||b.date.bottom+px(3)>body.bottom)
        cardFailure("release date",skin,room,text);
    if(!IsRectEmpty(&b.tag)&&(b.tag.left<=b.date.right||b.tag.right>body.right||
       labelWidth(dc,miniFont,b.limited)>b.tag.right-b.tag.left||
       cardLineHeight(dc,miniFont)>b.tag.bottom-b.tag.top))
        cardFailure("availability label",skin,width,b.tag.left);
    if(!IsRectEmpty(&b.calendar)&&(b.calendar.left<body.left||b.calendar.right>b.date.left))
        cardFailure("date icon",skin,width,b.calendar.right);
    if(height>=70){
        CardLines lines=b.method;
        int n=lines.line[1][0]?2:1;
        int last=b.access.top+n*lines.height+px(3);
        int actual=compactLength(lines.line[0])+compactLength(lines.line[1]);
        int expected=compactLength(skin->cells[FIELD_ACCESS]);
        if(actual!=expected||last>body.bottom||b.access.top<b.date.bottom-px(2)||
           b.access.left<b.basket.right||b.access.right>body.right)
            cardFailure("acquisition box",skin,expected,actual);
        for(int i=0;i<n;i++) if(lines.widths[i]>b.access.right-b.access.left)
            cardFailure("acquisition wrap",skin,b.access.right-b.access.left,lines.widths[i]);
    } else if(!IsRectEmpty(&b.access)) cardFailure("unexpected second row",skin,width,0);
    factChecks++;
}

static unsigned presentationChecks;
static void checkGalleryTravel(void) {
    BOOL old=animateControls;
    animateControls=TRUE;
    for(int level=0;level<GALLERY_LEVELS;level++) for(int count=1;count<=31;count+=3){
        GalleryGrid grid=galleryGrid(px(863),px(894),scale,count,level);
        gallery.grid=grid;
        int limit=cardTravel();
        assert(2*limit<grid.gap&&limit<grid.margin);
        for(int k=-1;k<=1;k++){
            densityFlow.direction=k;
            densityFlow.started=k?1000:0;
            densityFlow.pin.slot=count/2;
            RECT mark=densityMarkBox();
            for(int t=0;t<=250;t+=10) for(int i=0;i<count;i++){
                RECT base=galleryItemRect(i);
                base.bottom-=grid.facts;
                RECT r=base;
                unsigned entry=k?MOTION_FULL:easeOut(motionPhase(t,GALLERY_ENTER_MS));
                positionGalleryCard(i,&r,1000+t,&entry);
                assert(abs(r.left-base.left)<=limit&&abs(r.top-base.top)<=limit);
                assert(r.right-base.right==r.left-base.left&&r.bottom-base.bottom==r.top-base.top);
                if(k){
                    RECT overlap,whole=r,damage=galleryPaintBox(i);
                    whole.bottom+=grid.facts;
                    assert(!IntersectRect(&overlap,&mark,&whole));
                    assert(IntersectRect(&overlap,&damage,&whole)&&EqualRect(&overlap,&whole));
                }
                if((k&&i==densityFlow.pin.slot)||t==250) assert(EqualRect(&base,&r));
                presentationChecks++;
            }
        }
    }
    gallery.grid=(GalleryGrid){0};
    densityFlow.started=0;
    densityFlow.direction=0;
    densityFlow.pin.slot=-1;
    animateControls=old;
}

/* A placeholder may be visible while WIC works. Its key must never be
   mistaken for a completed card, even when the surrounding pixels match. */
static void checkColorSamples(HDC dc) {
    instance=GetModuleHandleW(NULL);
    SkinCard invalid={.index=-1};
    assert(!artSample(&invalid)&&!loadCardArt(NULL,&invalid));
    invalid.index=SKIN_COUNT;
    assert(!artSample(&invalid)&&!loadCardArt(NULL,&invalid));
    for(int i=0;i<SKIN_COUNT;i++){
        SkinCard tile={.index=i,.waiting=TRUE};
        const ArtSample *p=artSample(&tile);
        assert(p&&p->id==wcstoul(skins[i].id,NULL,10));
        assert(tile.width>0&&tile.height>0);
        SkinCard pending={.index=i};
        assert(loadCardArt(NULL,&pending)&&pending.sample==p);
        assert(!pending.image&&pending.sampleOpacity==255);
        assert(pending.width==tile.width&&pending.height==tile.height);
        int positions[128];
        for(int j=0;j<2;j++){
            int extent=j?tile.height:tile.width;
            int cells=j?SAMPLE_H:SAMPLE_W;
            int first=extent*i/SKIN_COUNT,span=max(1,(extent-first)/2);
            sampleAxis(first,span,extent,cells,128,positions);
            for(int n=0;n<128;n++){
                assert(positions[n]>=0&&positions[n]/256+1<cells);
                if(n) assert(positions[n]>=positions[n-1]);
            }
        }
    }
    for(int i=0;i<4;i++){
        int w=px(i&1?188:410),h=px(i&1?128:103);
        RECT area=boxAt(0,0,w,h);
        HBITMAP display=artSurface(dc,w,h),source=artSurface(dc,321,187);
        assert(display&&source);
        HGDIOBJ old=SelectObject(dc,source);
        fillColor(dc,boxAt(0,0,321,187),RGB(219,40,70));
        SelectObject(dc,display);
        int key=i*271;
        int rw=px(54),rh=px(29);
        assert(copyListArtwork(dc,key,boxAt(0,0,rw,rh)));
        assert(!findRowImage(key,rw,rh)&&!rowPixels);
        assert(!copyListArtwork(dc,SKIN_COUNT,boxAt(0,0,rw,rh)));
        /* Use a solid decoded image to distinguish missing, half-faded
           and complete button pictures. The crop is shared by all three. */
        SkinCard button={.index=key};
        assert(loadCardArt(NULL,&button));
        button.width=321;button.height=187;
        SkinFrame crop=skinFrame(321,187,boxAt(5,8,92,68),key,frameSeries,1010);
        assert(paintCardArtwork(dc,&button,crop));
        COLORREF initial=GetPixel(dc,55,38);
        assert(initial!=CLR_INVALID);
        button.image=source;
        button.sampleOpacity=128;
        assert(paintCardArtwork(dc,&button,crop));
        COLORREF halfway=GetPixel(dc,55,38);
        button.sample=NULL;
        assert(paintCardArtwork(dc,&button,crop));
        COLORREF finish=GetPixel(dc,55,38);
        assert(finish==RGB(219,40,70)&&initial!=finish);
        for(int shift=0;shift<24;shift+=8){
            int avg=(((initial>>shift)&255)+((finish>>shift)&255))/2;
            assert(abs((int)((halfway>>shift)&255)-avg)<=2);
        }
        unsigned style=posterStyle(key,FALSE);
        SkinCard tile={.index=key,.waiting=TRUE,.entry=MOTION_FULL,.showTier=TRUE};
        GalleryPoster *first=renderPoster(dc,tile,w,h,style|POSTER_SAMPLE,0);
        assert(first&&!findPoster(key,w,h,style));
        revealPoster(dc,first,area,MOTION_FULL);
        tile.waiting=FALSE;tile.image=source;
        tile.width=321;tile.height=187;
        GalleryPoster *final=renderPoster(dc,tile,w,h,style,1);
        assert(final&&first!=final&&findPoster(key,w,h,style)==final);
        revealPoster(dc,final,area,500);
        assert(findPoster(key,w,h,style|POSTER_SAMPLE)==first);
        revealPoster(dc,final,area,MOTION_FULL);
        assert(!findPoster(key,w,h,style|POSTER_SAMPLE));
        assert(findPoster(key,w,h,style)==final);
        /* On a light page a transparent first frame would wash out
           white text. The entire caption and bottom corners stay exact. */
        BITMAP buffer;
        assert(GetObjectW(display,sizeof(buffer),&buffer)&&buffer.bmBits);
        assert(final->aboveTitle>=0&&final->aboveTitle<h);
        size_t bytes=(size_t)buffer.bmWidthBytes*h;
        size_t offset=(size_t)buffer.bmWidthBytes*final->aboveTitle;
        BYTE *reference=malloc(bytes);
        assert(reference);
        GdiFlush();
        memcpy(reference,buffer.bmBits,bytes);
        for(int t=0;t<=1000;t+=250){
            fillColor(dc,area,RGB(255,255,255));
            revealPoster(dc,final,area,t);
            shadePosterEntry(dc,final,area,t);
            GdiFlush();
            assert(!memcmp(reference+offset,(BYTE*)buffer.bmBits+offset,bytes-offset));
            if(t==0&&offset) assert(memcmp(reference,buffer.bmBits,offset));
            if(t==1000) assert(!memcmp(reference,buffer.bmBits,bytes));
        }
        free(reference);
        SelectObject(dc,old);
        freeGalleryPosters();
        assert(!posters.pixels);
        DeleteObject(display);DeleteObject(source);
    }
}

int main(void) {
    SetErrorMode(SEM_NOGPFAULTERRORBOX|SEM_FAILCRITICALERRORS);
    const int dpis[]={96,120,144,168,192,240,288};
    const int widths[]={134,143,157,186,191,208,249,360};
    HDC dc=CreateCompatibleDC(NULL);
    if(!dc) return 2;
    unsigned checks=0,compact=0;
    for(unsigned d=0;d<ARRAYSIZE(dpis);d++){
        scale=dpis[d];
        if(!createUiFonts(NULL)) return 3;
        checkGuide(dc);
        checkColorSamples(dc);
        checkGalleryTravel();
        for(int j=0;j<SKIN_COUNT;j++){
            checkFrames(dc,j);
            checkFacts(dc,j,178,37);
            checkFacts(dc,j,225,74);
            checkFacts(dc,j,294,74);
            checkArtFacts(dc,610,skins+j);
            checkArtFacts(dc,786,skins+j);
            checkArtFacts(dc,1320,skins+j);
            checkArtHeading(dc,610,SKIN_COUNT,skins+j);
            checkArtHeading(dc,895,99,skins+j);
        }
        for(int j=0;j<SKIN_COUNT;j++) for(int width=201;width<=321;width+=30){
            checkCompact(dc,width,skins+j);
            compact+=2;
        }
        for(unsigned i=0;i<ARRAYSIZE(widths);i++){
            int inset=i==0?2*px(2):0;
            int width=px(widths[i])-inset;
            int height=px(max(111,widths[i]*68/100))-inset;
            for(int index=0;index<SKIN_COUNT;index++){
                checkLabels(dc,width,height,skins+index);
                checks++;
            }
        }
    }
    DeleteDC(dc);
    printf("Checked %d sample IDs, crop bounds, button dissolves and full cards\n",(int)SKIN_COUNT);
    printf("Checked %u gallery entrance and density positions\n",presentationChecks);
    printf("Checked %u original artwork information fields\n",factFields);
    printf("Checked %u gallery fact layouts\n",factChecks);
    printf("Checked %u adjacent skin illustrations\n",detailPhotos);
    printf("Checked %u gallery reading positions and header layouts\n",guideLabels);
    printf("Checked %u crops including %u caption adjustments\n",framesTested,protectedPhotos);
    printf("Checked %u compact cards and %u artwork headings\n",compact,
           (unsigned)ARRAYSIZE(dpis)*SKIN_COUNT*2);
    printf("%s %u card titles, prices and badge layouts, %u DPI levels, %d errors\n",
           errors?"FAIL":"PASS",checks,(unsigned)ARRAYSIZE(dpis),errors);
    return errors?1:0;
}
