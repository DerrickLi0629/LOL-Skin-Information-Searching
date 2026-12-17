#ifndef LOL_SPLASH_VIEW_H
#define LOL_SPLASH_VIEW_H
#include "art_source.h"
#ifdef LOL_COMPACT_ART
#include "packed_splash_index.h"
#else
#include "splash_index.h"
#endif
static int coverExtra;
static const Splash *currentSplash,*decodedSplash;
static HBITMAP splashBitmap,coverSurface;
static int coverW,coverH,coverCaption;
static POINT coverSubject;
static Motion coverHover;
static BOOL coverTracking;
enum { COVER_TIMER=20 };

static const Splash *findSplash(unsigned id) {
    size_t low=0,high=ARRAYSIZE(splashes);
    while(low<high){
        size_t mid=low+(high-low)/2;
        if(splashes[mid].id<id) low=mid+1;
        else high=mid;
    }
    return low<ARRAYSIZE(splashes)&&splashes[low].id==id?&splashes[low]:NULL;
}

static HBITMAP decodeSplash(const Splash *art) {
    if(!art) return NULL;
    DWORD size;
    BYTE *data=assetData(ASSET_SPLASHES,&size);
    if(!data||art->offset>size||art->length>size-art->offset) return NULL;
#ifdef LOL_INSTALLED
    if(!validSplash((UINT)(art-splashes),data+art->offset,art->length)) return NULL;
#endif
    return decodeArtwork(data+art->offset,art->length,art->width,art->height);
}

/* A cropped cover is part of the scrollable document. Its lower caption
   sticks at the top once the rest of the cover has scrolled out of view. */
static int captionOffset(void) { return max(0,coverExtra-detailScroll); }
static int visibleCoverHeight(void) { return detailHeadingHeight+captionOffset(); }

static void freeCoverSurface(void) {
    if(coverSurface) DeleteObject(coverSurface);
    coverSurface=NULL;
    coverW=coverH=coverCaption=0;
    coverSubject=(POINT){0};
}

/* A quick selection change may arrive before the next timer tick. Carry
   over only the last displayed picture, never cached labels or ownership. */
typedef struct {
    HBITMAP picture;
    int width,height,opacity;
} CoverFade;
static CoverFade coverFade;

static void finishCoverFade(void) {
    if(coverFade.picture) DeleteObject(coverFade.picture);
    coverFade=(CoverFade){0};
}

static CoverFade takePreviousCover(HWND h,int prior) {
    CoverFade saved={0};
    if(!animateControls||prior<0||prior>=SKIN_COUNT||selected<0||prior==selected||
       detailScroll||!IsWindowVisible(h)||GetCapture()==hDivider||
       IsIconic(GetAncestor(h,GA_ROOT))) return saved;
    if(coverFade.picture){
        saved=coverFade;
        coverFade=(CoverFade){0};
        saved.opacity=0;
    } else if(coverSurface&&decodedSplash&&
              decodedSplash->id==wcstoul(skins[prior].id,NULL,10)){
        saved=(CoverFade){coverSurface,coverW,coverH,0};
        coverSurface=NULL;
        freeCoverSurface();
    }
    return saved;
}

static void measureCover(RECT bounds) {
    currentSplash=findSplash(wcstoul(skins[selected].id,NULL,10));
    if(!currentSplash){coverExtra=0;return;}
    int goal=clamp(MulDiv(bounds.right,49,100),px(164),px(382));
    int limit=max(detailHeadingHeight+px(57),MulDiv(bounds.bottom,47,100));
    int room=clamp(min(limit,goal)-detailHeadingHeight,px(57),px(328));
    if(bounds.bottom<px(230)) room=min(room,px(45));
    coverExtra=room;
}

static SkinFrame coverFrame(int iw,int ih,int width,int height,int caption,int index) {
    ArtFraming placement=frameCover;
    placement.y=clamp(MulDiv(45,caption,max(height,1)),17,33);
    SkinFrame frame=skinFrame(iw,ih,boxAt(0,0,width,height),index,placement,1000);
    reserveCaption(&frame,caption);
    return frame;
}

typedef struct { RECT badge,zoom; } CoverCorners;
static CoverCorners coverCorners(int width,BOOL owned,POINT subject) {
    int side=px(29),margin=px(13),badgeW=px(79),gap=px(8);
    int right=width-side-margin;
    int badgeX=px(15),zoomX=right;
    if(subject.y>0&&subject.y<px(59)){
        if(owned&&subject.x<badgeX+badgeW+px(18))
            badgeX=max(badgeX,right-gap-badgeW);
        else if(subject.x>right-px(17))
            zoomX=owned?badgeX+badgeW+gap:margin;
    }
    RECT badge=owned?boxAt(badgeX,px(14),badgeW,px(26)):(RECT){0};
    return (CoverCorners){badge,boxAt(zoomX,margin,side,side)};
}

static BOOL prepareCoverSurface(HDC dc,int width,int height) {
    if(!currentSplash||width<1||height<1) return FALSE;
    if(decodedSplash!=currentSplash){
        freeCoverSurface();
        if(splashBitmap) DeleteObject(splashBitmap);
        splashBitmap=decodeSplash(currentSplash);
        decodedSplash=currentSplash;
    }
    if(!splashBitmap) return FALSE;
    int caption=coverExtra+px(12);
    if(coverSurface&&coverW==width&&coverH==height&&coverCaption==caption) return TRUE;
    freeCoverSurface();
    HDC layer=CreateCompatibleDC(dc);
    if(!layer) return FALSE;
    coverSurface=artSurface(dc,width,height);
    if(coverSurface){
        HGDIOBJ old=SelectObject(layer,coverSurface);
        SkinFrame frame=coverFrame(currentSplash->width,currentSplash->height,
                                   width,height,caption,selected);
        BOOL ready=drawArtFrame(layer,splashBitmap,frame.dest,frame.sample);
        if(ready&&frame.dest.bottom<height){
            int end=frame.dest.bottom;
            COLORREF base=RGB(7,16,29);
            fillColor(layer,(RECT){0,end,width,height},base);
            shadeOverlay(layer,(RECT){0,max(0,end-px(25)),width,end},base,0,255,TRUE);
        }
        SelectObject(layer,old);
        if(ready){
            coverW=width;coverH=height;coverCaption=caption;
            coverSubject=frame.subject;
        }
        else freeCoverSurface();
    }
    DeleteDC(layer);
    return coverSurface!=NULL;
}

static void drawCoverArt(HDC dc,int width,unsigned phase) {
    int full=detailHeadingHeight+coverExtra;
    int height=visibleCoverHeight();
    RECT bounds=boxAt(0,0,width,height);
    COLORREF base=RGB(7,16,29);
    int shift=full-height;
    BOOL painted=FALSE;
    if(coverFade.picture&&(!animateControls||shift||width!=coverFade.width||height!=coverFade.height))
        finishCoverFade();
    HDC src=CreateCompatibleDC(dc);
    if(src&&prepareCoverSurface(dc,width,full)){
        HGDIOBJ old=SelectObject(src,coverSurface);
        int cropY=MulDiv(shift,2,5);
        if(old&&coverFade.picture){
            /* Settle the artwork before the last few pixels of text motion.
               Never crossfade two titles, prices, ownership marks or IDs. */
            unsigned t=easeInOut(motionPhase(phase,730));
            painted=paintDissolve(dc,src,coverFade.picture,coverSurface,width,height,
                                  &coverFade.opacity,MulDiv(255,t,MOTION_FULL));
            if(!painted) finishCoverFade();
        }
        int drift=animateControls?mixPosition(px(6),0,easeOut(phase)):0;
        if(!painted&&drift>0){
            int dx=MulDiv(drift,width,max(full,1));
            SetStretchBltMode(dc,HALFTONE);SetBrushOrgEx(dc,0,0,NULL);
            painted=StretchBlt(dc,0,0,width,height,src,dx,cropY+drift,width-2*dx,height-2*drift,SRCCOPY);
        } else if(!painted) painted=BitBlt(dc,0,0,width,height,src,0,cropY,SRCCOPY);
        SelectObject(src,old);
    }
    if(src) DeleteDC(src);
    if(!painted) gradient(dc,bounds,RGB(40,70,94),RGB(19,38,60),FALSE);
    int shadeByScroll=coverExtra?MulDiv(136,shift,coverExtra):136;
    int shadeByEntry=coverFade.picture?0:mixPosition(70,0,easeOut(phase));
    int shade=max(shadeByScroll,shadeByEntry);
    if(shade>0) shadeOverlay(dc,bounds,base,shade,shade,TRUE);
    /* Anchor the fade to the first line of the caption. A long title wraps
       upward, leaving less room for the original artwork above the text. */
    int anchor=clamp(height-detailHeadingHeight+px(12),1,height);
    RECT fade={0,max(0,anchor-px(63)),width,anchor};
    shadeOverlay(dc,fade,base,0,151,TRUE);
    fade.top=anchor;fade.bottom=height;
    shadeOverlay(dc,fade,base,151,248,TRUE);
}

static void hoverCover(HWND h,BOOL hot) {
    int target=hot?100:0;
    if(target==coverHover.to) return;
    retarget(&coverHover,target,motionNow(),animateControls?145:0);
    if(!coverHover.duration||!SetTimer(h,COVER_TIMER,MOTION_FRAME,NULL)) coverHover.duration=0;
    RECT region;GetClientRect(h,&region);
    region.bottom=visibleCoverHeight();
    InvalidateRect(h,&region,FALSE);
}

static void tickCover(HWND h) {
    if(!animateControls||selected<0||motionDone(&coverHover,motionNow())){
        KillTimer(h,COVER_TIMER);
        coverHover.duration=0;
    }
    if(selected>=0){
        RECT region;GetClientRect(h,&region);
        region.bottom=visibleCoverHeight();
        InvalidateRect(h,&region,FALSE);
    }
}
#endif
