#ifndef LOL_ART_INSET_H
#define LOL_ART_INSET_H

/* Composite small controls against the cached image, even while the image
   is moving. Each destination pixel is presented once. The insets are never
   part of the frame reused by the next crossfade. */
typedef struct {
    HDC dc;
    HBITMAP bitmap;
    HGDIOBJ prior;
    RECT box;
    int opacity;
} ArtInset;

static HDC beginArtInset(ArtInset *in,HDC dc,HDC frame,RECT r,int opacity) {
    if(opacity<=0||IsRectEmpty(&r)) return NULL;
    int w=r.right-r.left,h=r.bottom-r.top;
    HDC layer=CreateCompatibleDC(dc);
    HBITMAP bitmap=layer?CreateCompatibleBitmap(dc,w,h):NULL;
    HGDIOBJ prior=bitmap?SelectObject(layer,bitmap):NULL;
    if(!prior||!BitBlt(layer,0,0,w,h,frame,r.left,r.top,SRCCOPY)){
        if(prior) SelectObject(layer,prior);
        if(bitmap) DeleteObject(bitmap);
        if(layer) DeleteDC(layer);
        return NULL;
    }
    *in=(ArtInset){layer,bitmap,prior,r,opacity};
    return layer;
}

static void presentArtInsets(HDC dc,HDC frame,RECT bounds,ArtInset *items,int count) {
    int saved=0;
    for(int i=0;i<count;i++){
        if(!items[i].dc) continue;
        if(!saved) saved=SaveDC(dc);
        RECT r=items[i].box;
        if(saved) ExcludeClipRect(dc,r.left,r.top,r.right,r.bottom);
    }
    BitBlt(dc,0,0,bounds.right,bounds.bottom,frame,0,0,SRCCOPY);
    if(saved) RestoreDC(dc,saved);
    for(int i=0;i<count;i++){
        ArtInset *in=&items[i];
        if(!in->dc) continue;
        RECT r=in->box;
        int w=r.right-r.left,h=r.bottom-r.top;
        if(in->opacity<100)
            GdiAlphaBlend(in->dc,0,0,w,h,frame,r.left,r.top,w,h,
                          (BLENDFUNCTION){AC_SRC_OVER,0,(BYTE)MulDiv(255,100-in->opacity,100),0});
        BitBlt(dc,r.left,r.top,w,h,in->dc,0,0,SRCCOPY);
        SelectObject(in->dc,in->prior);
        DeleteObject(in->bitmap);
        DeleteDC(in->dc);
    }
}
#endif
