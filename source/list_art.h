#ifndef LOL_LIST_ART_H
#define LOL_LIST_ART_H

/* The list and gallery are mutually exclusive. Reuse the same bounded,
   replaceable queue for rows, with detail previews still taking priority. */
static BOOL listUsesArt(void) {
    return !galleryActive()&&!directoryOnly&&!hWorkspace&&IsWindowVisible(hList)&&
           listArtWidth(ListView_GetColumnWidth(hList,0))>0;
}

/* A tall list can show more rows than fit in the full-resolution cache.
   Retain its small finished crops independently. Neither selection nor
   the colour theme is part of the stored pixels. */
enum { ROW_IMAGE_COUNT=192,ROW_IMAGE_PIXELS=2*1024*1024 };
typedef struct {
    int skin,width,height;
    DWORD *pixels;
    uint64_t used;
} RowImage;
static RowImage rowImages[ROW_IMAGE_COUNT];
static uint64_t rowSerial;
static unsigned rowPixels;

static void dropRowImage(RowImage *image) {
    if(image->pixels){
        free(image->pixels);
        rowPixels-=(unsigned)image->width*image->height;
    }
    *image=(RowImage){0};
}

static void freeRowImages(void) {
    for(unsigned i=0;i<ARRAYSIZE(rowImages);i++) dropRowImage(rowImages+i);
    rowSerial=0;
}

static RowImage *findRowImage(int skin,int width,int height) {
    for(unsigned i=0;i<ARRAYSIZE(rowImages);i++){
        RowImage *image=rowImages+i;
        if(image->pixels&&image->skin==skin&&image->width==width&&image->height==height){
            image->used=++rowSerial;
            return image;
        }
    }
    return NULL;
}

static RowImage *oldestRowImage(BOOL allowEmpty) {
    RowImage *old=NULL;
    for(unsigned i=0;i<ARRAYSIZE(rowImages);i++){
        RowImage *item=rowImages+i;
        if(!item->pixels){
            if(allowEmpty) return item;
        } else if(!old||item->used<old->used) old=item;
    }
    return old;
}

static RowImage *cacheRowImage(Thumbnail *thumb,int w,int h) {
    if(!thumb||!thumb->bitmap||w<=0||h<=0||(uint64_t)w*h>ROW_IMAGE_PIXELS) return NULL;
    SkinFrame f=skinFrame(thumb->width,thumb->height,boxAt(0,0,w,h),thumb->skin,frameRow,1000);
    ArtRaster *r=&thumb->prepared;
    DWORD *pixels=NULL;
    unsigned count=(unsigned)w*h;
    if(r->pixels&&r->width==w&&r->height==h&&EqualRect(&r->sample,&f.sample)){
        /* Move the storage, leaving one owner even if the view changes. */
        pixels=r->pixels;
        *r=(ArtRaster){0};
    } else {
        pixels=malloc(count*sizeof(*pixels));
        BITMAP out={.bmWidth=w,.bmHeight=h,.bmWidthBytes=w*4,.bmBitsPixel=32,.bmBits=pixels};
        if(!pixels||!sampleArtCrop(out,thumb->bitmap,f.sample)){
            free(pixels);
            return NULL;
        }
    }
    while(rowPixels+count>ROW_IMAGE_PIXELS){
        RowImage *victim=oldestRowImage(FALSE);
        if(!victim){free(pixels);return NULL;}
        dropRowImage(victim);
    }
    RowImage *image=oldestRowImage(TRUE);
    dropRowImage(image);
    *image=(RowImage){thumb->skin,w,h,pixels,++rowSerial};
    rowPixels+=count;
    return image;
}

static void planListArtwork(void) {
    if(!loader.thread||!listUsesArt()) return;
    int first=max(0,catalogVisibleTop());
    int end=min(ListView_GetItemCount(hList),first+ListView_GetCountPerPage(hList)+5);
    int wanted[ROW_IMAGE_COUNT];
    unsigned count=0;
    SIZE size={listArtWidth(ListView_GetColumnWidth(hList,0)),px(29)};
    for(int i=first;i<end&&count<ARRAYSIZE(wanted);i++){
        int skin=rowValue(i);
        if(skin>=0&&skin<SKIN_COUNT&&!findRowImage(skin,size.cx,size.cy)&&
           !findThumbnail(skin)) wanted[count++]=skin;
    }
    planThumbnails(wanted,count,&size,THUMB_ROW);
}

static void refreshListArtwork(int skin) {
    if(!listUsesArt()) return;
    int first=max(0,catalogVisibleTop());
    int end=min(ListView_GetItemCount(hList),first+ListView_GetCountPerPage(hList)+5);
    for(int row=first;row<end;row++){
        if(rowValue(row)!=skin) continue;
        int w=listArtWidth(ListView_GetColumnWidth(hList,0)),h=px(29);
        if(!findRowImage(skin,w,h)) cacheRowImage(findThumbnail(skin),w,h);
        if(listWheel.active) forgetWheelThumbnail(skin);
        else ListView_RedrawItems(hList,row,row);
        break;
    }
}

static BOOL copyListArtwork(HDC dc,int skin,RECT area) {
    int w=area.right-area.left,h=area.bottom-area.top;
    RowImage *image=findRowImage(skin,w,h);
    Thumbnail *thumb=NULL;
    if(!image){
        thumb=hWorkspace?findThumbnail(skin):requestThumbnail(skin,TRUE);
        if(!thumb||!thumb->bitmap){
            /* Keep scrolling rows on the low-priority queue. Never put
               a temporary picture into the finished row cache. */
            SkinCard tile={.index=skin};
            const ArtSample *sample=artSample(&tile);
            if(!sample) return FALSE;
            SkinFrame frame=skinFrame(tile.width,tile.height,area,skin,frameRow,1000);
            return paintSample(dc,sample,&tile,frame,TRUE,0,255);
        }
        image=cacheRowImage(thumb,w,h);
    }
    if(image&&copyArtPixels(dc,area,image->pixels)) return TRUE;
    if(!thumb) thumb=findThumbnail(skin);
    return thumb&&thumb->bitmap&&skinCrop(dc,thumb->bitmap,thumb->width,thumb->height,
                                          area,skin,frameRow,1000);
}

static void drawListArtwork(HDC dc,RECT area,int skin,BOOL chosen,unsigned phase,COLORREF paper) {
    int clip=clipRounded(dc,area,9);
    if(!copyListArtwork(dc,skin,area)){
        COLORREF shade=blendColor(paper,palette->soft,64);
        fillColor(dc,area,shade);
        gleam(dc,(area.left+area.right)/2,(area.top+area.bottom)/2,px(4),px(7),
              blendColor(shade,C_MUTED,47));
    }
    if(phase<MOTION_FULL){
        int cover=MulDiv(255,MOTION_FULL-(int)phase,MOTION_FULL);
        shadeOverlay(dc,area,paper,cover,cover,FALSE);
    }
    if(clip) RestoreDC(dc,clip);
    COLORREF border=chosen?focusInk():C_LINE;
    outline(dc,area,blendColor(paper,border,MulDiv(chosen?73:82,(int)phase,MOTION_FULL)),9,1);
}
#endif
