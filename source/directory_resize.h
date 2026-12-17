#ifndef LOL_DIRECTORY_RESIZE_H
#define LOL_DIRECTORY_RESIZE_H

/* During a live split the directory changes width but not content. Keep
   the visible titles, portraits and counts at their original pixel size.
   Only extend the two empty gaps (background and horizontal rules). */
static struct {
    HDC dc;
    HBITMAP sheet;
    HGDIOBJ saved;
    int width,dpi,first,rows,height;
    BOOL dark,personal;
    DirectoryBands bands;
} directorySheet;

static void discardDirectorySheet(void) {
    if(directorySheet.saved) SelectObject(directorySheet.dc,directorySheet.saved);
    if(directorySheet.sheet) DeleteObject(directorySheet.sheet);
    if(directorySheet.dc) DeleteDC(directorySheet.dc);
    memset(&directorySheet,0,sizeof(directorySheet));
}

static BOOL prepareDirectorySheet(HDC target,int first,int rows,int height) {
    if(directorySheet.saved&&directorySheet.first==first&&directorySheet.rows==rows&&
       directorySheet.height==height&&directorySheet.dpi==scale&&
       directorySheet.dark==darkMode&&directorySheet.personal==personalPage) return TRUE;
    discardDirectorySheet();
    int w=px(740);
    if(rows<1||height<1||(uint64_t)w*height*rows>6*1024*1024) return FALSE;
    HDC dc=directorySheet.dc=CreateCompatibleDC(target);
    if(dc) directorySheet.sheet=CreateCompatibleBitmap(target,w,height*rows);
    if(directorySheet.sheet) directorySheet.saved=SelectObject(dc,directorySheet.sheet);
    if(!directorySheet.saved){discardDirectorySheet();return FALSE;}
    directorySheet.width=w;
    directorySheet.dpi=scale;
    directorySheet.first=first;
    directorySheet.rows=rows;
    directorySheet.height=height;
    directorySheet.dark=darkMode;
    directorySheet.personal=personalPage;
    RECT sheet=boxAt(0,0,w,height*rows);
    fillColor(dc,sheet,C_SURFACE);
    SetBkMode(dc,TRANSPARENT);
    for(int i=0;i<rows;i++){
        wchar_t label[256]={0};
        int value=rowValue(first+i);
        if(value>=0||value==INT_MIN){discardDirectorySheet();return FALSE;}
        ListView_GetItemText(hList,first+i,0,label,ARRAYSIZE(label));
        RECT row=boxAt(0,i*height,w,height);
        groupRule(dc,row);
        drawGroupCell(dc,row,label,first+i,value,&directorySheet.bands);
    }
    return TRUE;
}

static BOOL drawResizingDirectory(HDC dc) {
    if(!directoryOnly||!hDivider||GetCapture()!=hDivider||groupMotion.first>=0||
       hotCatalogRow>=0||leavingRow>=0||ListView_GetNextItem(hList,-1,LVNI_SELECTED)>=0) return FALSE;
    RECT client,top;
    GetClientRect(hList,&client);
    int w=client.right,x=titleColumn(w);
    if(!x) return FALSE;
    int start=ListView_GetTopIndex(hList);
    if(!ListView_GetItemRect(hList,start,&top,LVIR_BOUNDS)) return FALSE;
    int height=top.bottom-top.top;
    if(height<=0||top.top>=client.bottom) return FALSE;
    int rows=min(ListView_GetItemCount(hList)-start,(client.bottom-top.top+height-1)/height);
    if(!prepareDirectorySheet(dc,start,rows,height)) return FALSE;
    int original=directorySheet.width,center=titleColumn(original);
    DirectoryBands b=directorySheet.bands;
    /* Narrow layouts can drop a caption or move it next to a name. In
       that case the ordinary list renderer is the source of truth. */
    if(b.invalid||b.left>x||b.left>=center||b.caption+b.right>min(w-x,original-center)) return FALSE;
    HDC source=directorySheet.dc;
    int y=top.top,h=min(rows*height,client.bottom-y);
    int mode=SetStretchBltMode(dc,COLORONCOLOR);
    BOOL copied=BitBlt(dc,0,y,b.left,h,source,0,0,SRCCOPY)&&
        (b.left==x||StretchBlt(dc,b.left,y,x-b.left,h,source,b.left,0,1,h,SRCCOPY))&&
        BitBlt(dc,x,y,b.caption,h,source,center,0,SRCCOPY)&&
        (x+b.caption==w-b.right||StretchBlt(dc,x+b.caption,y,w-b.right-x-b.caption,h,
                                           source,b.left,0,1,h,SRCCOPY))&&
        BitBlt(dc,w-b.right,y,b.right,h,source,original-b.right,0,SRCCOPY);
    SetStretchBltMode(dc,mode);
    if(copied&&y+h<client.bottom) fillColor(dc,(RECT){0,y+h,w,client.bottom},C_SURFACE);
    return copied;
}
#endif
