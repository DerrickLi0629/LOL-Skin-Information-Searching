#ifndef LOL_WELCOME_VIEW_H
#define LOL_WELCOME_VIEW_H

/* On first use there is no profile or collection count to show. Reuse the
   local release artwork, while keeping status text and actions native so
   keyboard navigation and the client state continue to work as usual. */
enum { WELCOME_TIMER=28, WELCOME_DURATION=390 };
static uint64_t welcomeStarted;
typedef struct { RECT art,title,text,importButton,catalogButton,status; } WelcomeLayout;

static WelcomeLayout welcomeLayout(PageLayout p) {
    int top=p.top-px(40),center=(p.left+p.end)/2;
    int w=p.end-p.left,h=p.bottom-top;
    int width=max(1,min(w-px(32),px(570)));
    int breathing=clamp((h-px(432))/7,0,px(26));
    int body=px(200)+breathing;
    int available=min(h-body-px(32),MulDiv(w-px(32),10,23));
    int picture=available<px(94)?0:min(available,px(306));
    int span=min(w-px(12),MulDiv(picture,292,100));
    int start=top+max(px(4),(h-picture-body)/2);
    int y=start+picture;
    int action=y+px(112)+breathing;
    int left=center-width/2;
    int mainWidth=px(164),otherWidth=px(106),gap=px(12);
    int x=center-(mainWidth+otherWidth+gap)/2;
    WelcomeLayout layout={
        .art=boxAt(center-span/2,start,span,picture),
        .title=boxAt(left,y+px(7),width,px(38)),
        .text=boxAt(left,y+px(53)+breathing/2,width,px(49)),
        .importButton=boxAt(x,action,mainWidth,px(40)),
        .catalogButton=boxAt(x+mainWidth+gap,action,otherWidth,px(40)),
        .status=boxAt(left,action+px(54),width,px(40))
    };
    return layout;
}

static void placeWelcome(PageLayout p,Placements *moves) {
    WelcomeLayout page=welcomeLayout(p);
    HWND controls[]={hEmptyTitle,hEmptyText,hImport,hEmptyAction,hClientStatus};
    RECT boxes[]={page.title,page.text,page.importButton,page.catalogButton,page.status};
    for(unsigned i=0;i<ARRAYSIZE(controls);i++){
        RECT r=boxes[i];
        place(moves,controls[i],r.left,r.top,r.right-r.left,r.bottom-r.top);
    }
}

static void welcomeCover(HDC dc,RECT rect,int key,BOOL front,unsigned reveal) {
    if(!reveal) return;
    const PatchSkin *skin=&patchSkins[key];
    const Splash *art=findSplash(skin->id);
    HBITMAP image=patchArtwork((unsigned)key);
    COLORREF accent=front?collectionInk():darkMode?RGB(133,170,204):RGB(84,125,161);
    COLORREF ground=RGB(7,17,31);
    int radius=front?30:24;
    RECT shadow=rect;
    InflateRect(&shadow,-px(2),-px(2));
    OffsetRect(&shadow,0,px(7));
    COLORREF cast=blendColor(C_SURFACE,RGB(2,10,19),MulDiv(reveal,darkMode?31:10,MOTION_FULL));
    rounded(dc,shadow,cast,cast,radius);
    RECT frame=rect;InflateRect(&frame,px(4),px(4));
    rounded(dc,frame,C_SURFACE,blendColor(C_SURFACE,accent,MulDiv(reveal,front?72:33,MOTION_FULL)),radius+7);
    int clip=clipRounded(dc,rect,radius);
    if(!image||!art||!artCrop(dc,image,art->width,art->height,rect,skin->x,skin->y,1000)){
        gradient(dc,rect,RGB(36,76,85),ground,TRUE);
        drawCollectionAlbum(dc,rect);
    }
    RECT bottom=rect;
    bottom.top+=MulDiv(rect.bottom-rect.top,46,100);
    shadeOverlay(dc,bottom,ground,0,front?199:221,TRUE);
    if(!front) shadeOverlay(dc,rect,ground,34,68,TRUE);
    int cover=mixPosition(250,0,reveal);
    if(cover) shadeOverlay(dc,rect,C_SURFACE,cover,cover,TRUE);
    if(clip) RestoreDC(dc,clip);
    outline(dc,rect,blendColor(C_SURFACE,accent,MulDiv(reveal,front?71:46,MOTION_FULL)),radius,1);
}

static void paintWelcome(HDC dc,PageLayout p) {
    WelcomeLayout page=welcomeLayout(p);
    RECT area=page.art;
    int h=area.bottom-area.top;
    if(h<1||!RectVisible(dc,&area)) return;
    int saved=SaveDC(dc);
    IntersectClipRect(dc,area.left,area.top,area.right,area.bottom);
    int mid=(area.left+area.right)/2;
    int center=(area.top+area.bottom)/2;
    unsigned phase=welcomeStarted&&animateControls?
        motionPhase(motionNow()-welcomeStarted,WELCOME_DURATION):MOTION_FULL;
    unsigned sides=easeOut(staggeredPhase(phase,90));
    unsigned main=easeOut(phase);
    COLORREF tint=darkMode?RGB(32,63,77):RGB(220,239,244);
    COLORREF glow=blendColor(C_SURFACE,tint,MulDiv(main,88,MOTION_FULL));
    RECT left=area,right=area;
    left.right=mid;right.left=mid;
    gradient(dc,left,C_SURFACE,glow,FALSE);
    gradient(dc,right,glow,C_SURFACE,FALSE);
    RECT top=area,low=area;
    top.bottom=center;low.top=center;
    shadeOverlay(dc,top,C_SURFACE,255,0,TRUE);
    shadeOverlay(dc,low,C_SURFACE,0,255,TRUE);
    COLORREF accent=collectionInk();
    COLORREF gold=darkMode?RGB(242,207,147):RGB(153,110,37);
    COLORREF arc=blendColor(C_SURFACE,accent,MulDiv(main,darkMode?24:25,MOTION_FULL));
    int orbit=min((area.right-area.left)/2-px(9),h*118/100);
    ringShape(dc,mid,center,orbit,h*35/100,arc,1);
    ringShape(dc,mid,center,orbit-px(9),h*32/100,blendColor(C_SURFACE,arc,50),1);
    int small=h*67/100,sideHeight=h*69/100;
    int spread=MulDiv(h,mixPosition(31,61,sides),100);
    int lowY=center-sideHeight/2+mixPosition(h/10,0,sides);
    welcomeCover(dc,boxAt(mid-spread-small/2,lowY,small,sideHeight),1,FALSE,sides);
    welcomeCover(dc,boxAt(mid+spread-small/2,lowY,small,sideHeight),3,FALSE,sides);
    int width=h*78/100,height=h*83/100;
    int y=area.top+h*6/100+mixPosition(h/8,0,main);
    welcomeCover(dc,boxAt(mid-width/2,y,width,height),0,TRUE,main);
    if(main){
        int base=y+height;
        int radius=clamp(h/13,px(11),px(22));
        int glint=max(1,MulDiv(radius*2/3,main,MOTION_FULL));
        COLORREF medal=blendColor(C_SURFACE,RGB(9,39,50),MulDiv(main,100,MOTION_FULL));
        COLORREF ink=blendColor(C_SURFACE,RGB(254,225,164),MulDiv(main,100,MOTION_FULL));
        rounded(dc,boxAt(mid-radius,base-radius,radius*2+1,radius*2+1),medal,ink,2*radius+1);
        gleam(dc,mid,base,glint,glint,ink);
        lozenge(dc,boxAt(mid-glint/5,base-glint/3,max(1,glint*2/5),max(1,glint*2/3)),medal);
    }
    unsigned shine=easeOut(staggeredPhase(phase,240));
    if(shine){
        int size=max(1,MulDiv(h/24,shine,MOTION_FULL));
        gleam(dc,mid+orbit,center,size*3/4,size,gold);
        gleam(dc,mid-orbit,center,size/2,size*3/4,accent);
        gleam(dc,mid-h*49/100,area.top+h/11,size/2,size,accent);
        gleam(dc,mid+h*62/100,area.top+h/14,size/3,size/2,gold);
        gleam(dc,mid-h*57/100,area.bottom-h/11,size/3,size/2,gold);
    }
    RestoreDC(dc,saved);
}

static void welcomeMotion(HWND window,BOOL start) {
    if(!window) return;
    BOOL active=showImportWelcome()&&!hWorkspace&&animateControls;
    if(start&&active&&SetTimer(window,WELCOME_TIMER,MOTION_FRAME,NULL))
        welcomeStarted=motionNow();
    if(!welcomeStarted) return;
    if(!active||motionNow()-welcomeStarted>=WELCOME_DURATION){
        KillTimer(window,WELCOME_TIMER);
        welcomeStarted=0;
    }
    if(showImportWelcome()){
        RECT bounds;GetClientRect(window,&bounds);
        WelcomeLayout page=welcomeLayout(pageLayout(bounds));
        InvalidateRect(window,&page.art,FALSE);
    }
}
#endif
