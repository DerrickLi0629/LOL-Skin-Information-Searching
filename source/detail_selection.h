/* Use the native read-only edit control for character selection, keyboard
   navigation and the standard Windows copy context menu. */
static HWND selectionEdit;
static COLORREF selectionPaper,selectionText;

static void closeDetailSelection(HWND pane) {
    if(selectionEdit&&IsWindowVisible(selectionEdit)){
        if(GetFocus()==selectionEdit) SetFocus(pane);
        ShowWindow(selectionEdit,SW_HIDE);
    }
}

static LRESULT CALLBACK selectionProc(HWND h,UINT msg,WPARAM wp,LPARAM lp,
                                      UINT_PTR subclass,DWORD_PTR data) {
    (void)subclass;(void)data;
    if(msg==WM_MOUSEWHEEL) return SendMessageW(GetParent(h),msg,wp,lp);
    if(msg==WM_KEYDOWN&&wp=='A'&&(GetKeyState(VK_CONTROL)&0x8000)){
        SendMessageW(h,EM_SETSEL,0,-1);return 0;
    }
    if(msg==WM_NCDESTROY) selectionEdit=NULL;
    return DefSubclassProc(h,msg,wp,lp);
}

typedef struct { const wchar_t *text; RECT rect; HFONT font; COLORREF paper,ink; } SelectionField;
static BOOL selectionAt(POINT point,SelectionField *fieldOut) {
    if(selected<0) return FALSE;
    const wchar_t *text=NULL;
    HFONT face=font;
    COLORREF paper=detailHeadingColor(),ink=C_TEXT;
    RECT rect,title=captionRect(detailTitle),meta=captionRect(detailMeta);
    if(PtInRect(&title,point)){
        rect=title;text=skins[selected].name;face=detailTitleFace;ink=RGB(250,252,255);
    } else if(PtInRect(&meta,point)){
        rect=meta;text=detailMetaText;face=smallFont;ink=RGB(219,230,242);
    } else if(point.y>=visibleCoverHeight()){
        paper=C_SURFACE;
        int offset=detailHeadingHeight-detailScroll;
        POINT logical={point.x,point.y-offset};
        for(unsigned i=0;i<ARRAYSIZE(displayFields);i++){
            int field=displayFields[i];
            if(!*skins[selected].cells[field]) continue;
            FieldLayout box=detailFields[field];
            if(PtInRect(&box.label,logical)){
                text=detailFieldName(skins+selected,field);rect=box.label;face=smallFont;
            } else if(PtInRect(&box.value,logical)){
                text=field==FIELD_MYTHIC?mythicAmount:field==FIELD_PRICE?detailAmount:skins[selected].cells[field];
                rect=box.value;face=detailValueFont(field);
            } else if(field==FIELD_MYTHIC&&PtInRect(&mythicSource,logical)){
                text=mythicSourceText;rect=mythicSource;face=smallFont;
            }
            if(text){
                if(field==FIELD_NOTE) paper=reviewPaper();
                if(field==FIELD_MYTHIC)
                    paper=blendColor(C_SURFACE,personalPage?collectionInk():palette->warning,8);
                ink=face==smallFont?C_MUTED:field==FIELD_PRICE?detailPriceColor():
                    wcsstr(text,L"待核实")?palette->warning:C_TEXT;
                OffsetRect(&rect,0,offset);
                break;
            }
        }
        for(int i=0;!text&&i<reviewLayout.count;i++){
            EvidenceRow *row=reviewLayout.row+i;
            BOOL name=PtInRect(&row->name,logical);
            if(!name&&!PtInRect(&row->value,logical)) continue;
            text=name?row->label:row->text;
            rect=name?row->name:row->value;
            face=smallFont;paper=reviewPaper();
            ink=row->warning?palette->warning:name?C_MUTED:C_TEXT;
            OffsetRect(&rect,0,offset);
        }
    }
    if(!text) return FALSE;
    *fieldOut=(SelectionField){text,rect,face,paper,ink};
    return TRUE;
}

static void openDetailSelection(HWND pane,POINT point) {
    SelectionField field;
    if(!selectionAt(point,&field)) return;
    RECT rect=field.rect;
    selectionPaper=field.paper;
    selectionText=field.ink;
    if(!selectionEdit){
        selectionEdit=CreateWindowExW(0,L"EDIT",L"",WS_CHILD|ES_READONLY|ES_MULTILINE,
            0,0,0,0,pane,NULL,instance,NULL);
        if(!selectionEdit) return;
        SetWindowSubclass(selectionEdit,selectionProc,1,0);
    }
    SendMessageW(selectionEdit,WM_SETFONT,(WPARAM)field.font,FALSE);
    SetWindowTextW(selectionEdit,field.text);
    SendMessageW(selectionEdit,EM_SETMARGINS,EC_LEFTMARGIN|EC_RIGHTMARGIN,0);
    SetWindowPos(selectionEdit,HWND_TOP,rect.left,rect.top,rect.right-rect.left,
                 rect.bottom-rect.top,SWP_NOACTIVATE);
    // Clip partially scrolled fields below the fixed title.
    int clip=(point.y>=visibleCoverHeight())?max(0,visibleCoverHeight()-rect.top):0;
    SetWindowRgn(selectionEdit,clip?CreateRectRgn(0,clip,rect.right-rect.left,rect.bottom-rect.top):NULL,FALSE);
    ShowWindow(selectionEdit,SW_SHOW);
    SetFocus(selectionEdit);
    SendMessageW(selectionEdit,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(point.x-rect.left,point.y-rect.top));
}
