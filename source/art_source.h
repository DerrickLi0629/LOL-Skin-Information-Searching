#ifndef LOL_ART_SOURCE_H
#define LOL_ART_SOURCE_H
#include <wincodec.h>

/* The viewer and the optional gallery color generator share the decoder
   and both binary record definitions. Neither needs a file-format plug-in. */
typedef struct { unsigned id,offset,length,width,height; } Splash;
enum { SAMPLE_W=24,SAMPLE_H=14 };
typedef struct {
    unsigned id;
    BYTE data[SAMPLE_H][SAMPLE_W][3];
} ArtSample;

_Static_assert(sizeof(ArtSample)==1012,"Check data/gallery-colors.bin record layout");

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
#endif
