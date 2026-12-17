/* Check the fixed-point preview renderer against a floating-point reference.
   Test both the full image and viewports that cut through a pixel, including
   the first and last source samples and one-, two- and three-pixel tails. */
#define UNICODE
#include <windows.h>
#include <math.h>
#include <stdio.h>
#include <assert.h>

static int clamp(int v,int a,int b) { return v<a?a:v>b?b:v; }
#include "../zoom_pixels.h"
#include "../art_geometry.h"
#include "../art_light.h"

typedef struct {
    HBITMAP handle;
    DWORD *data;
    int w,h;
} Image;

static Image surface(int w,int h) {
    BITMAPINFO info={.bmiHeader={.biSize=sizeof(BITMAPINFOHEADER),.biWidth=w,.biHeight=-h,
                       .biPlanes=1,.biBitCount=32,.biCompression=BI_RGB}};
    void *pixels=NULL;
    HBITMAP handle=CreateDIBSection(NULL,&info,DIB_RGB_COLORS,&pixels,NULL,0);
    assert(handle&&pixels);
    return (Image){handle,(DWORD*)pixels,w,h};
}

static void checkMargins(void) {
    unsigned compared=0,frames=0;
    for(int t=1;t<=256;t++) for(int n=0;n<360;n++){
        DWORD a=(n*14287u+t*78995u)&0xffffff,b=(t*285917u+n*562999u)&0xffffff;
        int bias=(n*43+109)%256;
        DWORD out=lightMix(a,b,t,bias);
        for(int i=0;i<24;i+=8){
            DWORD expected=(((a>>i)&255)*(256-t)+((b>>i)&255)*t+bias)>>8;
            assert(expected==((out>>i)&255));
        }
    }
    /* Compare vector batches and scalar tails against independent channel
       arithmetic at all four offsets of the dither. */
    DWORD ramp[259],pixels[260];
    for(int mode=0;mode<2;mode++) for(int x=0;x<4;x++) for(int y=0;y<4;y++){
        for(int width=1;width<=259;width++){
            DWORD uniform=mode?0x25c7f1u:((width+y)*37u%110)*0x01010101u;
            for(int i=0;i<width;i++)
                ramp[i]=mode?((i+width)*7u%110)*0x01010101u:(31847u*i+40673u*width)&0xffffff;
            pixels[width]=0xaffedeed;
            lightLine(pixels,width,x,y,ramp,uniform,mode);
            assert(pixels[width]==0xaffedeed);
            for(int i=0;i<width;i++){
                DWORD color=mode?uniform:ramp[i],intensity=(mode?ramp[i]:uniform)&255;
                assert(pixels[i]==lightMix(0x070b15,color,intensity,lightDither[y*4+((x+i)&3)]));
            }
        }
    }
    for(int depth=1;depth<=1700;depth++){
        unsigned previous=256;
        for(int i=0;i<depth;i++){
            unsigned t=lightStrength(i,depth);
            assert(t>=11&&t<=109&&t<=previous);
            previous=t;
        }
    }
    Image src=surface(173,107),frame=surface(157,133);
    for(int y=0;y<src.h;y++) for(int x=0;x<src.w;x++)
        src.data[y*src.w+x]=(x<74?0xe60e1c:0x0911e6)+(y<<8);
    ArtLight light={0};
    DWORD blank=0x6b125938;
    assert(!lightMargins(frame.handle,frame.handle,&light,(RECT){0,0,17,133}));
    assert(!lightMargins(frame.handle,src.handle,&light,(RECT){0,0,157,133}));
    for(int step=1;step<69;step++) for(int pass=0;pass<4;pass++){
        int pad=step/2,span=step-pad,extra=(step*11)%63;
        RECT vertical={pad,-extra,frame.w-span,frame.h+extra/2};
        RECT horizontal={-extra/2,pad,frame.w+extra,frame.h-span};
        RECT box=pass%2?vertical:horizontal;
        if(pass==2&&pad) box.bottom=frame.h;
        if(pass==3) box.left=0;
        for(int i=0;i<frame.w*frame.h;i++) frame.data[i]=blank;
        assert(lightMargins(frame.handle,src.handle,&light,box)&&light.ready);
        for(int y=0;y<frame.h;y++) for(int x=0;x<frame.w;x++){
            DWORD pixel=frame.data[y*frame.w+x];
            BOOL inside=y>=box.top&&y<box.bottom&&x>=box.left&&x<box.right;
            if(inside) assert(pixel==blank);
            else {
                assert(pixel&&!(pixel&0xff000000));
                if(x==box.left-1) assert((pixel>>16)>(pixel&255));
                if(x>=box.right) assert((pixel>>16)<(pixel&255));
            }
            compared++;
        }
        frames++;
    }
    assert(DeleteObject(src.handle)&&DeleteObject(frame.handle));
    printf("PASS %u margins and clipped views, %u pixels protected or sampled\n",frames,compared);
}

static void checkDissolve(void) {
    /* Exercise all 256 x 256 source and target intensity pairs for every
       opacity. The last three pixels take the scalar path. */
    const int width=256*256/4+3;
    Image x=surface(width,1),y=surface(width,1);
    BYTE *a=(BYTE*)x.data,*b=(BYTE*)y.data;
    for(int i=0;i<width*4;i++) b[i]=(BYTE)i;
    for(int alpha=0;alpha<=255;alpha++){
        for(int i=0;i<width*4;i++) a[i]=(BYTE)(i>>8);
        assert(dissolveArt(x.handle,y.handle,width,1,alpha));
        for(int i=0;i<width*4;i++){
            int src=(BYTE)i,dst=(BYTE)(i>>8);
            assert(a[i]==(dst*(255-alpha)+src*alpha+127)/255);
            assert(b[i]==src);
        }
    }
    assert(!dissolveArt(y.handle,y.handle,width,1,42));
    assert(!dissolveArt(x.handle,y.handle,width-1,1,127));
    assert(!dissolveArt(x.handle,y.handle,width,1,-1));
    assert(!dissolveArt(x.handle,y.handle,width,1,256));
    assert(DeleteObject(x.handle));
    assert(DeleteObject(y.handle));
    printf("PASS %d crossfade channel comparisons, both endpoints and scalar tails\n",width*4*256);
}

static double coefficient(double x) {
    x=fabs(x);
    if(x>=2.)return 0.;
    return x<1.?1.-2.5*x*x+1.5*x*x*x:2.-4.*x+2.5*x*x-.5*x*x*x;
}

static double coverage(int index,double center,double span) {
    if(span<=1.) return coefficient(index-center);
    double left=center+.5-span*.5,right=left+span;
    return max(0.,min(index+1.,right)-max((double)index,left))/span;
}

static int reference(Image src,double x,double y,int channel,double dx,double dy) {
    int sx=(int)floor(x),sy=(int)floor(y);
    double v=0.;
    for(int j=sy-1;j<=sy+2;j++) for(int i=sx-1;i<=sx+2;i++){
        int p=clamp(i,0,src.w-1)+src.w*clamp(j,0,src.h-1);
        v+=((src.data[p]>>(channel*8))&255)*coverage(i,x,dx)*coverage(j,y,dy);
    }
    return clamp((int)(v+.5),0,255);
}

static unsigned randomBits=0x67381529,comparisons,surfaces;
static int worst;
static void check(int sw,int sh,int width,int height,int w,int h,int left,int top,BOOL flat) {
    Image src=surface(sw,sh),out=surface(w,h);
    for(int i=0;i<sw*sh;i++){
        randomBits=randomBits*1664525u+1013904223u;
        src.data[i]=flat?0x0080f319:(randomBits>>8);
    }
    DWORD clear=0x55667788;
    for(int i=0;i<w*h;i++) out.data[i]=clear;
    RECT dest={left,top,left+width,top+height};
    BOOL drawn=renderArtPixels(out.handle,src.handle,dest);
    BOOL visible=left<w&&top<h&&left+width>0&&top+height>0;
    assert(drawn==(visible&&3*width>=sw&&3*height>=sh));
    for(int y=0;y<h;y++) for(int x=0;x<w;x++){
        DWORD pixel=out.data[y*w+x];
        if(!drawn||x<left||x>=dest.right||y<top||y>=dest.bottom){
            assert(pixel==clear);
            continue;
        }
        if(flat||((width==sw)&&(height==sh)))
            assert(pixel==src.data[flat?0:x-left+(y-top)*sw]);
        if(sw>=128&&x>1&&y>1&&x<w-2&&y<h-2&&((x+71*y)%181)) continue;
        double sx=(x-left+.5)*sw/width-.5,sy=(y-top+.5)*sh/height-.5;
        for(int c=0;c<3;c++){
            int expected=reference(src,sx,sy,c,(double)sw/width,(double)sh/height);
            int actual=(pixel>>(8*c))&255;
            int error=abs(actual-expected);
            worst=max(worst,error);
            assert(error<=3);
            comparisons++;
        }
    }
    assert(DeleteObject(src.handle));
    assert(DeleteObject(out.handle));
    surfaces++;
}

/* A poster uses a subrectangle of the immutable source. Include sentinel
   columns on both sides to catch any accidental use of a neighbouring face. */
static void checkReductions(void) {
    unsigned samples=0,planes=0;
    int largest=0;
    for(int width=1;width<=39;width++) for(int step=0;step<7;step++){
        int height=1+(width*11+step)%41;
        int sw=width+2*width*step/6,sh=height+2*height*((step*5)%7)/6;
        int stride=sw+7,output=width+5;
        Image src=surface(stride,sh+2),dst=surface(output,height+3);
        for(int i=0;i<src.w*src.h;i++){
            randomBits=1664525u*randomBits+1013904223u;
            src.data[i]=randomBits;
        }
        for(int i=0;i<dst.w*dst.h;i++) dst.data[i]=0xA7F19B5C;
        BITMAP source={.bmBitsPixel=32,.bmWidth=sw,.bmHeight=sh,.bmWidthBytes=stride*4,
                       .bmBits=src.data+stride+3};
        BITMAP target={.bmBitsPixel=32,.bmWidth=dst.w,.bmHeight=dst.h,.bmWidthBytes=output*4,
                       .bmBits=dst.data};
        assert(!filterArtPixels(source,source,(RECT){0,0,width,height}));
        assert(!filterArtPixels(target,source,(RECT){-width,0,0,height}));
        if(sw>3) assert(!filterArtPixels(target,source,(RECT){0,0,1,height}));
        assert(filterArtPixels(target,source,(RECT){2,1,width+2,height+1}));
        for(int v=0;v<dst.h;v++) for(int u=0;u<dst.w;u++){
            DWORD pixel=dst.data[v*output+u];
            int x=u-2,y=v-1;
            if(x<0||x>=width||y<0||y>=height){
                assert(pixel==0xA7F19B5C);
                continue;
            }
            double left=(double)x*sw/width,right=(double)(x+1)*sw/width;
            double top=(double)y*sh/height,bottom=(double)(y+1)*sh/height;
            for(int channel=0;channel<4;channel++){
                double sum=0;
                for(int j=(int)top;j<bottom;j++) for(int i=(int)left;i<right;i++){
                    double area=(min(i+1,right)-max(i,left))*(min(j+1,bottom)-max(j,top));
                    DWORD colour=src.data[(1+j)*stride+3+i];
                    sum+=((colour>>(8*channel))&255)*area;
                }
                int expected=(int)(sum/((bottom-top)*(right-left))+.5);
                int error=abs(expected-(int)((pixel>>(8*channel))&255));
                largest=max(largest,error);
                assert(error<=3);
                samples++;
            }
        }
        assert(DeleteObject(src.handle)&&DeleteObject(dst.handle));
        planes++;
    }
    printf("PASS %u cropped thumbnail reductions, %u channel samples, max error %d / 255\n",
           planes,samples,largest);
}

static void checkSmallThumbnails(void) {
    unsigned cases=0,samples=0;
    int largest=0;
    const int sizes[][4]={{768,390,139,86},{485,370,72,49},{368,308,90,68},{741,388,162,82},
                          {633,351,44,29},{9,4,1,4},{1,12,1,1},{1,1,1,1},{11,1,6,1},
                          {329,248,11,21},{28,38,28,35},{701,344,168,112},{384,196,110,75}};
    for(unsigned n=0;n<ARRAYSIZE(sizes);n++){
        int sw=sizes[n][0],sh=sizes[n][1],w=sizes[n][2],h=sizes[n][3];
        Image src=surface(sw+7,sh),dst=surface(w+5,h);
        for(int i=0;i<src.w*src.h;i++){
            randomBits=1664525u*randomBits+1013904223u;
            src.data[i]=randomBits;
        }
        for(int i=0;i<dst.w*dst.h;i++) dst.data[i]=0xbb51a772;
        BITMAP source={.bmBitsPixel=32,.bmWidth=sw,.bmHeight=sh,.bmWidthBytes=src.w*4,
                       .bmBits=src.data+3};
        BITMAP target={.bmBitsPixel=32,.bmWidth=w,.bmHeight=h,.bmWidthBytes=dst.w*4,
                       .bmBits=dst.data};
        assert(!reduceArtPixels(source,source));
        assert(reduceArtPixels(target,source));
        for(int y=0;y<h;y++) for(int x=0;x<dst.w;x++){
            DWORD pixel=dst.data[y*dst.w+x];
            if(x>=w){assert(pixel==0xbb51a772);continue;}
            double left=(double)x*sw/w,right=(double)(x+1)*sw/w;
            double top=(double)y*sh/h,bottom=(double)(y+1)*sh/h;
            for(int c=0;c<4;c++){
                double sum=0;
                for(int sy=(int)top;sy<bottom;sy++) for(int sx=(int)left;sx<right;sx++){
                    double weight=(min(sx+1,right)-max(sx,left))*(min(sy+1,bottom)-max(sy,top));
                    sum+=((src.data[sy*src.w+sx+3]>>(8*c))&255)*weight;
                }
                int ideal=(int)(sum/((bottom-top)*(right-left))+.5);
                int error=abs(ideal-(int)((pixel>>(8*c))&255));
                largest=max(largest,error);
                assert(error<=1);
                samples++;
            }
        }
        assert(DeleteObject(src.handle)&&DeleteObject(dst.handle));
        cases++;
    }
    printf("PASS %u small crops, %u area comparisons, max error %d / 255\n",cases,samples,largest);
}

static void checkInset(RECT view,RECT frame,int x,int y,BOOL first) {
    RECT inset={135,108,342,221};
    OffsetRect(&frame,x,y);
    RECT shown=artMapSight(view,frame,inset);
    assert(!IsRectEmpty(&shown));
    assert(shown.left>=inset.left&&shown.top>=inset.top);
    assert(shown.right<=inset.right&&shown.bottom<=inset.bottom);
    if(first) assert(shown.left==inset.left&&shown.top==inset.top);
    else assert(shown.right==inset.right&&shown.bottom==inset.bottom);
    int w=frame.right-frame.left,h=frame.bottom-frame.top;
    double sw=(inset.right-inset.left)*min(1.,(double)(view.right-view.left)/w);
    double sh=(inset.bottom-inset.top)*min(1.,(double)(view.bottom-view.top)/h);
    assert(fabs((shown.right-shown.left)-sw)<=.500001);
    assert(fabs((shown.bottom-shown.top)-sh)<=.500001);
}

static void checkZoomGeometry(void) {
    RECT a={0,12,4,24},b={4,0,12,24};
    RECT empty=artMapSight(a,b,a);
    assert(IsRectEmpty(&empty));
    empty=artMapSight(a,a,(RECT){0});
    assert(IsRectEmpty(&empty));
    int levels[]={1000,1250,1500,1750,2000,2500,3000,3500,4000};
    for(int n=0;n<=ART_TICKS;n++){
        int zoom=artZoomForWheel(n);
        assert(artWheelForZoom(zoom)==n);
        assert(zoom>=FIT_SCALE&&zoom<=MAX_SCALE);
        assert(artNextZoom(zoom,1)==levels[min(n/WHEEL_DELTA+1,8)]);
        assert(artNextZoom(zoom,-1)==levels[max((n+WHEEL_DELTA-1)/WHEEL_DELTA-1,0)]);
    }
    unsigned cases=0;
    for(int width=447;width<=3456;width+=59){
        for(int height=280;height<2075;height+=107){
            RECT view={0,96,width,height+96};
            int sourceH=(height&1)?390:453;
            RECT fit=artAtScale(view,768,sourceH,FIT_SCALE);
            assert(fit.left>=0&&fit.top>=view.top&&fit.bottom<=view.bottom&&fit.right<=width);
            POINT pin=artCenter(view);
            pin.x+=(fit.right-fit.left)/5;
            pin.y-=(fit.bottom-fit.top)/7;
            for(int pos=0;pos<=ART_TICKS;pos+=9){
                RECT frame=artAtScale(view,768,sourceH,artZoomForWheel(pos));
                int w=frame.right-frame.left,h=frame.bottom-frame.top;
                int x=100000,y=100000;
                constrainArt(view,frame,&x,&y);
                assert(w>width?frame.left+x==view.left:x==0);
                assert(h>height?frame.top+y==view.top:y==0);
                checkInset(view,frame,x,y,TRUE);
                x=y=-100000;
                constrainArt(view,frame,&x,&y);
                assert(w>width?frame.right+x==view.right:x==0);
                assert(h>height?frame.bottom+y==view.bottom:y==0);
                checkInset(view,frame,x,y,FALSE);
                POINT offset=alignArt(fit,frame,pin,pin);
                double fx=(double)(pin.x-fit.left)/(fit.right-fit.left);
                double fy=(double)(pin.y-fit.top)/(fit.bottom-fit.top);
                assert(fabs(pin.x-frame.left-offset.x-w*fx)<=.500001);
                assert(fabs(pin.y-frame.top-offset.y-h*fy)<=.500001);
                cases++;
            }
        }
    }
    printf("PASS %u anchored zooms, inset projections, edge clamps and all fractional wheel steps\n",cases);
}

int main(void) {
    SetErrorMode(SEM_NOGPFAULTERRORBOX|SEM_FAILCRITICALERRORS);
    checkZoomGeometry();
    checkMargins();
    checkDissolve();
    checkReductions();
    checkSmallThumbnails();
    for(int w=1;w<=32;w++){
        for(int i=1;i<=4;i++){
            int h=(w*9)%23+1;
            check(w,h,w*i,h*i,w*i+4,h*i+3,2,1,FALSE);
            check(w,h,w*i,h*i,w,h,-(i-1)*w,-(i-1)*h,FALSE);
            check(w,h,w*i+3,h*i+2,w,h,-2,-1,TRUE);
            check(w,h,w*i+3,h*i+2,w,h,-(w*i-w+1)/2,-(h*i-h+1)/2,FALSE);
        }
    }
    check(18,27,13,19,42,40,4,0,FALSE);
    check(18,27,6,9,13,7,3,-2,FALSE);
    check(18,27,24,14,19,18,-5,3,FALSE);
    check(18,27,5,11,42,40,4,0,FALSE);
    check(768,453,618,365,627,368,4,1,FALSE);
    check(18,27,51,80,17,26,-51,18,FALSE);
    check(768,390,4321,2194,1837,915,-1387,-758,FALSE);
    check(768,453,7752,4574,2461,1278,-5291,-3296,FALSE);
    check(768,392,768,392,817,533,27,70,FALSE);
    printf("PASS %u preview surfaces, %u channel comparisons, maximum error %d/255\n",
           surfaces,comparisons,worst);
    return 0;
}
