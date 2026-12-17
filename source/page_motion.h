#ifndef LOL_PAGE_MOTION_H
#define LOL_PAGE_MOTION_H

/* Slide the two intact cards inside their existing button. Each snapshot
   contains the picture and its own caption. There is no screen readback,
   overlay window or bitmap stretching. Only explicit page changes use it. */
enum { PAGE_TILES=24,PAGE_PIXEL_LIMIT=3*1024*1024 };
typedef struct {
    HBITMAP outgoing,incoming;
    int width,height,key;
} PageTile;
typedef struct {
    PageTile tile[PAGE_TILES];
    int direction,dpi;
    BOOL dark,personal;
} PageTurn;

static void dropPageTile(PageTile *t) {
    if(t->outgoing) DeleteObject(t->outgoing);
    if(t->incoming) DeleteObject(t->incoming);
    *t=(PageTile){0};
}

static void endPageTurn(PageTurn *turn) {
    if(!turn->direction) return;
    for(unsigned i=0;i<ARRAYSIZE(turn->tile);i++) dropPageTile(turn->tile+i);
    turn->direction=0;
}

/* Rendering the presentation that is on its way out also handles a second
   page request half way through the first one. */
static PageTurn currentPage(HWND owner,const HWND *buttons,int count,int direction,
                            void (*draw)(const DRAWITEMSTRUCT *)) {
    PageTurn page={0};
    if(!animateControls||!direction||!IsWindowVisible(owner)||IsIconic(GetAncestor(owner,GA_ROOT))||
       GetCapture()==hDivider||count<=0||count>PAGE_TILES) return page;
    HDC device=GetDC(owner);
    HDC dc=device?CreateCompatibleDC(device):NULL;
    unsigned area=0;
    for(int i=0;dc&&i<count;i++){
        HWND h=buttons[i];
        RECT r;
        if(!h||!IsWindowVisible(h)||!GetClientRect(h,&r)||IsRectEmpty(&r)) continue;
        if((uint64_t)r.right*r.bottom+area>PAGE_PIXEL_LIMIT) break;
        HBITMAP frame=CreateCompatibleBitmap(device,r.right,r.bottom);
        HGDIOBJ old=frame?SelectObject(dc,frame):NULL;
        if(!old){if(frame) DeleteObject(frame);continue;}
        DRAWITEMSTRUCT item={.CtlID=(UINT)GetDlgCtrlID(h),.CtlType=ODT_BUTTON,
                             .hwndItem=h,.hDC=dc,.rcItem=r,.itemAction=ODA_DRAWENTIRE};
        SetBkMode(dc,TRANSPARENT);
        fillColor(dc,r,C_SURFACE);
        draw(&item);
        SelectObject(dc,old);
        page.tile[i]=(PageTile){frame,NULL,r.right,r.bottom,-1};
        area+=r.right*r.bottom;
    }
    if(dc) DeleteDC(dc);
    if(device) ReleaseDC(owner,device);
    if(area){
        page.direction=direction>0?1:-1;
        page.dpi=scale;
        page.dark=darkMode;
        page.personal=personalPage;
    }
    return page;
}

typedef struct {
    int oldX,oldSource,oldWidth,newX,newSource,newWidth;
} PageSlices;

/* Keep the two source rectangles at 1:1 scale. In particular the moving
   edge must never take an adjacent column from a different skin. */
static PageSlices pageSlices(int w,int gap,unsigned progress,int direction) {
    int offset=MulDiv(w+gap,progress,MOTION_FULL);
    int out=max(0,w-offset),in=max(0,offset-gap);
    return direction>0?(PageSlices){0,w-out,out,w-in,0,in}:
                       (PageSlices){w-out,0,out,0,w-in,in};
}

static BOOL slidePageTile(PageTurn *page,int slot,int key,const DRAWITEMSTRUCT *item,
                          uint64_t start,unsigned duration,
                          void (*draw)(const DRAWITEMSTRUCT *,BOOL)) {
    if(!page->direction||!start||!animateControls||slot<0||slot>=PAGE_TILES||key<0) return FALSE;
    PageTile *tile=page->tile+slot;
    RECT r=item->rcItem;
    int w=r.right-r.left,h=r.bottom-r.top;
    if(!tile->outgoing) return FALSE;
    if(w!=tile->width||h!=tile->height||page->dpi!=scale||page->dark!=darkMode||
       page->personal!=personalPage||(tile->key!=-1&&tile->key!=key)||
       (item->itemState&ODS_SELECTED)||GetCapture()==item->hwndItem){
        dropPageTile(tile);
        return FALSE;
    }
    tile->key=key;
    uint64_t now=motionNow(),age=now>=start?now-start:0;
    if(age>=duration) return FALSE;
    int stagger=page->direction>0?slot%3:2-slot%3;
    unsigned phase=easeInOut(staggeredPhase(motionPhase(age,duration),70+stagger*33));
    /* Queue the new art immediately. At scroll speed a decode can miss
       the first frame. Do not cache a placeholder for the whole turn. */
    if(!tile->incoming&&!thumbnail(key)){
        if(age>64){dropPageTile(tile);return FALSE;}
        phase=0;
    }
    HDC dc=item->hDC,source=CreateCompatibleDC(dc);
    if(!source) return FALSE;
    if(!tile->incoming&&phase){
        HBITMAP picture=CreateCompatibleBitmap(dc,w,h);
        HGDIOBJ old=picture?SelectObject(source,picture):NULL;
        if(!old){
            if(picture) DeleteObject(picture);
            DeleteDC(source);
            return FALSE;
        }
        DRAWITEMSTRUCT next=*item;
        next.itemState&=~(ODS_FOCUS|ODS_SELECTED);
        next.hDC=source;
        next.rcItem=boxAt(0,0,w,h);
        SetBkMode(source,TRANSPARENT);
        draw(&next,TRUE);
        SelectObject(source,old);
        tile->incoming=picture;
    }
    int gap=clamp(w/24,px(6),px(12));
    PageSlices s=pageSlices(w,gap,phase,page->direction);
    BOOL ok=TRUE;
    fillColor(dc,r,C_SURFACE);
    if(s.oldWidth){
        HGDIOBJ old=SelectObject(source,tile->outgoing);
        ok=old&&BitBlt(dc,r.left+s.oldX,r.top,s.oldWidth,h,source,s.oldSource,0,SRCCOPY);
        if(old) SelectObject(source,old);
    }
    if(ok&&s.newWidth){
        HGDIOBJ old=SelectObject(source,tile->incoming);
        ok=old&&BitBlt(dc,r.left+s.newX,r.top,s.newWidth,h,source,s.newSource,0,SRCCOPY);
        if(old) SelectObject(source,old);
    }
    DeleteDC(source);
    if(!ok) dropPageTile(tile);
    else if((item->itemState&ODS_FOCUS)&&!(item->itemState&ODS_NOFOCUSRECT))
        focusOutline(dc,r,focusInk(),4);
    return ok;
}
#endif
