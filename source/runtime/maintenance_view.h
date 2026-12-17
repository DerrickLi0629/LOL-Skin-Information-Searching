#ifndef ATLAS_MAINTENANCE_VIEW_H
#define ATLAS_MAINTENANCE_VIEW_H
/* Built into the installed edition only. Both settings panes use the same
   workspace so switching tabs never commits or discards an update draft. */
enum { SET_UPDATES=305,SET_LOCAL,SET_APP_DIR,SET_USER_DIR,SET_GUIDE,SET_VERIFY,
       VERIFY_TIMER=391 };
typedef struct {
    BOOL visible,warning,verified;
    HANDLE thread;
    wchar_t message[180],directory[1024];
} Maintenance;
static Maintenance localFiles;

static DWORD WINAPI verifyAssetsWorker(void *unused) {
    (void)unused;
    return (DWORD)verifyLibraryFiles();
}

static void localMessage(HWND page,const wchar_t *text,BOOL warning) {
    localFiles.warning=warning;
    lstrcpynW(localFiles.message,text,ARRAYSIZE(localFiles.message));
    if(localFiles.visible){
        wchar_t caption[240];
        swprintf(caption,ARRAYSIZE(caption),L"本机文件，%ls",text);
        SetWindowTextW(page,caption);
        InvalidateRect(page,NULL,FALSE);
    }
}

static void pollAssetCheck(HWND page) {
    if(!localFiles.thread||WaitForSingleObject(localFiles.thread,0)==WAIT_TIMEOUT) return;
    DWORD code=1;
    GetExitCodeThread(localFiles.thread,&code);
    CloseHandle(localFiles.thread);
    localFiles.thread=NULL;
    KillTimer(page,VERIFY_TIMER);
    HWND check=GetDlgItem(page,SET_VERIFY);
    SetWindowTextW(check,L"重新检查");
    EnableWindow(check,TRUE);
    if(code){
        wchar_t message[170];
        swprintf(message,ARRAYSIZE(message),L"%ls 校验失败，请关闭图鉴后用安装包修复。",libraryFileName((int)code));
        localMessage(page,message,TRUE);
    } else {
        localFiles.verified=TRUE;
        localMessage(page,L"图鉴、头像、原画和画廊资源均通过校验。",FALSE);
    }
}

static void beginAssetCheck(HWND page) {
    if(localFiles.thread) return;
    localFiles.verified=FALSE;
    if(!SetTimer(page,VERIFY_TIMER,60,NULL)){
        localMessage(page,L"检查暂时无法启动，请稍后再试。",TRUE);
        return;
    }
    localFiles.thread=CreateThread(NULL,0,verifyAssetsWorker,NULL,0,NULL);
    if(!localFiles.thread){
        KillTimer(page,VERIFY_TIMER);
        localMessage(page,L"检查暂时无法启动，请稍后再试。",TRUE);
        return;
    }
    HWND check=GetDlgItem(page,SET_VERIFY);
    EnableWindow(check,FALSE);
    SetWindowTextW(check,L"检查中…");
    localMessage(page,L"正在检查图鉴、头像、原画与画廊资源…",FALSE);
}

static void endAssetCheck(HWND page) {
    KillTimer(page,VERIFY_TIMER);
    if(localFiles.thread){
        /* The worker owns only its private file views and has no HWND.
           Let it finish independently if the user leaves this workspace. */
        CloseHandle(localFiles.thread);
    }
    localFiles=(Maintenance){0};
}

static void openLocalItem(HWND page,int id) {
    wchar_t path[1024];
    BOOL found=id==SET_USER_DIR?userDataDirectory(path,ARRAYSIZE(path),TRUE):
        installedPath(path,ARRAYSIZE(path),id==SET_GUIDE?L"Help\\Guide.html":L"");
    if(!found||GetFileAttributesW(path)==INVALID_FILE_ATTRIBUTES||
       (INT_PTR)ShellExecuteW(page,L"open",path,NULL,NULL,SW_SHOWNORMAL)<=32){
        localMessage(page,id==SET_GUIDE?L"无法打开说明，请检查默认浏览器或用安装包修复。":
                         L"无法打开目录，请检查文件夹权限。",TRUE);
    }
}

static void setLocalPane(HWND page,BOOL local) {
    if(localFiles.visible==local) return;
    localFiles.visible=local;
    for(int id=PAGE_REPO;id<=PAGE_DEFAULT;id++)
        showControl(GetDlgItem(page,id),!local&&id!=PAGE_RELEASE);
    for(int id=SET_APP_DIR;id<=SET_VERIFY;id++) showControl(GetDlgItem(page,id),local);
    if(!local) refreshSettingsPage();
    if(local){
        wchar_t caption[245];
        swprintf(caption,ARRAYSIZE(caption),L"本机文件，%ls",localFiles.message);
        SetWindowTextW(page,caption);
    } else SetWindowTextW(page,L"更新设置");
    /* Resume editing at the preserved caret after a round trip. Otherwise
       pressing Enter activates the tab instead of committing the draft. */
    SetFocus(GetDlgItem(page,local?SET_LOCAL:PAGE_REPO));
    RedrawWindow(page,NULL,NULL,RDW_INVALIDATE|RDW_ALLCHILDREN);
}

static void createMaintenance(HWND page) {
    localFiles=(Maintenance){0};
    installedPath(localFiles.directory,ARRAYSIZE(localFiles.directory),L"");
    localMessage(page,L"检查图鉴、头像、原画与画廊资源。",FALSE);
    pageButton(page,SET_UPDATES,L"版本更新");
    pageButton(page,SET_LOCAL,L"本机文件");
    pageButton(page,SET_APP_DIR,L"安装目录");
    pageButton(page,SET_USER_DIR,L"数据目录");
    pageButton(page,SET_GUIDE,L"使用说明");
    pageButton(page,SET_VERIFY,L"检查文件");
    for(int id=SET_APP_DIR;id<=SET_VERIFY;id++) showControl(GetDlgItem(page,id),FALSE);
}

static int fileRowY(const SettingsLayout *p,int index) {
    int start=p->summary.bottom;
    int step=(p->actions-px(53)-start)/2;
    return start+step*index+(step-px(46))/2;
}

static void layoutMaintenance(HWND page,const SettingsLayout *p,int width) {
    int center=max(width/2,px(286));
    MoveWindow(GetDlgItem(page,SET_UPDATES),center-px(107),px(13),px(102),px(38),TRUE);
    MoveWindow(GetDlgItem(page,SET_LOCAL),center+px(5),px(13),px(102),px(38),TRUE);
    for(int i=0;i<2;i++){
        int y=fileRowY(p,i);
        MoveWindow(GetDlgItem(page,SET_APP_DIR+i),p->field.right-px(108),y+px(5),px(108),px(36),TRUE);
    }
    MoveWindow(GetDlgItem(page,SET_GUIDE),p->field.left,p->actions,px(112),px(38),TRUE);
    MoveWindow(GetDlgItem(page,SET_VERIFY),p->field.right-px(134),p->actions,px(134),px(38),TRUE);
}

static void paintMaintenance(HDC dc,const SettingsLayout *p) {
    labelLine(dc,p->title,sectionFont,C_TEXT,L"英雄联盟皮肤图鉴",DT_LEFT);
    labelLine(dc,p->title,boldFont,focusInk(),L"安装版   v" APP_VERSION_W,DT_RIGHT);
    labelLine(dc,p->summary,smallFont,C_MUTED,L"国服 26.24    ·    Windows x64    ·    卸载后保留个人数据",DT_LEFT);
    int x=p->field.left,end=p->field.right;
    for(int i=0;i<2;i++){
        int y=fileRowY(p,i);
        int bottom=fileRowY(p,i+1);
        int mid=y+px(23);
        RECT icon=boxAt(x,y+px(5),px(36),px(36));
        rounded(dc,icon,palette->soft,palette->soft,14);
        symbol(dc,icon,i?0xE77B:0xE8B7,focusInk());
        labelLine(dc,(RECT){x+px(49),y,end-px(122),mid},boldFont,C_TEXT,
                  i?L"我的收藏与设置":L"主程序与资源",DT_LEFT);
        labelLine(dc,(RECT){x+px(49),mid,end-px(122),min(bottom,mid+px(23))},smallFont,C_MUTED,
                  i?L"%LOCALAPPDATA%\\LOL-Skin-Information-Searching":localFiles.directory,DT_LEFT);
        if(!i) fillColor(dc,boxAt(x,(y+bottom+px(46))/2,end-x,1),C_LINE);
    }
    COLORREF tone=localFiles.warning?palette->warning:localFiles.verified?collectionInk():focusInk();
    RECT area={x,p->actions-px(53),end,p->actions-px(11)};
    rounded(dc,area,blendColor(C_SURFACE,tone,7),blendColor(C_SURFACE,tone,25),14);
    symbol(dc,boxAt(x+px(11),area.top,px(23),area.bottom-area.top),
           localFiles.warning?0xE7BA:localFiles.verified?0xE73E:0xE946,tone);
    area.left+=px(43);area.right-=px(11);
    labelLine(dc,area,smallFont,C_TEXT,localFiles.message,DT_LEFT);
}
#endif
