#ifndef LOL_CHAMPION_PORTRAITS_H
#define LOL_CHAMPION_PORTRAITS_H
#include "art_source.h"

/* Data Dragon 16.23.1. Index into the 16-column, 48px portrait sheet. */
static const unsigned short portraitHeroIds[]={
    1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17,
    18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34,
    35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 48, 50, 51, 53, 54, 55,
    56, 57, 58, 59, 60, 61, 62, 63, 64, 67, 68, 69, 72, 74, 75, 76, 77,
    78, 79, 80, 81, 82, 83, 84, 85, 86, 89, 90, 91, 92, 96, 98, 99, 101,
    102, 103, 104, 105, 106, 107, 110, 111, 112, 113, 114, 115, 117, 119, 120, 121, 122,
    126, 127, 131, 133, 134, 136, 141, 142, 143, 145, 147, 150, 154, 157, 161, 163, 164,
    166, 200, 201, 202, 203, 221, 222, 223, 233, 234, 235, 236, 238, 240, 245, 246, 254,
    266, 267, 268, 350, 360, 412, 420, 421, 427, 429, 432, 497, 498, 516, 517, 518, 523,
    526, 555, 711, 777, 799, 800, 804, 805, 875, 876, 887, 888, 893, 895, 897, 901, 902,
    904, 910, 950
};
enum { PORTRAIT_SIDE=48, PORTRAIT_COLUMNS=16 };
static HBITMAP portraitsBitmap;
static HDC portraitsDC;

static int portraitIndex(const wchar_t *skinId) {
    unsigned long hero=wcstoul(skinId,NULL,10)/1000;
    size_t lo=0,hi=ARRAYSIZE(portraitHeroIds);
    while(lo<hi){
        size_t mid=lo+(hi-lo)/2;
        if(portraitHeroIds[mid]<hero) lo=mid+1;
        else hi=mid;
    }
    return lo<ARRAYSIZE(portraitHeroIds)&&portraitHeroIds[lo]==hero?(int)lo:-1;
}

static void loadPortraits(void) {
    DWORD length;
    BYTE *bytes=assetData(ASSET_PORTRAITS,&length);
    if(!length||!bytes) return;

    portraitsBitmap=decodeArtwork(bytes,length,PORTRAIT_COLUMNS*PORTRAIT_SIDE,
        ((ARRAYSIZE(portraitHeroIds)+PORTRAIT_COLUMNS-1)/PORTRAIT_COLUMNS)*PORTRAIT_SIDE);
    if(portraitsBitmap){
        portraitsDC=CreateCompatibleDC(NULL);
        if(portraitsDC) SelectObject(portraitsDC,portraitsBitmap);
    }
}
static BOOL drawPortrait(HDC dc,int index,RECT rect) {
    if(!portraitsDC||index<0||index>=(int)ARRAYSIZE(portraitHeroIds)) return FALSE;
    int saved=SaveDC(dc);
    if(!saved) return FALSE;
    int corner=px(6);
    BeginPath(dc);RoundRect(dc,rect.left,rect.top,rect.right,rect.bottom,corner,corner);
    EndPath(dc);SelectClipPath(dc,RGN_AND);
    SetStretchBltMode(dc,HALFTONE);SetBrushOrgEx(dc,0,0,NULL);
    BOOL drawn=StretchBlt(dc,rect.left,rect.top,rect.right-rect.left,rect.bottom-rect.top,
        portraitsDC,index%PORTRAIT_COLUMNS*PORTRAIT_SIDE,index/PORTRAIT_COLUMNS*PORTRAIT_SIDE,
        PORTRAIT_SIDE,PORTRAIT_SIDE,SRCCOPY);
    RestoreDC(dc,saved);
    return drawn;
}
#endif
