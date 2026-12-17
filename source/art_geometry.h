#ifndef LOL_ART_GEOMETRY_H
#define LOL_ART_GEOMETRY_H

/* Zoom is relative to fit, independent of image resolution and monitor DPI.
   A high-resolution wheel can stop anywhere between the keyboard stops. */
enum { FIT_SCALE=1000,MAX_SCALE=4000,ART_TICKS=8*WHEEL_DELTA };

static int artZoomForWheel(int ticks) {
    ticks=clamp(ticks,0,ART_TICKS);
    int first=min(ticks,ART_TICKS/2),second=ticks-first;
    return FIT_SCALE+MulDiv(first,250,WHEEL_DELTA)+MulDiv(second,500,WHEEL_DELTA);
}

static int artWheelForZoom(int zoom) {
    zoom=clamp(zoom,FIT_SCALE,MAX_SCALE);
    return zoom<=2000?MulDiv(zoom-FIT_SCALE,WHEEL_DELTA,250):
                      ART_TICKS/2+MulDiv(zoom-2000,WHEEL_DELTA,500);
}

static int artNextZoom(int zoom,int direction) {
    int pos=artWheelForZoom(zoom);
    int start=direction>0?pos/WHEEL_DELTA:(pos+WHEEL_DELTA-1)/WHEEL_DELTA;
    return artZoomForWheel((start+direction)*WHEEL_DELTA);
}

static POINT artCenter(RECT r) {
    return (POINT){r.left+(r.right-r.left)/2,r.top+(r.bottom-r.top)/2};
}

static RECT artAtScale(RECT area,int iw,int ih,int zoom) {
    int width=area.right-area.left,height=area.bottom-area.top;
    if(width<=0||height<=0||iw<=0||ih<=0) return (RECT){0};
    int fw=max(1,min(width,MulDiv(height,iw,ih)));
    int fh=max(1,min(height,MulDiv(width,ih,iw)));
    int w=MulDiv(fw,zoom,FIT_SCALE),h=MulDiv(fh,zoom,FIT_SCALE);
    int x=area.left+(width-w)/2,y=area.top+(height-h)/2;
    return (RECT){x,y,x+w,y+h};
}

/* Odd differences permit one more pixel to the left or top. Each edge
   must be reachable, but panning must never uncover an empty strip. */
static void constrainArt(RECT area,RECT centered,int *x,int *y) {
    *x=clamp(*x,min(0,area.right-centered.right),max(0,area.left-centered.left));
    *y=clamp(*y,min(0,area.bottom-centered.bottom),max(0,area.top-centered.top));
}

/* Work from the image that was under the pointer when the gesture began.
   Reusing an already-clamped offset would introduce cumulative drift while
   zooming across the letterbox or reversing direction mid-animation. */
static POINT alignArt(RECT before,RECT centered,POINT from,POINT to) {
    int w=before.right-before.left,h=before.bottom-before.top;
    if(w<=0||h<=0) return (POINT){0};
    int dx=from.x-before.left,dy=from.y-before.top;
    int x=MulDiv(dx,centered.right-centered.left,w);
    int y=MulDiv(dy,centered.bottom-centered.top,h);
    return (POINT){to.x-centered.left-x,to.y-centered.top-y};
}

/* Project a viewport onto a small copy of the whole image. Insets in the
   main view belong to the page, not to the artwork. */
static RECT artMapSight(RECT area,RECT image,RECT map) {
    RECT shown;
    if(IsRectEmpty(&map)||!IntersectRect(&shown,&area,&image)) return (RECT){0};
    int w=image.right-image.left,h=image.bottom-image.top;
    int mw=map.right-map.left,mh=map.bottom-map.top;
    return (RECT){map.left+MulDiv(shown.left-image.left,mw,w),
                  map.top+MulDiv(shown.top-image.top,mh,h),
                  map.left+MulDiv(shown.right-image.left,mw,w),
                  map.top+MulDiv(shown.bottom-image.top,mh,h)};
}
#endif
