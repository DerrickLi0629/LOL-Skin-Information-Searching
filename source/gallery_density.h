#ifndef LOL_GALLERY_DENSITY_H
#define LOL_GALLERY_DENSITY_H

enum { DENSITY_BURST=670,DENSITY_MOVE=205,DENSITY_MARK=510 };
static struct {
    GalleryPin pin;
    POINT origin;
    uint64_t input,started;
    int direction;
    BOOL pointer;
} densityFlow;

static void cancelDensity(void) {
    if(densityFlow.started&&hGallery) InvalidateRect(hGallery,NULL,FALSE);
    densityFlow.started=densityFlow.input=0;
    densityFlow.pin.slot=-1;
}

static GalleryPin densityPin(const POINT *cursor) {
    if(densityFlow.input&&motionNow()-densityFlow.input<DENSITY_BURST&&
       densityFlow.pin.slot>=0&&densityFlow.pin.slot<resultTotal&&
       densityFlow.pointer==(cursor!=NULL)&&
       (!cursor||(abs(cursor->x-densityFlow.origin.x)<=px(5)&&
                  abs(cursor->y-densityFlow.origin.y)<=px(5)))) return densityFlow.pin;
    GalleryGrid g=gallery.grid;
    int slot=cursor?galleryAt(*cursor):gallery.active;
    GalleryPin pin=galleryPinAt(g,gallery.scroll,slot,cursor?cursor->y:-1);
    if(pin.slot<0){
        /* A key press or a wheel tick in a gutter still needs a stable
           reference. Prefer a fully visible row near the pointer. */
        int first=galleryFirst(g,gallery.scroll,0),end=galleryEnd(g,gallery.scroll,g.height);
        int best=INT_MAX;
        int x=cursor?cursor->x:g.width/2,y=cursor?cursor->y:g.height/2;
        for(int i=first;i<end;i++){
            GalleryBox b=galleryBounds(g,i,gallery.scroll);
            int distance=abs((b.left+b.right)/2-x)+abs((b.top+b.bottom)/2-y);
            if(!cursor&&(b.top<0||b.bottom>g.height)) distance+=g.height;
            if(distance<best){
                pin=galleryPinAt(g,gallery.scroll,i,-1);
                best=distance;
            }
        }
    }
    return pin;
}

/* Assign each card less than half of its gutter for motion. Adjacent
   cards can move in opposite directions without touching, and both
   corners and captions stay intact at native resolution. */
static int cardTravel(void) {
    return max(0,min(px(5),(gallery.grid.gap-1)/2));
}

static RECT densityMarkBox(void) {
    int slot=densityFlow.pin.slot;
    if(slot<0||slot>=gallery.grid.count) return (RECT){0};
    RECT r=galleryItemRect(slot);
    /* The anchored card stays still while the next row approaches it. */
    int h=max(2,px(3)),gap=gallery.grid.gap-cardTravel();
    int w=min(px(92),(r.right-r.left)/3);
    int y=r.bottom+(gap-h)/2;
    if(y+h>gallery.grid.height) y=r.top-(gap+h)/2;
    if(y<0) return (RECT){0};
    return boxAt((r.left+r.right-w)/2,y,w,h);
}

static void drawDensityMark(HDC dc,uint64_t now) {
    if(!densityFlow.started||!animateControls) return;
    RECT r=densityMarkBox();
    if(IsRectEmpty(&r)) return;
    unsigned phase=motionPhase(now-densityFlow.started,DENSITY_MARK);
    int light=100-(int)easeInOut(staggeredPhase(phase,460))/10;
    if(light<=0) return;
    int inset=mixPosition((r.right-r.left)*3/8,0,easeOut(min(MOTION_FULL,phase*2)));
    InflateRect(&r,-inset,0);
    COLORREF tone=blendColor(C_SURFACE,personalPage?collectionInk():focusInk(),light);
    rounded(dc,r,tone,tone,4);
}

static void tickDensity(uint64_t now) {
    if(!densityFlow.started) return;
    if(densityFlow.direction){
        InvalidateRect(hGallery,NULL,FALSE);
        if(now-densityFlow.started>=DENSITY_MOVE) densityFlow.direction=0;
    } else {
        RECT bounds=densityMarkBox();
        InvalidateRect(hGallery,&bounds,FALSE);
    }
    if(now-densityFlow.started>=DENSITY_MARK) densityFlow.started=0;
}

static void positionGalleryCard(int slot,RECT *bounds,uint64_t now,unsigned *entry) {
    if(!animateControls||(!densityFlow.started&&*entry==MOTION_FULL)) return;
    int limit=cardTravel();
    if(!densityFlow.started||now-densityFlow.started>=DENSITY_MOVE){
        if(*entry<MOTION_FULL) OffsetRect(bounds,0,mixPosition(limit,0,*entry));
        return;
    }
    if(slot==densityFlow.pin.slot) return;
    RECT target=galleryItemRect(densityFlow.pin.slot);
    int dx=(target.left+target.right-bounds->left-bounds->right)/2;
    int dy=(target.top+target.bottom-bounds->top-bounds->bottom)/2;
    int step=abs(dx)/max(1,bounds->right-bounds->left)+abs(dy)/max(1,bounds->bottom-bounds->top);
    unsigned phase=motionPhase(now-densityFlow.started,DENSITY_MOVE);
    unsigned t=easeOut(staggeredPhase(phase,min(315,step*55)));
    *entry=min(*entry,(unsigned)mixPosition(555,MOTION_FULL,t));
    int shift=mixPosition(limit,0,t)*densityFlow.direction;
    int distance=max(1,max(abs(dx),abs(dy)));
    OffsetRect(bounds,MulDiv(dx,shift,distance),MulDiv(dy,shift,distance));
}
#endif
