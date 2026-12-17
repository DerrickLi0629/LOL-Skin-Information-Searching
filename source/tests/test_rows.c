/* Run the list's real column and text layout against all catalog entries.
   Text metrics come from a memory DC, without opening application windows. */
#include <assert.h>
#define wWinMain catalogMainUnused
#include "../main.c"
#undef wWinMain

static int errors;
static unsigned twoLines,smallest;
static void problem(const char *what,int i,int available,int used) {
    if(errors++<15) printf("FAIL %s %lu dpi=%d room=%d used=%d\n",
        what,wcstoul(skins[i].id,NULL,10),scale,available,used);
}

static void checkText(HDC dc,RECT cell,int i,const wchar_t *label,BOOL price,BOOL chosen) {
    int width=cell.right-cell.left,height=cell.bottom-cell.top;
    CardLines lines=listText(dc,label,width,height,price,chosen);
    const wchar_t *next=label;
    for(unsigned k=0;k<2;k++){
        const wchar_t *part=lines.line[k];
        int used=labelWidth(dc,lines.face,part);
        if(used>width) problem(price?"price":"name",i,width,used);
        if(k) while(separator(*next)) next++;
        size_t chars=wcslen(part);
        if(wcsncmp(next,part,chars)){
            problem("different text",i,width,used);
            return;
        }
        next+=chars;
    }
    if(*next) problem("lost text",i,(int)wcslen(label),(int)(next-label));
    int total=cardLineHeight(dc,lines.face)*(lines.line[1][0]?2:1);
    if(total>height) problem("height",i,height,total);
    if(lines.line[1][0]) twoLines++;
    if(lines.face==miniFont) smallest++;
}

static unsigned checkInterruptedScroll(int height) {
    unsigned cases=0;
    for(int offset=0;offset<height;offset++){
        int painted=120*height+offset;
        for(int y=0;y<16*height;y++){
            int top=alignedListTop(painted,height,y);
            int visible=(painted+y)/height;
            if((top!=120&&top!=121)||visible!=top+y/height)
                problem("interrupted scroll",0,visible,top+y/height);
            cases++;
        }
    }
    return cases;
}

/* The list must keep small covers after the full source has left the
   decoder cache. Include the ownership transfer and a stale-size miss. */
static void checkRowImages(void) {
    enum { SOURCE_W=219,SOURCE_H=121,TEST_COUNT=ROW_IMAGE_COUNT+71 };
    const SIZE dims[]={ {54,29},{46,29},{162,87} };
    BITMAPINFO info={.bmiHeader={.biSize=sizeof(BITMAPINFOHEADER),
                     .biWidth=SOURCE_W,.biHeight=-SOURCE_H,.biPlanes=1,.biBitCount=32,.biCompression=BI_RGB}};
    for(unsigned pass=0;pass<ARRAYSIZE(dims);pass++){
        int w=dims[pass].cx,h=dims[pass].cy;
        DWORD *source=NULL;
        HBITMAP bitmap=CreateDIBSection(NULL,&info,DIB_RGB_COLORS,(void**)&source,NULL,0);
        assert(bitmap&&source);
        for(int i=0;i<TEST_COUNT;i++){
            DWORD value=0x00f82845u*(unsigned)(i+1);
            for(int p=0;p<SOURCE_W*SOURCE_H;p++) source[p]=value;
            Thumbnail image={.skin=i,.width=SOURCE_W,.height=SOURCE_H,.bitmap=bitmap};
            if(i%3==0) prepareRaster(&image,dims[pass],TRUE);
            if(i%3==1) prepareRaster(&image,(SIZE){64,43},FALSE);
            DWORD *old=image.prepared.pixels;
            RowImage *result=cacheRowImage(&image,w,h);
            assert(result&&findRowImage(i,w,h)==result&&!findRowImage(i,w-1,h));
            assert(rowPixels<=ROW_IMAGE_PIXELS);
            if(i%3==0) assert(old&&old==result->pixels&&!image.prepared.pixels);
            if(i%3==1) assert(old&&old!=result->pixels&&image.prepared.pixels==old);
            for(int p=0;p<w*h;p++) assert(result->pixels[p]==value);
            image.bitmap=NULL;
            releaseThumbnail(&image);
        }
        assert(DeleteObject(bitmap));
        int keep=min(ROW_IMAGE_COUNT,ROW_IMAGE_PIXELS/(w*h));
        assert(keep>THUMB_LIMIT);
        for(int i=0;i<TEST_COUNT;i++) assert(!!findRowImage(i,w,h)==(i>=TEST_COUNT-keep));
        assert(rowPixels==(unsigned)keep*w*h);
        freeRowImages();
        assert(!rowPixels&&!rowSerial);
    }
    printf("Checked %u row images, including precomputed crops, resizing and eviction\n",
           (unsigned)ARRAYSIZE(dims)*TEST_COUNT);
}

int main(void) {
    SetErrorMode(SEM_NOGPFAULTERRORBOX|SEM_FAILCRITICALERRORS);
    checkRowImages();
    HDC dc=CreateCompatibleDC(NULL);
    const int dpis[]={96,120,144,168,192,216,240,288};
    const int widths[]={334,335,338,355,375,398,416,417,442,498,522,534,550,588,620,690,760,980};
    unsigned combinations=0,hitTests=0;
    if(!dc) return 2;
    for(unsigned d=0;d<ARRAYSIZE(dpis);d++){
        scale=dpis[d];
        for(int extra=0;extra<=2;extra++) hitTests+=checkInterruptedScroll(px(CATALOG_ROW)+extra);
        if(!createUiFonts(NULL)) return 3;
        int hero=px(120),price=px(124);
        for(int i=0;i<SKIN_COUNT;i++){
            wchar_t buf[64];
            int h=labelWidth(dc,font,skins[i].hero)+px(26);
            int w=labelWidth(dc,font,listPrice(skins[i].price,buf,ARRAYSIZE(buf)))+px(22);
            hero=max(hero,h);
            price=max(price,w);
        }
        for(unsigned w=0;w<ARRAYSIZE(widths);w++){
            int available=px(widths[w]);
            CatalogColumns c=catalogColumns(available,hero,price);
            if(c.name+c.hero+c.tier+c.price!=available) return 4;
            RECT nameBox={0,0,c.name,px(CATALOG_ROW)-1};
            RECT priceBox={0,0,c.price,px(CATALOG_ROW)-1};
            RECT heroBox={0,0,c.hero,px(CATALOG_ROW)-1};
            catalogColumnFormat(0,&nameBox);
            catalogColumnFormat(1,&heroBox);
            catalogColumnFormat(3,&priceBox);
            nameBox=listTitleBox(nameBox,listArtWidth(c.name));
            for(int i=0;i<SKIN_COUNT;i++){
                wchar_t buf[64];
                const wchar_t *amount=listPrice(skins[i].price,buf,ARRAYSIZE(buf));
                checkText(dc,nameBox,i,skins[i].name,FALSE,FALSE);
                checkText(dc,nameBox,i,skins[i].name,FALSE,TRUE);
                checkText(dc,priceBox,i,amount,TRUE,FALSE);
                if(c.hero&&labelWidth(dc,font,skins[i].hero)>heroBox.right-heroBox.left)
                    problem("hero",i,c.hero,hero);
                combinations++;
            }
        }
    }
    DeleteDC(dc);
    printf("Checked %u pointer locations during scrolling\n",hitTests);
    printf("%s %u list layouts (%u fields), %u wrapped, %u mini, %d issues\n",
           errors?"FAIL":"PASS",combinations,combinations*3,twoLines,smallest,errors);
    return errors?1:0;
}
