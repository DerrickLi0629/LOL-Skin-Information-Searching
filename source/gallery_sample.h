#ifndef LOL_GALLERY_SAMPLES_H
#define LOL_GALLERY_SAMPLES_H

/* Manually jumping the scrollbar can replace dozens of cards between
   decodes. These 24 x 14 color samples are available synchronously, using
   the same crop and subject coordinates as the full artwork. They never
   replace original images in the cache or on the main art canvas. */
static const ArtSample *artSample(SkinCard *tile) {
    static const ArtSample *table;
    if(tile->index<0||tile->index>=SKIN_COUNT) return NULL;
    if(!table){
        DWORD length;
        BYTE *bytes=assetData(ASSET_COLORS,&length);
        if(!bytes||length!=sizeof(*table)*ARRAYSIZE(splashes)) return NULL;
        table=(const ArtSample*)bytes;
    }
    const Splash *art=findSplash(wcstoul(skins[tile->index].id,NULL,10));
    if(!art) return NULL;
    const ArtSample *result=table+(art-splashes);
    if(result->id!=art->id) return NULL;
    tile->width=art->width;tile->height=art->height;
    return result;
}


static DWORD sampleBGR(const BYTE pixel[3]) {
    return pixel[0]|(pixel[1]<<8)|(pixel[2]<<16);
}

/* Compute centers in 8.8 fixed-point coordinates. Clamp to the last
   interval so bilinear interpolation can always read the next sample. */
static void sampleAxis(int start,int length,int total,int cells,int count,int *positions) {
    int base=MulDiv(start,cells*256,total);
    int span=MulDiv(length,cells*256,total);
    for(int i=0;i<count;i++)
        positions[i]=clamp(base+((i*2+1)*span)/(count*2)-128,0,(cells-1)*256-1);
}

static BOOL paintSample(HDC dc,const ArtSample *sample,const SkinCard *tile,SkinFrame frame,
                        BOOL flat,int caption,BYTE opacity) {
    RECT box=frame.dest,src=frame.sample;
    int w=box.right-box.left,h=box.bottom-box.top;
    if(w<1||h<1||!sample||tile->width<=0||tile->height<=0||IsRectEmpty(&src)) return FALSE;
    enum { MAX_X=128,MAX_Y=92 };
    DWORD color[MAX_X*MAX_Y];
    int indices[MAX_X],rows[MAX_Y],width=min(w,MAX_X),height=min(h,MAX_Y);
    sampleAxis(src.left,src.right-src.left,tile->width,SAMPLE_W,width,indices);
    sampleAxis(src.top,src.bottom-src.top,tile->height,SAMPLE_H,height,rows);
    for(int y=0;y<height;y++){
        int position=rows[y];
        int row=position/256;
        int below=box.top+y*h/height-caption;
        int strength=flat?220:below<0?min(224,83-below*148/px(32)):
                     max(4,83-below*82/max(1,box.bottom-caption));
        DWORD ramp[SAMPLE_W];
        for(int i=0;i<SAMPLE_W;i++){
            DWORD a=sampleBGR(sample->data[row][i]),b=sampleBGR(sample->data[row+1][i]);
            DWORD v=lightMix(a,b,position&255,128);
            ramp[i]=lightMix(0x060d19,v,strength,128);
        }
        for(int x=0;x<width;x++){
            int i=indices[x]/256;
            color[y*width+x]=lightMix(ramp[i],ramp[i+1],indices[x]&255,128);
        }
    }
    if(opacity<255){
        /* Blend only the artwork. Captions, glows and silhouettes are
           drawn just once at device resolution throughout the reveal. */
        HDC layer=CreateCompatibleDC(dc);
        if(!layer) return FALSE;
        HBITMAP mask=artSurface(dc,width,height);
        HGDIOBJ old=mask?SelectObject(layer,mask):NULL;
        BLENDFUNCTION blend={AC_SRC_OVER,0,opacity,0};
        BOOL drawn=old&&copyArtPixels(layer,boxAt(0,0,width,height),color)&&
                   GdiAlphaBlend(dc,box.left,box.top,w,h,layer,0,0,width,height,blend);
        if(old) SelectObject(layer,old);
        if(mask) DeleteObject(mask);
        DeleteDC(layer);
        return drawn;
    }
    BITMAPINFO info={.bmiHeader={.biSize=sizeof(BITMAPINFOHEADER),.biWidth=width,
        .biHeight=-height,.biPlanes=1,.biBitCount=32,.biCompression=BI_RGB}};
    int mode=SetStretchBltMode(dc,COLORONCOLOR);
    int lines=StretchDIBits(dc,box.left,box.top,w,h,0,0,width,height,color,&info,DIB_RGB_COLORS,SRCCOPY);
    SetStretchBltMode(dc,mode);
    return lines>0;
}
#endif
