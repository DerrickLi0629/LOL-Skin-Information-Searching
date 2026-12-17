#ifndef LOL_ART_LIGHT_H
#define LOL_ART_LIGHT_H
#if defined(__x86_64__) || defined(_M_X64)
#include <emmintrin.h>
#endif

/* Only the unused space around a fitted image is painted here. Sample a
   broad strip near each edge, then follow the visible part when panning.
   The full-resolution picture and the navigator never use these colours. */
enum { ART_LIGHT_STOPS=16 };
typedef struct {
    DWORD edge[4][ART_LIGHT_STOPS+1];
    BOOL ready;
} ArtLight;

/* DIB values are 0x00RRGGBB. Red and blue can be blended together without
   carrying into each other. The eight fractional bits round independently. */
static inline DWORD lightMix(DWORD a,DWORD b,unsigned t,unsigned bias) {
    unsigned s=256-t;
    DWORD rb=(a&0xff00ff)*s+(b&0xff00ff)*t+bias*65537u;
    DWORD g=(a&0xff00)*s+(b&0xff00)*t+(bias<<8);
    return ((rb>>8)&0xff00ff)|((g>>8)&0xff00);
}

/* A 4x4 ordered threshold breaks up the bands in a long dark fade. Keep
   it in window coordinates so a pan does not move the pattern. */
static const BYTE lightDither[]={8,136,40,168,200,72,232,104,56,184,24,152,248,120,216,88};

/* Horizontal bars vary in colour across a row, vertical bars in intensity.
   Replicate each intensity into all four bytes to share the blending path. */
static void lightLine(DWORD *row,int n,int x,int y,const DWORD *ramp,DWORD uniform,BOOL sides) {
    int i=0;
    const BYTE *bias=lightDither+(y&3)*4;
    const DWORD base=0x070b15;
#if defined(__x86_64__) || defined(_M_X64)
    __m128i fixed=_mm_set1_epi32((int)uniform),zero=_mm_setzero_si128();
    __m128i dark=_mm_unpacklo_epi8(_mm_set1_epi32((int)base),zero);
    __m128i floor=_mm_slli_epi16(dark,8);
    DWORD pattern[4];
    for(int j=0;j<4;j++) pattern[j]=bias[(x+j)&3]*0x01010101u;
    __m128i noise=_mm_loadu_si128((const __m128i*)pattern);
    __m128i a=_mm_add_epi16(floor,_mm_unpacklo_epi8(noise,zero));
    __m128i b=_mm_add_epi16(floor,_mm_unpackhi_epi8(noise,zero));
    for(;i+4<=n;i+=4){
        __m128i v=_mm_loadu_si128((const __m128i*)(ramp+i));
        __m128i c=sides?fixed:v,t=sides?v:fixed;
        __m128i lo=_mm_sub_epi16(_mm_unpacklo_epi8(c,zero),dark);
        __m128i hi=_mm_sub_epi16(_mm_unpackhi_epi8(c,zero),dark);
        lo=_mm_add_epi16(a,_mm_mullo_epi16(lo,_mm_unpacklo_epi8(t,zero)));
        hi=_mm_add_epi16(b,_mm_mullo_epi16(hi,_mm_unpackhi_epi8(t,zero)));
        __m128i out=_mm_packus_epi16(_mm_srli_epi16(lo,8),_mm_srli_epi16(hi,8));
        _mm_storeu_si128((__m128i*)(row+i),out);
    }
#endif
    for(;i<n;i++){
        DWORD color=sides?uniform:ramp[i],t=sides?ramp[i]:uniform;
        row[i]=lightMix(base,color,t&255,bias[(x+i)&3]);
    }
}

static void sampleArtLight(ArtLight *light,BITMAP src) {
    for(int edge=0;edge<4;edge++){
        int length=(edge<2?src.bmHeight:src.bmWidth)-1;
        int depth=(edge<2?src.bmWidth:src.bmHeight)-1;
        for(int stop=0;stop<=ART_LIGHT_STOPS;stop++){
            int r=0,g=0,b=0,total=0;
            for(int j=-6;j<=6;j++){
                int along=clamp((stop*3+j)*length/48,0,length);
                for(int i=0;i<9;i++){
                    int inset=(1+2*i)*depth/100;
                    if(edge&1) inset=depth-inset;
                    int x=edge<2?inset:along,y=edge<2?along:inset;
                    const BYTE *pixel=(const BYTE*)src.bmBits+(size_t)y*src.bmWidthBytes+x*4;
                    int weight=(7-abs(j))*(10-i);
                    r+=pixel[2]*weight;g+=pixel[1]*weight;b+=pixel[0]*weight;
                    total+=weight;
                }
            }
            /* Counter the loss of saturation from averaging. Keep bright
               margins quiet enough to frame even a white sky. */
            int gray=(3*r+6*g+b)/(10*total);
            r=clamp((7*r/total-2*gray)/5,0,255);
            g=clamp((7*g/total-2*gray)/5,0,255);
            b=clamp((7*b/total-2*gray)/5,0,255);
            light->edge[edge][stop]=(DWORD)((r<<16)|(g<<8)|b);
        }
    }
    light->ready=TRUE;
}

static DWORD edgeTone(const DWORD *colors,int offset,int size) {
    int index=clamp((int)((int64_t)offset*(ART_LIGHT_STOPS*256)/size),0,ART_LIGHT_STOPS*256-1);
    unsigned i=(unsigned)index>>8;
    return lightMix(colors[i],colors[i+1],index&255,128);
}

static unsigned lightStrength(int distance,int depth) {
    int t=256-(distance*256)/depth;
    return 11u+(unsigned)(t*t*(384-t/2)*98+8388608)/16777216u;
}

static BOOL lightMargins(HBITMAP frame,HBITMAP image,ArtLight *light,RECT draw) {
    BITMAP out,src;
    if(!frame||!image||frame==image||draw.right<=draw.left||draw.bottom<=draw.top||
       !GetObjectW(frame,sizeof(out),&out)||!out.bmBits||out.bmBitsPixel!=32||
       out.bmWidth<1||out.bmHeight<1||out.bmWidth>65536||out.bmHeight>65536||
       out.bmWidthBytes<out.bmWidth*4) return FALSE;
    int w=out.bmWidth,h=out.bmHeight;
    BOOL sides=draw.left>0||draw.right<w;
    if(sides==(draw.top>0||draw.bottom<h)||draw.right<=0||draw.left>=w||
       draw.top>=h||draw.bottom<=0) return FALSE;
    if(!light->ready&&(!GetObjectW(image,sizeof(src),&src)||!src.bmBits||src.bmBitsPixel!=32||
       src.bmWidth<1||src.bmHeight<1||src.bmWidth>65536||src.bmHeight>65536||
       src.bmWidthBytes<src.bmWidth*4)) return FALSE;
    DWORD *ramp=malloc((size_t)w*sizeof(DWORD));
    if(!ramp) return FALSE;
    GdiFlush();
    if(!light->ready) sampleArtLight(light,src);
    for(int side=0;side<2;side++){
        const DWORD *colors=light->edge[(sides?0:2)+side];
        if(sides){
            int depth=side?w-draw.right:draw.left;
            if(depth<=0) continue;
            int start=side?draw.right:0;
            for(int x=0;x<depth;x++) ramp[x]=lightStrength(side?x:depth-1-x,depth)*0x01010101u;
            for(int y=0;y<h;y++){
                DWORD color=edgeTone(colors,y-draw.top,draw.bottom-draw.top);
                DWORD *row=(DWORD*)((BYTE*)out.bmBits+(size_t)y*out.bmWidthBytes)+start;
                lightLine(row,depth,start,y,ramp,color,TRUE);
            }
        } else {
            int depth=side?h-draw.bottom:draw.top;
            if(depth<=0) continue;
            int start=side?draw.bottom:0;
            for(int x=0;x<w;x++) ramp[x]=edgeTone(colors,x-draw.left,draw.right-draw.left);
            for(int y=0;y<depth;y++){
                unsigned t=lightStrength(side?y:depth-1-y,depth);
                DWORD *row=(DWORD*)((BYTE*)out.bmBits+(size_t)(start+y)*out.bmWidthBytes);
                lightLine(row,w,0,y+start,ramp,t*0x01010101u,FALSE);
            }
        }
    }
    free(ramp);
    return TRUE;
}
#endif
