#ifndef LOL_GALLERY_SURFACE_H
#define LOL_GALLERY_SURFACE_H

/* The source thumbnails have their own, independent lifetime. A gallery can
   scroll a few pixels at a time, so retain the final, static card (including
   its caption) at its exact device-pixel size. Never scale cached text. Only
   a hovered or pressed card needs to be re-rendered for each motion frame. */
enum { POSTER_SAMPLE=16, POSTER_LIMIT=256, POSTER_PIXELS=8*1024*1024 };
typedef struct {
    int index,width,height,dpi,aboveTitle;
    unsigned state;
    HBITMAP bitmap;
    uint64_t used,ready;
} GalleryPoster;

static struct {
    GalleryPoster items[POSTER_LIMIT];
    unsigned pixels;
    uint64_t serial;
    HDC dc;
} posters;

static void dropPoster(GalleryPoster *poster) {
    if(poster->bitmap){
        DeleteObject(poster->bitmap);
        posters.pixels-=(unsigned)poster->width*poster->height;
    }
    *poster=(GalleryPoster){0};
}

static void freeGalleryPosters(void) {
    for(unsigned i=0;i<POSTER_LIMIT;i++) dropPoster(&posters.items[i]);
    if(posters.dc) DeleteDC(posters.dc);
    posters.dc=NULL;
    posters.serial=0;
}

static unsigned posterStyle(int index,BOOL selectedCard) {
    return (darkMode?1u:0u)|(personalPage?2u:0u)|
           (skinIsOwned(index)?4u:0u)|(selectedCard?8u:0u);
}

static GalleryPoster *findPoster(int index,int w,int h,unsigned state) {
    for(unsigned i=0;i<POSTER_LIMIT;i++){
        GalleryPoster *item=posters.items+i;
        if(item->index==index&&item->bitmap&&item->width==w&&item->height==h&&
           item->dpi==scale&&item->state==state) return item;
    }
    return NULL;
}

static GalleryPoster *oldestPoster(BOOL wantEmpty) {
    GalleryPoster *candidate=NULL;
    for(unsigned i=0;i<POSTER_LIMIT;i++){
        GalleryPoster *item=posters.items+i;
        if(!item->bitmap){
            if(wantEmpty) return item;
        } else if(!candidate||item->used<candidate->used) candidate=item;
    }
    return candidate;
}

static GalleryPoster *renderPoster(HDC screen,SkinCard tile,int w,int h,unsigned state,uint64_t ready) {
    if((!tile.image&&!tile.waiting)||w<=0||h<=0||(uint64_t)w*h>POSTER_PIXELS) return NULL;
    if(!posters.dc) posters.dc=CreateCompatibleDC(screen);
    if(!posters.dc) return NULL;
    unsigned pixels=(unsigned)w*h;
    while(posters.pixels+pixels>POSTER_PIXELS){
        GalleryPoster *old=oldestPoster(FALSE);
        if(!old) return NULL;
        dropPoster(old);
    }
    GalleryPoster *target=oldestPoster(TRUE);
    if(!target) return NULL;
    dropPoster(target);
    HBITMAP bitmap=CreateCompatibleBitmap(screen,w,h);
    if(!bitmap) return NULL;
    HGDIOBJ old=SelectObject(posters.dc,bitmap);
    if(!old){DeleteObject(bitmap);return NULL;}
    RECT rect=boxAt(0,0,w,h);
    fillColor(posters.dc,rect,C_SURFACE);
    tile.entry=MOTION_FULL;
    tile.hover=tile.press=0;
    int aboveTitle=drawSkinCard(posters.dc,rect,tile);
    SelectObject(posters.dc,old);
    *target=(GalleryPoster){tile.index,w,h,scale,aboveTitle,state,bitmap,++posters.serial,ready};
    posters.pixels+=pixels;
    return target;
}

static void paintPoster(HDC dc,GalleryPoster *poster,RECT rect) {
    poster->used=++posters.serial;
    HGDIOBJ old=SelectObject(posters.dc,poster->bitmap);
    BitBlt(dc,rect.left,rect.top,poster->width,poster->height,posters.dc,0,0,SRCCOPY);
    SelectObject(posters.dc,old);
}

/* The artwork opens out of a subtle shadow in either theme. Never
   dissolve its text against the page or crop its lower corners. */
static void shadePosterEntry(HDC dc,const GalleryPoster *poster,RECT rect,unsigned entry) {
    if(entry>=MOTION_FULL||!poster->aboveTitle) return;
    int strength=8*mixPosition(11,0,entry);
    if(!strength) return;
    int saved=clipRounded(dc,rect,18);
    if(!saved) return;
    rect.bottom=rect.top+poster->aboveTitle;
    shadeOverlay(dc,rect,RGB(6,13,25),strength,0,TRUE);
    RestoreDC(dc,saved);
}

/* A sample has a separate cache key. It never satisfies a request for the
   original. Blend only equal-sized, identically labelled cards. */
static void revealPoster(HDC dc,GalleryPoster *poster,RECT rect,unsigned entry) {
    if(poster->state&POSTER_SAMPLE){paintPoster(dc,poster,rect);return;}
    GalleryPoster *prior=findPoster(poster->index,poster->width,poster->height,
                                    poster->state|POSTER_SAMPLE);
    if(!prior){paintPoster(dc,poster,rect);return;}
    if(entry==MOTION_FULL){
        dropPoster(prior);
        paintPoster(dc,poster,rect);
        return;
    }
    paintPoster(dc,prior,rect);
    HGDIOBJ old=SelectObject(posters.dc,poster->bitmap);
    poster->used=++posters.serial;
    BYTE alpha=(BYTE)mixPosition(0,255,entry);
    BOOL ok=GdiAlphaBlend(dc,rect.left,rect.top,poster->width,poster->height,
                          posters.dc,0,0,poster->width,poster->height,
                          (BLENDFUNCTION){AC_SRC_OVER,0,alpha,0});
    SelectObject(posters.dc,old);
    if(!ok) paintPoster(dc,poster,rect);
}
#endif
