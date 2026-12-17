#ifndef LOL_SHELF_PRESENT_H
#define LOL_SHELF_PRESENT_H

/* The optional Direct2D surface is a non-interactive child confined to the
   card rectangle. Keep the native buttons for tab order and accessibility.
   Upload each warm sheet once; scrolling only changes two source rectangles.
   Print, reduced motion and device loss do not require a working GPU. */
typedef struct {
    HWND canvas;
    ID2D1Factory *factory;
    ID2D1HwndRenderTarget *target;
    BOOL unavailable;
} ShelfPresenter;
static ShelfPresenter presenter;

static void forgetShelfTexture(ShelfSheet *sheet) {
    if(sheet->texture) ID2D1Bitmap_Release(sheet->texture);
    sheet->texture=NULL;
}

static void hideShelfCanvas(void) {
    if(presenter.canvas&&IsWindowVisible(presenter.canvas))
        SetWindowPos(presenter.canvas,NULL,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|
                     SWP_HIDEWINDOW|SWP_NOACTIVATE|SWP_NOREDRAW);
}

static void resetShelfTarget(void) {
    hideShelfCanvas();
    forgetShelfTexture(&shelf.front);
    forgetShelfTexture(&shelf.next);
    if(presenter.target) ID2D1HwndRenderTarget_Release(presenter.target);
    presenter.target=NULL;
}

static void destroyShelfPresenter(void) {
    resetShelfTarget();
    if(presenter.factory) ID2D1Factory_Release(presenter.factory);
    if(presenter.canvas) DestroyWindow(presenter.canvas);
    presenter=(ShelfPresenter){0};
}

static LRESULT CALLBACK shelfCanvasProc(HWND h,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR sub,DWORD_PTR data) {
    (void)data;
    if(msg==WM_NCHITTEST) return HTTRANSPARENT;
    if(msg==WM_ERASEBKGND) return 1;
    if(msg==WM_PRINTCLIENT){
        if(shelf.front.dc) paintShelfSpread((HDC)wp,0,0);
        return 0;
    }
    if(msg==WM_PAINT){
        PAINTSTRUCT ps;
        BeginPaint(h,&ps);
        EndPaint(h,&ps);
        return 0;
    }
    if(msg==WM_NCDESTROY) RemoveWindowSubclass(h,shelfCanvasProc,sub);
    return DefSubclassProc(h,msg,wp,lp);
}

static D2D1_PIXEL_FORMAT shelfFormat(void) {
    return (D2D1_PIXEL_FORMAT){DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_IGNORE};
}

static void warmShelfPresenter(HWND page) {
    KillTimer(page,SHELF_WARM);
    if(presenter.unavailable||!animateControls||!shelf.front.dc||shelf.travel.active||
       !IsWindowVisible(page)||IsIconic(GetAncestor(page,GA_ROOT))) return;
    RECT r=shelf.viewport;
    int w=r.right-r.left,h=r.bottom-r.top;
    if(!presenter.canvas){
        presenter.canvas=CreateWindowExW(WS_EX_NOACTIVATE|WS_EX_TRANSPARENT,L"STATIC",L"",
            WS_CHILD|WS_DISABLED|WS_CLIPSIBLINGS,r.left,r.top,w,h,page,NULL,instance,NULL);
        if(!presenter.canvas||!SetWindowSubclass(presenter.canvas,shelfCanvasProc,1,0)){
            presenter.unavailable=TRUE;
            return;
        }
    }
    RECT previous={0};
    GetClientRect(presenter.canvas,&previous);
    if(!SetWindowPos(presenter.canvas,HWND_TOP,r.left,r.top,w,h,SWP_NOACTIVATE|SWP_NOREDRAW)){
        resetShelfTarget();
        return;
    }
    D2D1_SIZE_U size={(UINT)w,(UINT)h};
    if(presenter.target){
        if(previous.right==w&&previous.bottom==h) return;
        if(SUCCEEDED(ID2D1HwndRenderTarget_Resize(presenter.target,&size))) return;
        resetShelfTarget();
    }
    static const GUID iid={0x06152247,0x6f50,0x465a,{0x92,0x45,0x11,0x8b,0xfd,0x3b,0x60,0x07}};
    if(!presenter.factory&&FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,&iid,NULL,
                                                   (void**)&presenter.factory))){
        presenter.unavailable=TRUE;
        return;
    }
    D2D1_RENDER_TARGET_PROPERTIES props={.type=D2D1_RENDER_TARGET_TYPE_HARDWARE,
        .pixelFormat=shelfFormat(),.dpiX=96,.dpiY=96};
    D2D1_HWND_RENDER_TARGET_PROPERTIES output={presenter.canvas,size,
        D2D1_PRESENT_OPTIONS_IMMEDIATELY|D2D1_PRESENT_OPTIONS_RETAIN_CONTENTS};
    if(FAILED(ID2D1Factory_CreateHwndRenderTarget(presenter.factory,&props,&output,&presenter.target)))
        presenter.unavailable=TRUE;
}

static BOOL uploadShelfSheet(ShelfSheet *sheet) {
    if(sheet->texture) return TRUE;
    BITMAP info;
    if(!sheet->bitmap||GetObjectW(sheet->bitmap,sizeof(info),&info)!=sizeof(info)||
       info.bmBitsPixel!=32||!info.bmBits) return FALSE;
    GdiFlush();
    D2D1_BITMAP_PROPERTIES props={shelfFormat(),96,96};
    D2D1_SIZE_U size={(UINT)info.bmWidth,(UINT)info.bmHeight};
    return SUCCEEDED(ID2D1HwndRenderTarget_CreateBitmap(presenter.target,size,info.bmBits,
                                                       info.bmWidthBytes,&props,&sheet->texture));
}

static void paintShelfTexture(ID2D1Bitmap *bitmap,int x,int source,int width) {
    if(width<=0) return;
    float h=(float)(shelf.viewport.bottom-shelf.viewport.top);
    D2D1_RECT_F dest={(float)x,0,(float)(x+width),h};
    D2D1_RECT_F region={(float)source,0,(float)(source+width),h};
    ID2D1HwndRenderTarget_DrawBitmap(presenter.target,bitmap,&dest,1,
                                    D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR,&region);
}

static BOOL presentShelfTextures(HWND page) {
    if(!presenter.target) return FALSE;
    PageSlices s=shelfSlices();
    if(!uploadShelfSheet(&shelf.front)||(s.newWidth&&!uploadShelfSheet(&shelf.next))){
        resetShelfTarget();
        return FALSE;
    }
    if(!IsWindowVisible(presenter.canvas))
        SetWindowPos(presenter.canvas,HWND_TOP,0,0,0,0,SWP_NOSIZE|SWP_NOMOVE|SWP_NOACTIVATE|
                     SWP_SHOWWINDOW|SWP_NOREDRAW);
    COLORREF paper=C_PAGE;
    D2D1_COLOR_F color={GetRValue(paper)/255.f,GetGValue(paper)/255.f,GetBValue(paper)/255.f,1};
    ID2D1HwndRenderTarget_BeginDraw(presenter.target);
    ID2D1HwndRenderTarget_Clear(presenter.target,&color);
    paintShelfTexture(shelf.front.texture,s.oldX,s.oldSource,s.oldWidth);
    paintShelfTexture(shelf.next.texture,s.newX,s.newSource,s.newWidth);
    if(SUCCEEDED(ID2D1HwndRenderTarget_EndDraw(presenter.target,NULL,NULL))) return TRUE;
    resetShelfTarget();
    InvalidateRect(page,&shelf.viewport,FALSE);
    return FALSE;
}
#endif
