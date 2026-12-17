#ifndef LOL_ZOOM_PIXELS_H
#define LOL_ZOOM_PIXELS_H
/* Resample the visible part of a top-down 32-bit BGR DIB. A cubic filter
   follows the pixel centers while panning or enlarging. Reductions up
   to 3:1 use area averaging within the same four taps.
   GDI handles other reductions, unsupported surfaces and low memory. */
#if defined(__x86_64__) || defined(_M_X64)
#include <emmintrin.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

typedef struct {
    int base;
    int weight[4];
} ArtKernel;

static inline ArtKernel artSampleKernel(int pixel,int size,int count) {
    double source=((double)pixel+.5)*count/size-.5;
    int n=source<0?-1:(int)source;
    double t=source-n,u=1.-t;
    /* Coefficients sum to 256 exactly, including at fractional positions. */
    int a=-(int)(t*u*u*128.+.5);
    int b=(int)((1.-t*t*(2.5-1.5*t))*256.+.5);
    int d=-(int)(t*t*u*128.+.5);
    return (ArtKernel){n-1,{a,b,256-a-b-d,d}};
}

/* Integrate the overlap of the destination pixel with each contributing
   source pixel. Quantize the cumulative areas to keep constant colours exact.
   The caller guarantees size < count <= 3 * size for this branch. */
static inline ArtKernel artFilterKernel(int pixel,int size,int count) {
    if(count<=size) return artSampleKernel(pixel,size,count);
    uint64_t pos=(uint64_t)pixel*count;
    int start=(int)(pos/size),rem=size-(int)(pos%size);
    int a=(rem*256+count/2)/count;
    int ab=min(256,((rem+size)*256+count/2)/count);
    int abc=min(256,((rem+2*size)*256+count/2)/count);
    return (ArtKernel){start,{a,ab-a,abc-ab,256-abc}};
}

static inline __m128i artWeights(int x,int y) {
    return _mm_set1_epi32((int)(((unsigned)y<<16)|((unsigned)x&65535)));
}

/* Signed intermediate values retain 3 fractional bits and the overshoot
   at high-contrast edges. Saturate only after the vertical pass. */
static void scaleArtRow(short *out,const DWORD *in,int w,const ArtKernel *table){
    const __m128i zero=_mm_setzero_si128();
    for(int x=0;x<w;x++){
        const ArtKernel *k=table+x;
        __m128i v=_mm_loadu_si128((const __m128i*)(in+k->base));
        __m128i p=_mm_unpacklo_epi8(v,zero);
        __m128i q=_mm_unpackhi_epi8(v,zero);
        __m128i a=_mm_madd_epi16(_mm_unpacklo_epi16(p,q),artWeights(k->weight[0],k->weight[2]));
        __m128i b=_mm_madd_epi16(_mm_unpackhi_epi16(p,q),artWeights(k->weight[1],k->weight[3]));
        __m128i sum=_mm_add_epi32(_mm_add_epi32(a,b),_mm_set1_epi32(16));
        __m128i row=_mm_srai_epi32(sum,5);
        _mm_storel_epi64((__m128i*)(out+4*x),_mm_packs_epi32(row,zero));
    }
}

static inline __m128i artBlendPair(const short *const row[4],int i,__m128i a,__m128i b){
    __m128i x0=_mm_loadu_si128((const __m128i*)(row[0]+i));
    __m128i x1=_mm_loadu_si128((const __m128i*)(row[1]+i));
    __m128i x2=_mm_loadu_si128((const __m128i*)(row[2]+i));
    __m128i x3=_mm_loadu_si128((const __m128i*)(row[3]+i));
    __m128i lo=_mm_add_epi32(_mm_madd_epi16(_mm_unpacklo_epi16(x0,x1),a),
                             _mm_madd_epi16(_mm_unpacklo_epi16(x2,x3),b));
    __m128i hi=_mm_add_epi32(_mm_madd_epi16(_mm_unpackhi_epi16(x0,x1),a),
                             _mm_madd_epi16(_mm_unpackhi_epi16(x2,x3),b));
    __m128i round=_mm_set1_epi32(1024);
    return _mm_packs_epi32(_mm_srai_epi32(_mm_add_epi32(lo,round),11),
                           _mm_srai_epi32(_mm_add_epi32(hi,round),11));
}

/* For a crossfade the two DIBs have identical extents. A rounded divide
   by 255 is exact over all possible weighted 8-bit sums, including the
   endpoints. Retain the last composite in the outgoing DIB so reversing a
   transition requires neither a readback nor a third full-size surface. */
static inline __m128i artDissolve8(__m128i out,__m128i in,__m128i a,__m128i b) {
    __m128i sum=_mm_add_epi16(_mm_mullo_epi16(out,a),_mm_mullo_epi16(in,b));
    return _mm_mulhi_epu16(_mm_add_epi16(sum,_mm_set1_epi16(128)),_mm_set1_epi16(257));
}

static BOOL dissolveArt(HBITMAP previous,HBITMAP incoming,int w,int h,int opacity) {
    BITMAP dst={0},src={0};
    if(!previous||!incoming||previous==incoming||opacity<0||opacity>255||
       w<1||h<1||w>65536||h>65536) return FALSE;
    if(!GetObjectW(previous,sizeof(dst),&dst)||!GetObjectW(incoming,sizeof(src),&src)||
       !dst.bmBits||!src.bmBits||dst.bmBitsPixel!=32||src.bmBitsPixel!=32||
       dst.bmWidth!=w||dst.bmHeight!=h||src.bmWidth!=w||src.bmHeight!=h||
       dst.bmWidthBytes!=w*4||src.bmWidthBytes!=w*4) return FALSE;
    if(!opacity) return TRUE;
    BYTE *out=dst.bmBits;
    const BYTE *in=src.bmBits;
    size_t bytes=(size_t)w*h*4;
    GdiFlush();
    if(opacity==255){memcpy(out,in,bytes);return TRUE;}
    __m128i a=_mm_set1_epi16((short)(255-opacity)),b=_mm_set1_epi16((short)opacity);
    const __m128i zero=_mm_setzero_si128();
    size_t i=0;
    for(;i+16<=bytes;i+=16){
        __m128i x=_mm_loadu_si128((const __m128i*)(out+i));
        __m128i y=_mm_loadu_si128((const __m128i*)(in+i));
        __m128i lo=artDissolve8(_mm_unpacklo_epi8(x,zero),_mm_unpacklo_epi8(y,zero),a,b);
        __m128i hi=artDissolve8(_mm_unpackhi_epi8(x,zero),_mm_unpackhi_epi8(y,zero),a,b);
        _mm_storeu_si128((__m128i*)(out+i),_mm_packus_epi16(lo,hi));
    }
    for(;i<bytes;i++)
        out[i]=(BYTE)((out[i]*(255-opacity)+in[i]*opacity+127)/255);
    return TRUE;
}

/* Small list and filmstrip images can span many source pixels per texel.
   Express edge coverage in destination-pixel units so every footprint
   has the same integer weight. This pass writes a complete, smaller DIB. */
typedef struct { int first,last,left,right; } ArtSpan;
static inline ArtSpan artSpan(int pos,int count,int size) {
    int a=pos*count,b=a+count;
    int first=a/size,last=(b-1)/size;
    return (ArtSpan){first,last,(first+1)*size-a,b-last*size};
}

static inline BOOL reduceArtPixels(BITMAP out,BITMAP src) {
    int w=out.bmWidth,h=out.bmHeight,iw=src.bmWidth,ih=src.bmHeight;
    if(!out.bmBits||!src.bmBits||out.bmBits==src.bmBits||out.bmBitsPixel!=32||
       src.bmBitsPixel!=32||w<1||h<1||iw<w||ih<h||iw>4096||ih>4096||
       out.bmWidthBytes<4*w||src.bmWidthBytes<4*iw) return FALSE;
    ArtSpan *cols=malloc(w*sizeof(*cols));
    if(!cols) return FALSE;
    for(int x=0;x<w;x++) cols[x]=artSpan(x,iw,w);
    const unsigned area=(unsigned)iw*ih;
    for(int y=0;y<h;y++){
        ArtSpan row=artSpan(y,ih,h);
        DWORD *dst=(DWORD*)((BYTE*)out.bmBits+(size_t)y*out.bmWidthBytes);
        for(int x=0;x<w;x++){
            ArtSpan col=cols[x];
            /* Two independent 32-bit sums in each register. Even with a
               4096-square input the rounded result cannot carry across. */
            uint64_t rb=0,ag=0;
            for(int sy=row.first;sy<=row.last;sy++){
                const DWORD *line=(const DWORD*)((BYTE*)src.bmBits+(size_t)sy*src.bmWidthBytes);
                int cy=sy==row.first?row.left:sy==row.last?row.right:h;
                for(int sx=col.first;sx<=col.last;sx++){
                    int cx=sx==col.first?col.left:sx==col.last?col.right:w;
                    uint64_t c=line[sx],weight=(unsigned)(cx*cy);
                    const uint64_t mask=UINT64_C(0x000000ff000000ff);
                    rb+=((c|(c<<16))&mask)*weight;
                    ag+=(((c>>8)|(c<<8))&mask)*weight;
                }
            }
            rb+=(UINT64_C(0x100000001)*(area/2));
            ag+=(UINT64_C(0x100000001)*(area/2));
            dst[x]=(uint32_t)rb/area|((uint32_t)ag/area<<8)|
                   ((uint32_t)(rb>>32)/area<<16)|((uint32_t)(ag>>32)/area<<24);
        }
    }
    free(cols);
    return TRUE;
}

static BOOL filterArtPixels(BITMAP out,BITMAP src,RECT dest) {
    if(!src.bmBits||!out.bmBits||src.bmBits==out.bmBits||src.bmBitsPixel!=32||out.bmBitsPixel!=32||
       out.bmWidth<1||out.bmWidth>65536||out.bmHeight<1||out.bmHeight>65536) return FALSE;
    int iw=src.bmWidth,ih=src.bmHeight;
    if(dest.left<-131072||dest.top<-131072||dest.right>196608||dest.bottom>196608||
       dest.left>=dest.right||dest.top>=dest.bottom) return FALSE;
    int dw=dest.right-dest.left,dh=dest.bottom-dest.top;
    if(iw<1||ih<1||dw<1||dh<1||3*dw<iw||3*dh<ih||iw>65536||ih>65536||dw>131072||dh>131072) return FALSE;
    if(src.bmWidthBytes<iw*4||out.bmWidthBytes<out.bmWidth*4) return FALSE;
    int left=max(0,dest.left),right=min(out.bmWidth,dest.right);
    int top=max(0,dest.top),bottom=min(out.bmHeight,dest.bottom);
    if(right<=left||bottom<=top) return FALSE;
    int w=right-left;
    /* Only four horizontally filtered rows are live. Padding makes the last
       vector safe even for one-pixel viewports. The last store is clipped. */
    size_t step=(size_t)((w+3)&~3)*4;
    short *ring=calloc(4*step,sizeof(*ring));
    DWORD *copy=malloc((iw+4)*sizeof(*copy));
    ArtKernel *table=malloc(w*sizeof(*table));
    if(!ring||!copy||!table){free(ring);free(copy);free(table);return FALSE;}
    for(int i=0;i<w;i++) table[i]=artFilterKernel(left-dest.left+i,dw,iw);
    int loaded[4]={-1,-1,-1,-1};
    for(int y=top;y<bottom;y++){
        ArtKernel k=artFilterKernel(y-dest.top,dh,ih);
        const short *row[4];
        for(int j=0;j<4;j++){
            int sy=clamp(k.base+j,0,ih-1),slot=sy&3;
            short *temp=ring+slot*step;
            if(loaded[slot]!=sy){
                const DWORD *p=(const DWORD*)((const BYTE*)src.bmBits+(size_t)sy*src.bmWidthBytes);
                memcpy(copy+2,p,iw*sizeof(*copy));
                copy[0]=copy[1]=p[0];
                copy[iw+2]=copy[iw+3]=p[iw-1];
                scaleArtRow(temp,copy+2,w,table);
                loaded[slot]=sy;
            }
            row[j]=temp;
        }
        DWORD *dst=(DWORD*)((BYTE*)out.bmBits+(size_t)y*out.bmWidthBytes)+left;
        __m128i a=artWeights(k.weight[0],k.weight[1]);
        __m128i b=artWeights(k.weight[2],k.weight[3]);
        for(int x=0;x<w;x+=4){
            __m128i lo=artBlendPair(row,x*4,a,b),hi=artBlendPair(row,x*4+8,a,b);
            __m128i bytes=_mm_packus_epi16(lo,hi);
            if(x+4<=w) _mm_storeu_si128((__m128i*)(dst+x),bytes);
            else memcpy(dst+x,&bytes,(w-x)*sizeof(DWORD));
        }
    }
    free(ring);free(copy);free(table);
    return TRUE;
}

static BOOL renderArtPixels(HBITMAP frame,HBITMAP input,RECT dest) {
    BITMAP src={0},out={0};
    if(!frame||!input||frame==input||!GetObjectW(input,sizeof(src),&src)||
       !GetObjectW(frame,sizeof(out),&out)) return FALSE;
    /* Complete queued GDI reads and frame background writes before the CPU
       touches either bitmap. Both surfaces are owned by the UI thread. */
    GdiFlush();
    return filterArtPixels(out,src,dest);
}
#else
static BOOL dissolveArt(HBITMAP previous,HBITMAP incoming,int w,int h,int opacity) {
    (void)previous;(void)incoming;(void)w;(void)h;(void)opacity;
    return FALSE;
}
static BOOL renderArtPixels(HBITMAP frame,HBITMAP input,RECT dest) {
    (void)frame;(void)input;(void)dest;
    return FALSE;
}
#endif
#endif
