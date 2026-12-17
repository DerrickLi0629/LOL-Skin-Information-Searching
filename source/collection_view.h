#ifndef LOL_COLLECTION_VIEW_H
#define LOL_COLLECTION_VIEW_H
#define PROFILE_CAPACITY 64

static HWND hImport, hProfiles, hImportStamp;
static Account profiles[PROFILE_CAPACITY], connectedAccount;
static ClientJob clientJob;
static HANDLE clientThread;
static unsigned profileCount, collectionGeneration;
static BOOL importQueued,importFeedback;
static ClientStatus lastConnection=CLIENT_OFFLINE;

static BOOL showImportWelcome(void) { return personalPage && profileCount==0; }

static BOOL stackedAccount(int width) { return width<px(670); }

static void layoutAccount(PageLayout p,BOOL onboarding,Placements *moves) {
    if(!personalPage) return;
    LONG_PTR style=GetWindowLongPtrW(hClientStatus,GWL_STYLE);
    LONG_PTR align=onboarding?SS_CENTER:SS_LEFT;
    if((style&SS_TYPEMASK)!=align) SetWindowLongPtrW(hClientStatus,GWL_STYLE,(style&~SS_TYPEMASK)|align);
    if(onboarding) return;
    int width=p.end-p.left;
    BOOL stacked=stackedAccount(width);
    int profileX=p.left+px(66), importX=p.end-px(154);
    int overviewX=stacked?importX:importX-px(110);
    int profileWidth=clamp(stacked?width/2:width/3,px(145),px(270));
    profileWidth=min(profileWidth,overviewX-profileX-px(stacked?14:191));
    place(moves,hProfiles,profileX,p.accountTop+px(9),profileWidth,px(300));
    HDC dc=GetDC(hProfiles);
    if(dc){
        HGDIOBJ oldFont=SelectObject(dc,font);
        int dropdownWidth=profileWidth;
        for(unsigned i=0;i<profileCount;i++){
            const wchar_t *name=profiles[i].name;
            SIZE size;
            if(GetTextExtentPoint32W(dc,name,(int)wcslen(name),&size))
                dropdownWidth=max(dropdownWidth,size.cx+px(56));
        }
        dropdownWidth=min(dropdownWidth,p.end-profileX-px(14));
        if(SendMessageW(hProfiles,CB_GETDROPPEDWIDTH,0,0)!=dropdownWidth)
            SendMessageW(hProfiles,CB_SETDROPPEDWIDTH,dropdownWidth,0);
        SelectObject(dc,oldFont);ReleaseDC(hProfiles,dc);
    }
    place(moves,hImportStamp,profileX+px(2),p.accountTop+px(39),
               overviewX-profileX-px(14),px(19));
    place(moves,hImport,importX,p.accountTop+px(stacked?9:16),px(140),px(34));
    place(moves,hCollectionOverview,overviewX,p.accountTop+px(stacked?46:16),
               px(stacked?140:102),px(34));
    int statusX=stacked?profileX+px(15):profileX+profileWidth+px(33);
    int statusY=p.accountTop+px(stacked?59:12);
    place(moves,hClientStatus,statusX,statusY,max(0,overviewX-statusX-px(10)),px(22));
}

static void changeCollection(const char *key) {
    int keep=rowValue(ListView_GetNextItem(hList,-1,LVNI_SELECTED));
    unsigned unknownId=0;
    if(keep>=SKIN_COUNT&&(unsigned)(keep-SKIN_COUNT)<unmatchedCount) unknownId=unmatched[keep-SKIN_COUNT];

    Collection next={0};
    if(key&&!loadCollection(key,&next)) next=(Collection){0};
    BOOL accountChanged=strcmp(activeCollection.account.key,next.account.key)!=0;
    if(accountChanged||next.count!=activeCollection.count||
       memcmp(activeCollection.ids,next.ids,next.count*sizeof(next.ids[0]))!=0){
        collectionGeneration++;
        clearLocations();
    }
    activeCollection=next;
    SYSTEMTIME stamp;
    FILETIME local;
    wchar_t status[96]=L"选择账号以查看导入时间";
    if(activeCollection.account.key[0]&&FileTimeToLocalFileTime(&activeCollection.imported,&local)&&
       FileTimeToSystemTime(&local,&stamp)) {
        swprintf(status,ARRAYSIZE(status),L"上次导入 %u/%02u/%02u %02u:%02u",
                 stamp.wYear,stamp.wMonth,stamp.wDay,stamp.wHour,stamp.wMinute);
    }
    SetWindowTextW(hImportStamp,status);
    findUnmatched();
    if(unknownId){
        keep=INT_MIN;
        for(unsigned i=0;i<unmatchedCount;i++) if(unmatched[i]==unknownId){
            keep=SKIN_COUNT+(int)i;
            break;
        }
    }
    BOOL reset=personalPage&&accountChanged;
    renderCatalog(reset,reset?INT_MIN:keep);
    if(personalPage) layout(GetParent(hList));
}

static void refreshProfiles(const char *preferred, BOOL chooseLatest) {
    char key[PROFILE_KEY] = {0};
    if (preferred) strcpy(key, preferred);
    profileCount = listCollections(profiles, PROFILE_CAPACITY);
    SendMessageW(hProfiles, CB_RESETCONTENT, 0, 0);
    SendMessageW(hProfiles, CB_ADDSTRING, 0, (LPARAM)L"选择已导入的账号");
    int choice = 0;
    for (unsigned i = 0; i < profileCount; i++) {
        LRESULT item = SendMessageW(hProfiles, CB_ADDSTRING, 0, (LPARAM)profiles[i].name);
        if (item < 0) continue;
        SendMessageW(hProfiles, CB_SETITEMDATA, (WPARAM)item, (LPARAM)i);
        if (!strcmp(key, profiles[i].key) || (chooseLatest && !key[0] && i == 0)) choice = (int)item;
    }
    SendMessageW(hProfiles, CB_SETCURSEL, choice, 0);
    if (choice > 0) {
        LRESULT i = SendMessageW(hProfiles, CB_GETITEMDATA, (WPARAM)choice, 0);
        changeCollection(profiles[i].key);
    } else changeCollection(NULL);
}

static void setCollectionStatus(HWND window,const wchar_t *text,CollectionTone tone) {
    CollectionTone previous=collectionTone;
    collectionTone=tone;
    SetWindowTextW(hClientStatus,text);
    if(tone!=previous&&IsWindowVisible(hClientStatus)){
        RECT status;GetWindowRect(hClientStatus,&status);
        MapWindowPoints(NULL,window,(POINT*)&status,2);
        status.right=status.left;status.left-=px(14);
        InvalidateRect(window,&status,FALSE);
    }
}

static void startClientJob(HWND window, BOOL import) {
    if(import) importFeedback=FALSE;
    if (clientThread) {
        if(import&&!clientJob.import) {
            importQueued=TRUE;
            setCollectionStatus(window,L"正在检测客户端，检测后开始导入…",STATUS_BUSY);
            SetWindowTextW(hImport,L"等待检测…");
            EnableWindow(hImport,FALSE);
        }
        return;
    }
    clientJob = (ClientJob){.import = import};
    clientThread = CreateThread(NULL, 0, readClient, &clientJob, 0, NULL);
    if (!clientThread) {
        if(import) {
            importFeedback=TRUE;
            setCollectionStatus(window,L"无法启动客户端检测，请重试。",STATUS_WARNING);
            SetWindowTextW(hImport,L"重试导入");
            EnableWindow(hImport,TRUE);
        }
        return;
    }
    if(import) {
        setCollectionStatus(window,L"正在读取客户端皮肤收藏…",STATUS_BUSY);
        SetWindowTextW(hImport,L"正在导入…");
        EnableWindow(hImport,FALSE);
    }
    SetTimer(window, 6, 100, NULL);
}

static void pollClientJob(HWND window) {
    if (!clientThread || WaitForSingleObject(clientThread, 0) != WAIT_OBJECT_0) return;
    CloseHandle(clientThread);
    clientThread = NULL;
    KillTimer(window, 6);
    if(importQueued) {
        importQueued=FALSE;
        startClientJob(window,TRUE);
        return;
    }
    if(clientJob.import) {
        SetWindowTextW(hImport,clientJob.status==CLIENT_IMPORTED?L"从客户端导入":L"重试导入");
        EnableWindow(hImport,TRUE);
    }

    wchar_t status[240];
    const Account *account = &clientJob.collection.account;
    BOOL connected = clientJob.status >= CLIENT_CONNECTED;
    BOOL changed=connected&&(strcmp(account->key,connectedAccount.key)||wcscmp(account->name,connectedAccount.name));
    connectedAccount = connected ? *account : (Account){0};
    BOOL loginRequired=clientJob.status==CLIENT_LOGIN_REQUIRED;
    clientIndicator=connected?RGB(102,208,166):loginRequired?C_GOLD:RGB(150,164,184);
    const wchar_t *summary=connected?L"客户端已连接":loginRequired?L"等待客户端登录":L"客户端未连接";
    wchar_t previous[32];
    GetWindowTextW(hClientLink,previous,ARRAYSIZE(previous));
    if(wcscmp(previous,summary)) {
        SetWindowTextW(hClientLink,summary);
        InvalidateRect(hClientLink,NULL,FALSE);
    }

    ClientStatus connection=connected?CLIENT_CONNECTED:loginRequired?CLIENT_LOGIN_REQUIRED:CLIENT_OFFLINE;
    BOOL sameConnection=connection==lastConnection&&!changed;
    lastConnection=connection;
    if(!clientJob.import && importFeedback && sameConnection) return;
    if(!sameConnection && !clientJob.import){
        importFeedback=FALSE;
        SetWindowTextW(hImport,L"从客户端导入");
    }
    if(clientJob.import) importFeedback=TRUE;
    switch (clientJob.status) {
    case CLIENT_IMPORTED:
        refreshProfiles(account->key, FALSE);
        swprintf(status, ARRAYSIZE(status), L"已导入 %ls 的 %u 款皮肤", account->name, clientJob.collection.count);
        break;
    case CLIENT_INVENTORY_ERROR:
        swprintf(status, ARRAYSIZE(status), L"已识别 %ls，读取皮肤失败。可稍后重试。", account->name);
        break;
    case CLIENT_SAVE_ERROR:
        swprintf(status, ARRAYSIZE(status), L"已识别 %ls，保存失败。请检查本地文件权限后重试。", account->name);
        break;
    case CLIENT_CONNECTED:
        if (changed && !activeCollection.account.key[0])
            refreshProfiles(account->key, FALSE);
        if (!changed && !clientJob.import) return;
        swprintf(status, ARRAYSIZE(status), L"当前客户端 · %ls", account->name);
        break;
    case CLIENT_LOGIN_REQUIRED:
        wcscpy(status, L"请先登录客户端并进入大厅");
        break;
    default:
        wcscpy(status,clientJob.import?L"未找到客户端。进入游戏大厅后可重试。":profileCount?L"离线浏览已导入的收藏":L"等待英雄联盟客户端连接");
    }
    CollectionTone tone=STATUS_NEUTRAL;
    if(clientJob.status==CLIENT_IMPORTED||clientJob.status==CLIENT_CONNECTED) tone=STATUS_OK;
    else if(clientJob.import||loginRequired) tone=STATUS_WARNING;
    setCollectionStatus(window,status,tone);
}
#endif
