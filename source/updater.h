#ifndef LOL_UPDATER_H
#define LOL_UPDATER_H
#include <winhttp.h>
#include <shlobj.h>
#include <stdlib.h>
#include "update_core.h"
#include "update_config.h"
#include "runtime/paths.h"

enum{UPDATE_FAILED,UPDATE_CURRENT,UPDATE_NEW,UPDATE_NOT_FOUND,UPDATE_LIMITED,UPDATE_INVALID};
typedef struct{wchar_t repository[160];char tag[64];int status,manual;} UpdateJob;
static HANDLE updateThread;
#ifdef LOL_INSTALLED
#define SETTINGS_LABEL L"应用设置"
#else
#define SETTINGS_LABEL L"更新设置"
#endif
static UpdateJob *updateJob;
static wchar_t repository[160],settingsFile[MAX_PATH];

static const wchar_t *canonicalUpdateRepository(const wchar_t *name) {
 if(_wcsicmp(name,L"Etdevilyyds321/LOL-Skin-Information-Searching")==0)
  return DEFAULT_GITHUB_REPOSITORY;
 return name;
}

static void loadUpdateSettings(void){
 wchar_t folder[MAX_PATH];settingsFile[0]=0;
 if(userDataDirectory(folder,ARRAYSIZE(folder),FALSE)&&wcslen(folder)+ARRAYSIZE(L"\\settings.ini")<=MAX_PATH)
  swprintf(settingsFile,MAX_PATH,L"%ls\\settings.ini",folder);
 if(settingsFile[0])GetPrivateProfileStringW(L"Updates",L"Repository",DEFAULT_GITHUB_REPOSITORY,repository,160,settingsFile);
 else lstrcpynW(repository,DEFAULT_GITHUB_REPOSITORY,160);
 const wchar_t *canonical=canonicalUpdateRepository(repository);
 if(canonical!=repository) lstrcpynW(repository,canonical,160);
}
static int ensureSettingsFolder(void){
 if(!settingsFile[0])return 0;
 wchar_t folder[MAX_PATH];return userDataDirectory(folder,ARRAYSIZE(folder),TRUE);
}
static int saveUpdateSettings(void){
 if(!ensureSettingsFolder())return 0;
 return WritePrivateProfileStringW(L"Updates",L"Repository",repository,settingsFile)!=0;
}
static DWORD WINAPI checkUpdateWorker(void *param){
 UpdateJob *job=(UpdateJob*)param;HINTERNET session=NULL,connection=NULL,request=NULL;char *data=NULL;
 job->status=UPDATE_FAILED;
 session=WinHttpOpen(L"LOL-Skin-Information-Searching/" APP_VERSION_W,WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,WINHTTP_NO_PROXY_NAME,WINHTTP_NO_PROXY_BYPASS,0);
 if(!session)goto done;
 if(!WinHttpSetTimeouts(session,5000,5000,5000,5000))goto done;
 connection=WinHttpConnect(session,L"api.github.com",INTERNET_DEFAULT_HTTPS_PORT,0);if(!connection)goto done;
 wchar_t path[256];swprintf(path,256,L"/repos/%ls/releases/latest",job->repository);
 request=WinHttpOpenRequest(connection,L"GET",path,NULL,WINHTTP_NO_REFERER,WINHTTP_DEFAULT_ACCEPT_TYPES,WINHTTP_FLAG_SECURE);if(!request)goto done;
 DWORD disable=WINHTTP_DISABLE_REDIRECTS;WinHttpSetOption(request,WINHTTP_OPTION_DISABLE_FEATURE,&disable,sizeof(disable));
 const wchar_t *headers=L"Accept: application/vnd.github+json\r\nX-GitHub-Api-Version: 2026-03-10\r\n";
 if(!WinHttpSendRequest(request,headers,(DWORD)-1L,WINHTTP_NO_REQUEST_DATA,0,0,0)||!WinHttpReceiveResponse(request,NULL))goto done;
 DWORD code=0,size=sizeof(code);
 if(!WinHttpQueryHeaders(request,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,WINHTTP_HEADER_NAME_BY_INDEX,&code,&size,WINHTTP_NO_HEADER_INDEX))goto done;
 if(code==404){job->status=UPDATE_NOT_FOUND;goto done;}
 if(code==403||code==429){job->status=UPDATE_LIMITED;goto done;}
 if(code!=200)goto done;
 const DWORD limit=512*1024;DWORD used=0,got=0;ULONGLONG deadline=GetTickCount64()+20000;
 data=(char*)malloc(limit+1);if(!data)goto done;
 for(;;){
  if(GetTickCount64()>deadline)goto done;
  if(used==limit){job->status=UPDATE_INVALID;goto done;}
  DWORD want=limit-used;if(want>8192)want=8192;
  if(!WinHttpReadData(request,data+used,want,&got))goto done;
  if(!got)break;
  used+=got;
 }
 data[used]=0;
 if(!parseRelease(data,used,job->tag)){job->status=UPDATE_INVALID;goto done;}
 job->status=newerVersion(job->tag,APP_VERSION)?UPDATE_NEW:UPDATE_CURRENT;
done:
 free(data);if(request)WinHttpCloseHandle(request);if(connection)WinHttpCloseHandle(connection);if(session)WinHttpCloseHandle(session);return 0;
}
/* Updates use the in-window settings page. A background check may change
   the navigation badge, but must never interrupt work or open a browser. */
static wchar_t updateStatus[320],updateURL[390];
static BOOL updateProblem;
static void refreshSettingsPage(void);

static void updateMessage(const wchar_t *status,BOOL problem) {
    lstrcpynW(updateStatus,status,ARRAYSIZE(updateStatus));
    updateProblem=problem;
    refreshSettingsPage();
}

static void startUpdateCheck(HWND window,int manual) {
    if(updateThread) return;
    wchar_t offline[2];
    if(GetEnvironmentVariableW(L"LOL_SKIN_SEARCH_OFFLINE",offline,2)==1&&*offline==L'1'){
        if(manual) updateMessage(L"当前为离线模式，本次未联网检查。",FALSE);
        return;
    }
    if(!validRepository(repository)){
        if(manual) updateMessage(L"请填写有效的 GitHub 仓库地址，或留空暂停检查。",TRUE);
        return;
    }
    updateJob=(UpdateJob*)calloc(1,sizeof(UpdateJob));
    if(!updateJob){updateMessage(L"暂时无法分配内存，请稍后重试。",TRUE);return;}
    lstrcpynW(updateJob->repository,repository,ARRAYSIZE(updateJob->repository));
    updateJob->manual=manual;
    updateThread=CreateThread(NULL,0,checkUpdateWorker,updateJob,0,NULL);
    if(!updateThread){
        free(updateJob);updateJob=NULL;
        updateMessage(L"更新检查未能启动，请稍后重试。",TRUE);
        return;
    }
    updateURL[0]=0;
    SetWindowTextW(hUpdate,L"检查更新中");
    updateMessage(L"正在查询最新正式版本…",FALSE);
    SetTimer(window,3,200,NULL);
}

static void pollUpdateCheck(HWND window) {
    if(!updateThread||WaitForSingleObject(updateThread,0)!=WAIT_OBJECT_0) return;
    KillTimer(window,3);
    CloseHandle(updateThread);updateThread=NULL;
    UpdateJob job=*updateJob;
    free(updateJob);updateJob=NULL;
    SetWindowTextW(hUpdate,SETTINGS_LABEL);
    if(_wcsicmp(job.repository,repository)){
        refreshSettingsPage();
        return;
    }
    if(job.status==UPDATE_NEW){
        wchar_t tag[64]={0},message[240];
        MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,job.tag,-1,tag,ARRAYSIZE(tag));
        swprintf(message,ARRAYSIZE(message),L"发现新版本 %ls，可前往 GitHub 查看发布说明和下载。",tag);
        swprintf(updateURL,ARRAYSIZE(updateURL),L"https://github.com/%ls/releases/tag/%ls",job.repository,tag);
        SetWindowTextW(hUpdate,L"有新版本");
        updateMessage(message,FALSE);
        return;
    }
    const wchar_t *status=job.status==UPDATE_CURRENT?L"当前已是最新正式版本。":
        job.status==UPDATE_NOT_FOUND?L"未找到正式版本。请确认仓库已公开并发布了正式版本。":
        job.status==UPDATE_LIMITED?L"GitHub 暂时限制了请求，请稍后再试。":
        job.status==UPDATE_INVALID?L"版本信息格式不受支持，请确认发布标签使用 v1.2 等数字格式。":
        L"暂时无法连接 GitHub。离线查询和已导入的收藏仍可使用。";
    updateMessage(status,job.status!=UPDATE_CURRENT);
}

/* The editor keeps its draft separate from the last completed check. */
static BOOL applyUpdateSettings(HWND window,const wchar_t *name) {
    if(updateThread||(*name&&!validRepository(name))) return FALSE;
    wchar_t old[ARRAYSIZE(repository)];
    lstrcpynW(old,repository,ARRAYSIZE(old));
    lstrcpynW(repository,canonicalUpdateRepository(name),ARRAYSIZE(repository));
    if(!saveUpdateSettings()){
        lstrcpynW(repository,old,ARRAYSIZE(repository));
        return FALSE;
    }
    updateURL[0]=0;
    updateStatus[0]=0;
    updateProblem=FALSE;
    SetWindowTextW(hUpdate,SETTINGS_LABEL);
    if(*repository) startUpdateCheck(window,TRUE);
    else updateMessage(L"已暂停自动检查。重新填写仓库地址即可恢复。",FALSE);
    return TRUE;
}
#endif
