/* Developer tool. Reduce bundled JPEGs to tiny, unlabelled BGR color
   samples. They are used while asynchronously loading cards and rows. */
#define COBJMACROS
#include <windows.h>
#include <stdlib.h>
#include <stdio.h>
#include "../art_source.h"
#include "../splash_index.h"

static BOOL sample(HBITMAP bitmap,unsigned id,ArtSample *record) {
    BITMAP b;
    if(!GetObjectW(bitmap,sizeof(b),&b)||b.bmBitsPixel!=32||!b.bmBits||
       b.bmWidth<SAMPLE_W||b.bmHeight<SAMPLE_H) return FALSE;
    record->id=id;
    for(int y=0;y<SAMPLE_H;y++) for(int x=0;x<SAMPLE_W;x++){
        int left=MulDiv(x,b.bmWidth,SAMPLE_W),right=MulDiv(x+1,b.bmWidth,SAMPLE_W);
        int top=MulDiv(y,b.bmHeight,SAMPLE_H),bottom=MulDiv(y+1,b.bmHeight,SAMPLE_H);
        unsigned n=(bottom-top)*(right-left);
        unsigned sum[3]={n/2,n/2,n/2};
        for(int v=top;v<bottom;v++){
            const BYTE *px=(const BYTE *)b.bmBits+v*b.bmWidthBytes+4*left;
            for(int u=left;u<right;u++,px+=4){
                sum[0]+=px[0];sum[1]+=px[1];sum[2]+=px[2];
            }
        }
        for(int k=0;k<3;k++) record->data[y][x][k]=(BYTE)(sum[k]/n);
    }
    return TRUE;
}

static BOOL generateSamples(FILE *src,FILE *dst) {
    for(size_t i=0;i<ARRAYSIZE(splashes);i++){
        const Splash *p=splashes+i;
        if(fseek(src,p->offset,SEEK_SET)) return FALSE;
        BYTE *data=malloc(p->length);
        if(!data) return FALSE;
        HBITMAP img=fread(data,1,p->length,src)==p->length?
            decodeArtwork(data,p->length,p->width,p->height):NULL;
        free(data);
        if(!img) return FALSE;
        ArtSample entry;
        BOOL ok=sample(img,p->id,&entry);
        DeleteObject(img);
        if(!ok||fwrite(&entry,sizeof(entry),1,dst)!=1) return FALSE;
    }
    return TRUE;
}

int main(int argc,char **argv) {
    SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
    if(argc!=2||FAILED(CoInitializeEx(NULL,COINIT_APARTMENTTHREADED))) return 2;
    FILE *src=fopen("data/skin-splashes.bin","rb");
    FILE *dst=src?fopen(argv[1],"wb"):NULL;
    BOOL ok=src&&dst&&generateSamples(src,dst);
    if(dst&&fclose(dst)) ok=FALSE;
    if(src) fclose(src);
    CoUninitialize();
    if(!ok) return 1;
    printf("Prepared %d gallery color samples (%dx%d, %u bytes each)\n",(int)ARRAYSIZE(splashes),SAMPLE_W,SAMPLE_H,(unsigned)sizeof(ArtSample));
    return 0;
}
