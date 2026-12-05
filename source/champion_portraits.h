#ifndef LOL_CHAMPION_PORTRAITS_H
#define LOL_CHAMPION_PORTRAITS_H
#include <wincodec.h>

/* Data Dragon 16.23.1. Index into the embedded 16-column, 48px portrait sheet. */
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
enum { PORTRAIT_RESOURCE=401, PORTRAIT_SIDE=48, PORTRAIT_COLUMNS=16 };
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

static HBITMAP decodeArtwork(BYTE *bytes,DWORD length,UINT expectedWidth,UINT expectedHeight) {
    HBITMAP result=NULL;
    HRESULT init=CoInitializeEx(NULL,COINIT_APARTMENTTHREADED);
    if(FAILED(init)&&init!=RPC_E_CHANGED_MODE) return NULL;
    IWICImagingFactory *factory=NULL;
    IWICStream *stream=NULL;
    IWICBitmapDecoder *decoder=NULL;
    IWICBitmapFrameDecode *frame=NULL;
    IWICFormatConverter *converter=NULL;
    HRESULT hr=CoCreateInstance(&CLSID_WICImagingFactory,NULL,CLSCTX_INPROC_SERVER,
                                &IID_IWICImagingFactory,(void**)&factory);
    if(SUCCEEDED(hr)) hr=IWICImagingFactory_CreateStream(factory,&stream);
    if(SUCCEEDED(hr)) hr=IWICStream_InitializeFromMemory(stream,bytes,length);
    if(SUCCEEDED(hr)) hr=IWICImagingFactory_CreateDecoderFromStream(factory,(IStream*)stream,NULL,
                                                                     WICDecodeMetadataCacheOnLoad,&decoder);
    if(SUCCEEDED(hr)) hr=IWICBitmapDecoder_GetFrame(decoder,0,&frame);
    if(SUCCEEDED(hr)) hr=IWICImagingFactory_CreateFormatConverter(factory,&converter);
    if(SUCCEEDED(hr)) hr=IWICFormatConverter_Initialize(converter,(IWICBitmapSource*)frame,
        &GUID_WICPixelFormat32bppBGR,WICBitmapDitherTypeNone,NULL,0,WICBitmapPaletteTypeCustom);
    UINT width=0,height=0;
    if(SUCCEEDED(hr)) hr=IWICFormatConverter_GetSize(converter,&width,&height);
    if(SUCCEEDED(hr)&&width==expectedWidth&&height==expectedHeight){
        BITMAPINFO info={.bmiHeader={.biSize=sizeof(BITMAPINFOHEADER),.biWidth=(LONG)width,
            .biHeight=-(LONG)height,.biPlanes=1,.biBitCount=32,.biCompression=BI_RGB}};
        void *pixels=NULL;
        HBITMAP bitmap=CreateDIBSection(NULL,&info,DIB_RGB_COLORS,&pixels,NULL,0);
        if(bitmap){
            if(SUCCEEDED(IWICFormatConverter_CopyPixels(converter,NULL,width*4,width*height*4,pixels))){
                result=bitmap;
            } else DeleteObject(bitmap);
        }
    }
    if(converter) IWICFormatConverter_Release(converter);
    if(frame) IWICBitmapFrameDecode_Release(frame);
    if(decoder) IWICBitmapDecoder_Release(decoder);
    if(stream) IWICStream_Release(stream);
    if(factory) IWICImagingFactory_Release(factory);
    if(SUCCEEDED(init)) CoUninitialize();
    return result;
}

static void loadPortraits(void) {
    HRSRC resource=FindResourceW(instance,MAKEINTRESOURCEW(PORTRAIT_RESOURCE),RT_RCDATA);
    if(!resource) return;
    DWORD length=SizeofResource(instance,resource);
    BYTE *bytes=(BYTE*)LockResource(LoadResource(instance,resource));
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
