#ifndef ATLAS_PATHS_H
#define ATLAS_PATHS_H
#include <windows.h>
#include <shlobj.h>
#include <wchar.h>

/* Settings and account snapshots keep the same path for every app version
   and installation scope. Never fall back to the working directory. */
static inline BOOL userDataDirectory(wchar_t *out,size_t capacity,BOOL create) {
    const wchar_t suffix[]=L"\\LOL-Skin-Information-Searching";
    if(capacity<MAX_PATH) return FALSE;
    DWORD n=GetEnvironmentVariableW(L"LOCALAPPDATA",out,(DWORD)capacity);
    if(n>=capacity) return FALSE;
    if(!n){
        if(FAILED(SHGetFolderPathW(NULL,CSIDL_LOCAL_APPDATA,NULL,SHGFP_TYPE_CURRENT,out))) return FALSE;
        n=(DWORD)wcslen(out);
    }
    if(n<3||n+ARRAYSIZE(suffix)>capacity) return FALSE;
    if(!((out[1]==L':'&&out[2]==L'\\')||(out[0]==L'\\'&&out[1]==L'\\'))) return FALSE;
    wcscat(out,suffix);
    if(!create) return TRUE;
    if(CreateDirectoryW(out,NULL)) return TRUE;
    DWORD attributes=GetFileAttributesW(out);
    return attributes!=INVALID_FILE_ATTRIBUTES&&(attributes&FILE_ATTRIBUTE_DIRECTORY)!=0;
}

/* Executable-relative paths only. 'relative' is a build-time resource name. */
static inline BOOL installedPath(wchar_t *out,size_t capacity,const wchar_t *relative) {
    DWORD n=GetModuleFileNameW(NULL,out,(DWORD)capacity);
    if(!n||n>=capacity) return FALSE;
    wchar_t *last=wcsrchr(out,L'\\');
    if(!last||(size_t)(last-out)+wcslen(relative)+2>capacity) return FALSE;
    wcscpy(last+1,relative);
    return TRUE;
}
#endif
