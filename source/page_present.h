#ifndef LOL_PAGE_PRESENT_H
#define LOL_PAGE_PRESENT_H

/* Reconstruct the destination in the existing backing store. No desktop
   capture or previous frame is involved. A parent with WS_CLIPCHILDREN
   otherwise exposes its native controls one by one when a page is removed. */
static void drawPageTree(HWND h,HDC dc) {
    RECT r;
    if(!GetClientRect(h,&r)||IsRectEmpty(&r)) return;
    BOOL wholeShelf=h==hWorkspace&&workspaceKind==PAGE_LINES&&haveShelfFrame();
    int saved=SaveDC(dc);
    if(!saved) return;
    if(GetWindowLongPtrW(h,GWL_STYLE)&(WS_HSCROLL|WS_VSCROLL))
        SendMessageW(h,WM_PRINT,(WPARAM)dc,PRF_NONCLIENT);
    IntersectClipRect(dc,0,0,r.right,r.bottom);
    SendMessageW(h,WM_PRINTCLIENT,(WPARAM)dc,PRF_CLIENT|PRF_ERASEBKGND);
    RestoreDC(dc,saved);

    /* Walk back to front. Each child receives its own client coordinates,
       including the header inside the list and controls in a scrolled pane. */
    HWND first=GetWindow(h,GW_CHILD);
    for(HWND child=first?GetWindow(first,GW_HWNDLAST):NULL;child;child=GetWindow(child,GW_HWNDPREV)){
        RECT slot;
        if(!IsWindowVisible(child)||!GetWindowRect(child,&slot)) continue;
        if(wholeShelf&&(child==presenter.canvas||GetDlgCtrlID(child)>=SHELF_FIRST)) continue;
        MapWindowPoints(NULL,h,(POINT*)&slot,2);
        if(!RectVisible(dc,&slot)) continue;
        int state=SaveDC(dc);
        if(!state) continue;
        IntersectClipRect(dc,slot.left,slot.top,slot.right,slot.bottom);
        if(child==hList||child==hDetail||child==hGallery){
            HRGN corner=CreateRectRgn(0,0,0,0);
            if(corner&&GetWindowRgn(child,corner)>NULLREGION){
                POINT pt={slot.left,slot.top};
                LPtoDP(dc,&pt,1);
                OffsetRgn(corner,pt.x,pt.y);
                ExtSelectClipRgn(dc,corner,RGN_AND);
            }
            if(corner) DeleteObject(corner);
        }
        OffsetViewportOrgEx(dc,slot.left,slot.top,NULL);
        drawPageTree(child,dc);
        RestoreDC(dc,state);
    }
}

/* Only structural transitions use this path. Keep ordinary WM_PAINT for
   caret, focus, delayed thumbnails, scrolling, dragging and low memory.
   DCX_CACHE leaves child clipping off for the single final transfer. */
static void presentPage(HWND owner) {
    RECT rc;
    if(!owner||!IsWindowVisible(owner)||IsIconic(owner)||paintStore.active||
       !GetClientRect(owner,&rc)||IsRectEmpty(&rc)||(uint64_t)rc.right*rc.bottom>LAYER_PIXELS) return;
    HDC target=GetDCEx(owner,NULL,DCX_CACHE);
    if(!target) return;
    PaintLayer frame=beginLayer(target,rc);
    if(frame.dc!=target){
        fillColor(frame.dc,rc,C_PAGE);
        drawPageTree(hWorkspace?hWorkspace:owner,frame.dc);
    }
    endLayer(frame);
    ReleaseDC(owner,target);
}

static void finishPageChange(HWND owner) {
    if(pageChanges==1){
        presentPage(owner);
        RedrawWindow(owner,NULL,NULL,RDW_INVALIDATE|RDW_ALLCHILDREN|RDW_FRAME);
    }
    pageChanges--;
}
#endif
