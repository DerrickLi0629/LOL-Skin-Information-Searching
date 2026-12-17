#ifndef LOL_LIST_SCROLL_H
#define LOL_LIST_SCROLL_H

/* Keep the native control responsible for wheel settings, fractional ticks,
   scrollbar position and accessibility. Only the paint between two native
   destinations is animated. Keyboard and direct manipulation remain instant. */
enum { LIST_WHEEL_TIMER=29,LIST_WHEEL_MS=145 };
static struct {
    Motion path;
    BOOL active,forwarding;
    int position,painted,header,height;
} listWheel;

/* A transient ring of visible rows. The native list is still authoritative.
   Only the new edge is rasterized as the viewport moves. A large window or
   failed allocation simply uses direct drawing. */
typedef struct {
    HDC dc;
    HBITMAP image;
    HGDIOBJ saved;
    int slots,width,height;
    struct { int key,value; } row[96];
} WheelRows;
static WheelRows wheelRows;

static void releaseWheelRows(void) {
    if(wheelRows.saved) SelectObject(wheelRows.dc,wheelRows.saved);
    if(wheelRows.image) DeleteObject(wheelRows.image);
    if(wheelRows.dc) DeleteDC(wheelRows.dc);
    wheelRows=(WheelRows){0};
}

static BOOL prepareWheelRows(HDC target,int width,int height,int page) {
    if(!listWheel.active||width<=0||height<=0||page<=0) return FALSE;
    int slots=page/height+3;
    if(wheelRows.saved&&wheelRows.slots==slots&&wheelRows.width==width&&wheelRows.height==height)
        return TRUE;
    releaseWheelRows();
    if(slots>(int)ARRAYSIZE(wheelRows.row)||(uint64_t)slots*height*width>6*1024*1024) return FALSE;
    wheelRows.dc=CreateCompatibleDC(target);
    if(wheelRows.dc) wheelRows.image=CreateCompatibleBitmap(target,width,height*slots);
    if(wheelRows.image) wheelRows.saved=SelectObject(wheelRows.dc,wheelRows.image);
    if(!wheelRows.saved){releaseWheelRows();return FALSE;}
    wheelRows.width=width;
    wheelRows.height=height;
    wheelRows.slots=slots;
    return TRUE;
}

static void forgetWheelThumbnail(int skin) {
    for(int i=0;i<wheelRows.slots;i++)
        if(wheelRows.row[i].value==skin) wheelRows.row[i].key=0;
}

static int catalogVisibleTop(void) {
    return listWheel.active?listWheel.position/listWheel.height:ListView_GetTopIndex(hList);
}

/* Only a fully composited position is safe to hit-test. Timer and input
   messages can arrive before Windows delivers the next paint. */
static int alignedListTop(int painted,int height,int y) {
    return (painted+y)/height-y/height;
}

static void finishListWheel(int pointerY) {
    if(!listWheel.active) return;
    KillTimer(GetParent(hList),LIST_WHEEL_TIMER);
    listWheel.active=FALSE;
    releaseWheelRows();
    if(pointerY>=listWheel.header){
        /* Align the row under the pointer before the native hit test, even
           when a click interrupts a fast scroll between two rows. */
        int local=pointerY-listWheel.header;
        int top=alignedListTop(listWheel.painted,listWheel.height,local);
        scrollCatalogTo(top);
    }
    InvalidateRect(hList,NULL,FALSE);
    updateScrollHeading();
}

static void tickListWheel(void) {
    if(!listWheel.active) return;
    uint64_t now=motionNow();
    if(!animateControls||motionDone(&listWheel.path,now)||!IsWindowVisible(hList)){
        finishListWheel(-1);
        return;
    }
    int next=motionValue(&listWheel.path,now);
    if(next!=listWheel.position){
        int before=catalogVisibleTop();
        listWheel.position=next;
        if(before!=catalogVisibleTop()) updateScrollHeading();
        RECT rows;GetClientRect(hList,&rows);
        rows.top=listWheel.header;
        InvalidateRect(hList,&rows,FALSE);
    }
}

/* Use the same row height Windows reports for scrolling. In particular,
   at fractional DPI this can be one pixel taller than the requested height. */
static LRESULT animateListWheel(HWND list,WPARAM wp,LPARAM lp) {
    int from=ListView_GetTopIndex(list);
    RECT row;
    if(!ListView_GetItemRect(list,from,&row,LVIR_BOUNDS)||row.bottom<=row.top)
        return DefSubclassProc(list,WM_MOUSEWHEEL,wp,lp);
    if(hotCatalogRow>=0||leavingRow>=0) clearCatalogHover(list);
    int height=row.bottom-row.top;
    BOOL moving=listWheel.active;
    int position=moving?listWheel.position:from*height;
    listWheel.forwarding=TRUE;
    SendMessageW(list,WM_SETREDRAW,FALSE,0);
    LRESULT result=DefSubclassProc(list,WM_MOUSEWHEEL,wp,lp);
    SendMessageW(list,WM_SETREDRAW,TRUE,0);
    listWheel.forwarding=FALSE;
    int to=ListView_GetTopIndex(list);
    if(to!=from){
        int target=to*height;
        listWheel.height=height;
        listWheel.header=row.top;
        /* Sample the in-flight path on bursts shorter than a timer frame.
           Restarting the timer on every tick could starve the animation. */
        uint64_t now=motionNow();
        if(moving) position=motionValue(&listWheel.path,now);
        else listWheel.painted=position;
        listWheel.position=position;
        listWheel.path=(Motion){now,position,target,LIST_WHEEL_MS};
        listWheel.active=TRUE;
        if(target==position||(!moving&&!SetTimer(GetParent(list),LIST_WHEEL_TIMER,MOTION_FRAME,NULL)))
            finishListWheel(-1);
        RedrawWindow(list,NULL,NULL,RDW_INVALIDATE|RDW_FRAME);
        updateScrollHeading();
    } else if(moving) tickListWheel();
    return result;
}

static void interceptListWheel(UINT msg,WPARAM wp,LPARAM lp) {
    if(!listWheel.active||listWheel.forwarding) return;
    switch(msg){
    case WM_LBUTTONDOWN:case WM_RBUTTONDOWN:case WM_LBUTTONDBLCLK:
        finishListWheel(GET_Y_LPARAM(lp));break;
    case WM_SHOWWINDOW:case WM_SETREDRAW:
        if(!wp) finishListWheel(-1);
        break;
    case WM_KEYDOWN:case WM_CONTEXTMENU:case WM_VSCROLL:case WM_HSCROLL:
    case WM_SIZE:case WM_CANCELMODE:case WM_NCLBUTTONDOWN:
    case LVM_ENSUREVISIBLE:case LVM_SCROLL:case LVM_DELETEALLITEMS:
    case LVM_SETITEMSTATE:case LVM_INSERTITEMW:case LVM_DELETEITEM:
        finishListWheel(-1);break;
    }
}
#endif
