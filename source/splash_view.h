#ifndef LOL_SPLASH_VIEW_H
#define LOL_SPLASH_VIEW_H
typedef struct { unsigned id,offset,length,width,height; } Splash;
#include "splash_index.h"
static RECT splashLabel,splashImage;
static int splashNoteEnd;
static const Splash *currentSplash,*decodedSplash;
static HBITMAP splashBitmap;

static const Splash *findSplash(unsigned id) {
    size_t low=0,high=ARRAYSIZE(splashes);
    while(low<high){
        size_t mid=low+(high-low)/2;
        if(splashes[mid].id<id) low=mid+1;
        else high=mid;
    }
    return low<ARRAYSIZE(splashes)&&splashes[low].id==id?&splashes[low]:NULL;
}

static int measureSplash(int left,int right,int noteEnd) {
    currentSplash=findSplash(wcstoul(skins[selected].id,NULL,10));
    splashNoteEnd=noteEnd;
    splashLabel=(RECT){left,noteEnd+px(14),right,noteEnd+px(36)};
    if(!currentSplash) return splashLabel.bottom+px(14);
    int width=max(1,right-left),height=MulDiv(width,currentSplash->height,currentSplash->width);
    splashImage=(RECT){left,splashLabel.bottom+px(3),right,splashLabel.bottom+px(3)+height};
    return splashImage.bottom+px(18);
}

static void drawSplash(HDC dc,int visibleBottom) {
    if(splashLabel.top>=visibleBottom) return;
    SelectObject(dc,smallFont);
    SetTextColor(dc,C_MUTED);
    DrawTextW(dc,currentSplash?L"皮肤原画":L"暂无皮肤原画",-1,&splashLabel,DT_SINGLELINE|DT_VCENTER);
    if(!currentSplash||splashImage.top>=visibleBottom||splashImage.bottom<=detailScroll) return;
    if(decodedSplash!=currentSplash){
        if(splashBitmap) DeleteObject(splashBitmap);
        splashBitmap=NULL;
        decodedSplash=currentSplash;
        HRSRC resource=FindResourceW(instance,MAKEINTRESOURCEW(402),RT_RCDATA);
        if(resource){
            DWORD size=SizeofResource(instance,resource);
            BYTE *data=(BYTE*)LockResource(LoadResource(instance,resource));
            if(data&&currentSplash->offset<=size&&currentSplash->length<=size-currentSplash->offset)
                splashBitmap=decodeArtwork(data+currentSplash->offset,currentSplash->length,
                                           currentSplash->width,currentSplash->height);
        }
    }
    if(!splashBitmap){
        DrawTextW(dc,L"原画暂时无法显示",-1,&splashImage,DT_SINGLELINE|DT_CENTER|DT_VCENTER);
        return;
    }
    HDC source=CreateCompatibleDC(dc);
    if(source){
        HGDIOBJ old=SelectObject(source,splashBitmap);
        SetStretchBltMode(dc,HALFTONE);
        SetBrushOrgEx(dc,0,0,NULL);
        StretchBlt(dc,splashImage.left,splashImage.top,splashImage.right-splashImage.left,
                   splashImage.bottom-splashImage.top,source,0,0,currentSplash->width,currentSplash->height,SRCCOPY);
        SelectObject(source,old);
        DeleteDC(source);
    }
}
#endif
