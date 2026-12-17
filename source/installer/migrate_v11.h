/* Only the signed-off v1.1 release binary can be retired. Run as the original
 * user, after Setup has installed and checked the new payload. No directory
 * deletion, process termination, permanent-delete fallback or startup creation. */
#include <bcrypt.h>
#include <tlhelp32.h>
#include <strsafe.h>
#include <string.h>

#define OLD_EXE_SHA256 "3ecb90531bf95789db9342fffc3a71d241e7ee2d3e33db9d9fc753bebdaefe1f"
#define OLD_EXE_SIZE 103027200u
enum { V11_OK = 20, V11_IN_USE, V11_UNVERIFIED, V11_KEEP, V11_RECYCLED };

static BOOL matches_digest(HANDLE file, const char *expected) {
    BCRYPT_ALG_HANDLE provider = NULL;
    BCRYPT_HASH_HANDLE hash = NULL;
    BYTE bytes[65536], digest[32];
    const char digits[] = "0123456789abcdef";
    BOOL result = FALSE;
    DWORD count;
    if (BCryptOpenAlgorithmProvider(&provider, BCRYPT_SHA256_ALGORITHM, NULL, 0) < 0 ||
        BCryptCreateHash(provider, &hash, NULL, 0, NULL, 0, 0) < 0) goto done;
    for (;;) {
        if (!ReadFile(file, bytes, sizeof(bytes), &count, NULL)) goto done;
        if (!count) break;
        if (BCryptHashData(hash, bytes, count, 0) < 0) goto done;
    }
    if (BCryptFinishHash(hash, digest, sizeof(digest), 0) < 0) goto done;
    for (unsigned i = 0; i < sizeof(digest); ++i) {
        if (digits[digest[i] >> 4] != expected[2*i] ||
            digits[digest[i] & 15] != expected[2*i+1]) goto done;
    }
    result = TRUE;
done:
    if (hash) BCryptDestroyHash(hash);
    if (provider) BCryptCloseAlgorithmProvider(provider, 0);
    return result;
}

/* Reject aliases, drive-relative names, streams, remote paths, junctions,
 * hard links and project backup folders. Never follow a link for recycling. */
static HANDLE verified_exe(const wchar_t *path, BOOL previous, BOOL remove) {
    size_t n = wcslen(path);
    if (n < 8 || n >= MAX_PATH || path[1] != L':' || path[2] != L'\\' ||
        wcspbrk(path+2, L"/:\"?*") || lstrcmpiW(path+n-4, L".exe")) return NULL;
    wchar_t drive[] = {path[0], L':', L'\\', 0};
    if (GetDriveTypeW(drive) != DRIVE_FIXED) return NULL;
#ifdef ATLAS_TEST_ONLY
    if (_wcsnicmp(path, TEST_SCOPE L"\\", wcslen(TEST_SCOPE)+1)) return NULL;
#endif
    if (previous) {
        wchar_t lower[MAX_PATH];
        lstrcpynW(lower, path, MAX_PATH);
        CharLowerBuffW(lower, (DWORD)n);
        if (wcsstr(lower, L"\\backup\\") || wcsstr(lower, L"\\backups\\") ||
            wcsstr(lower, L"\\archive\\") || wcsstr(lower, L"\\archives\\") ||
            wcsstr(lower, L"\\备份\\") || wcsstr(lower, L"\\存档\\") ||
            wcsstr(lower, L"\\lol skin information searching\\v1.1\\"))
            return NULL;
    } else if (lstrcmpiW(wcsrchr(path,L'\\')+1,L"SkinAtlas.exe")) return NULL;
    HANDLE h = CreateFileW(path, GENERIC_READ | (remove ? DELETE : 0), FILE_SHARE_READ,
            NULL, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT | FILE_FLAG_SEQUENTIAL_SCAN, NULL);
    if (h == INVALID_HANDLE_VALUE) return NULL;
    wchar_t real[MAX_PATH+8];
    BY_HANDLE_FILE_INFORMATION info;
    DWORD got = GetFinalPathNameByHandleW(h, real, ARRAYSIZE(real), FILE_NAME_NORMALIZED);
    if (got != n+4 || wcsncmp(real, L"\\\\?\\", 4) || lstrcmpiW(real+4, path) ||
        !GetFileInformationByHandle(h, &info) || info.nNumberOfLinks != 1 ||
        (info.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT |
                                  FILE_ATTRIBUTE_OFFLINE | FILE_ATTRIBUTE_SYSTEM)) ||
        info.nFileSizeHigh || (previous && info.nFileSizeLow != OLD_EXE_SIZE) ||
        !matches_digest(h, previous ? OLD_EXE_SHA256 : NEW_EXE_SHA256)) {
        CloseHandle(h);
        return NULL;
    }
    return h;
}

static BOOL running_v11(const wchar_t *path) {
    const wchar_t *name = wcsrchr(path, L'\\') + 1;
    HANDLE list = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (list == INVALID_HANDLE_VALUE) return TRUE;
    PROCESSENTRY32W entry = {0};
    entry.dwSize = sizeof(entry);
    BOOL busy = FALSE;
    for (BOOL ok = Process32FirstW(list, &entry); ok; ok = Process32NextW(list, &entry)) {
        if (lstrcmpiW(name, entry.szExeFile)) continue;
        HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, entry.th32ProcessID);
        if (!process) continue;
        wchar_t program[MAX_PATH];
        DWORD size = ARRAYSIZE(program);
        busy = QueryFullProcessImageNameW(process, 0, program, &size) && !lstrcmpiW(path, program);
        CloseHandle(process);
        if (busy) break;
    }
    CloseHandle(list);
    return busy;
}

/* Change only shortcuts whose raw destination exactly names the selected
 * executable. Do not resolve missing links, invoke them or rewrite arguments. */
static BOOL redirect_shortcut(const wchar_t *file, const wchar_t *old, const wchar_t *app) {
    IShellLinkW *link = NULL;
    IPersistFile *store = NULL;
    wchar_t target[MAX_PATH], icon[MAX_PATH], folder[MAX_PATH];
    int index = 0;
    BOOL ok = TRUE;
    if (FAILED(CoCreateInstance(&CLSID_ShellLink, NULL, CLSCTX_INPROC_SERVER,
                                &IID_IShellLinkW, (void **)&link))) return FALSE;
    if (FAILED(IShellLinkW_QueryInterface(link, &IID_IPersistFile, (void **)&store)) ||
        FAILED(IPersistFile_Load(store, file, STGM_READ)) ||
        IShellLinkW_GetPath(link, target, ARRAYSIZE(target), NULL, SLGP_RAWPATH) != S_OK ||
        lstrcmpiW(target, old)) goto done;
    ok = FALSE;
    StringCchCopyW(folder, ARRAYSIZE(folder), app);
    *wcsrchr(folder, L'\\') = 0;
    if (FAILED(IShellLinkW_SetPath(link, app)) || FAILED(IShellLinkW_SetWorkingDirectory(link, folder))) goto done;
    if (IShellLinkW_GetIconLocation(link, icon, ARRAYSIZE(icon), &index) == S_OK &&
        !lstrcmpiW(icon, old) && FAILED(IShellLinkW_SetIconLocation(link, app, 0))) goto done;
    ok = SUCCEEDED(IPersistFile_Save(store, file, TRUE));
done:
    if (store) IPersistFile_Release(store);
    IShellLinkW_Release(link);
    return ok;
}

static BOOL redirect_links(const wchar_t *old, const wchar_t *app) {
#ifdef ATLAS_TEST_ONLY
    const wchar_t *dirs[] = {TEST_SCOPE L"\\Desktop", TEST_SCOPE L"\\Menu", TEST_SCOPE L"\\Startup"};
#else
    const int dirs[] = {CSIDL_DESKTOPDIRECTORY, CSIDL_PROGRAMS, CSIDL_STARTUP};
#endif
    for (unsigned i=0; i<ARRAYSIZE(dirs); ++i) {
        wchar_t dir[MAX_PATH], path[MAX_PATH];
#ifdef ATLAS_TEST_ONLY
        StringCchCopyW(dir, ARRAYSIZE(dir), dirs[i]);
#else
        if (SHGetFolderPathW(NULL, dirs[i] | CSIDL_FLAG_DONT_VERIFY, NULL, SHGFP_TYPE_CURRENT, dir) != S_OK ||
            dir[1] != L':') continue;
#endif
        wchar_t root[] = {dir[0], L':', L'\\', 0};
        if (GetDriveTypeW(root) != DRIVE_FIXED || GetFileAttributesW(dir) == INVALID_FILE_ATTRIBUTES ||
            (GetFileAttributesW(dir) & FILE_ATTRIBUTE_REPARSE_POINT) ||
            FAILED(StringCchPrintfW(path, ARRAYSIZE(path), L"%ls\\*.lnk", dir))) continue;
        WIN32_FIND_DATAW row;
        HANDLE it = FindFirstFileW(path, &row);
        if (it == INVALID_HANDLE_VALUE) continue;
        BOOL ok=TRUE;
        do {
            if (row.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT |
                                       FILE_ATTRIBUTE_OFFLINE)) continue;
            if (FAILED(StringCchPrintfW(path, ARRAYSIZE(path), L"%ls\\%ls", dir, row.cFileName))) continue;
            if (!redirect_shortcut(path, old, app)) { ok=FALSE; break; }
        } while (FindNextFileW(it, &row));
        FindClose(it);
        if (!ok) return FALSE;
    }
    return TRUE;
}

/* The portable program never registers autostart. Respect a user's existing
 * direct Run entry, without adding startup items or editing wrapper commands. */
static BOOL redirect_startup(const wchar_t *old, const wchar_t *app) {
#ifdef ATLAS_TEST_ONLY
    (void)old; (void)app;
    return TRUE;
#else
    const wchar_t *run = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
    HKEY key;
    LSTATUS status = RegOpenKeyExW(HKEY_CURRENT_USER, run, 0, KEY_QUERY_VALUE, &key);
    if (status != ERROR_SUCCESS) return status == ERROR_FILE_NOT_FOUND;
    BOOL ok = TRUE;
    for (DWORD i=0;;i++) {
        wchar_t name[512], value[4096], replacement[4096];
        DWORD chars=ARRAYSIZE(name), bytes=sizeof(value)-sizeof(wchar_t), kind;
        status = RegEnumValueW(key, i, name, &chars, NULL, &kind, (BYTE *)value, &bytes);
        if (status == ERROR_NO_MORE_ITEMS) break;
        if (status == ERROR_MORE_DATA) continue;
        if (status != ERROR_SUCCESS) { ok=FALSE; break; }
        if ((kind != REG_SZ && kind != REG_EXPAND_SZ) || bytes % sizeof(wchar_t)) continue;
        value[bytes/sizeof(wchar_t)]=0;
        BOOL quote = value[0] == L'"';
        const wchar_t *start = value + (quote ? 1 : 0);
        if (_wcsnicmp(start, old, wcslen(old))) continue;
        const wchar_t *rest=start+wcslen(old);
        if (quote && *rest++ != L'"') continue;
        if (*rest && *rest != L' ' && *rest != L'\t') continue;
        if (FAILED(StringCchPrintfW(replacement, ARRAYSIZE(replacement), L"\"%ls\"%ls", app, rest))) {
            ok=FALSE; break;
        }
        HKEY writable;
        if (RegOpenKeyExW(HKEY_CURRENT_USER, run, 0, KEY_QUERY_VALUE | KEY_SET_VALUE, &writable) != ERROR_SUCCESS) {
            ok=FALSE; break;
        }
        wchar_t check[4096];
        DWORD len=sizeof(check), type;
        ok=RegQueryValueExW(writable,name,NULL,&type,(BYTE *)check,&len)==ERROR_SUCCESS &&
            type==kind && len==bytes && !memcmp(check,value,bytes) &&
            RegSetValueExW(writable,name,0,kind,(BYTE *)replacement,
                            (DWORD)(wcslen(replacement)+1)*sizeof(wchar_t))==ERROR_SUCCESS;
        RegCloseKey(writable);
        if (!ok) break;
    }
    RegCloseKey(key);
    return ok;
#endif
}

/* Keep the verified file protected against writes and replacement until the
 * shell has queued the one item. There is deliberately no DeleteFile path. */
static BOOL recycle_v11(const wchar_t *path, HANDLE verified) {
#ifdef ATLAS_TEST_ONLY
    wchar_t destination[MAX_PATH+16];
    StringCchPrintfW(destination, ARRAYSIZE(destination), L"%ls.recycled", path);
    CloseHandle(verified);
    return MoveFileW(path, destination);
#else
    IShellItem *item = NULL;
    IFileOperation *op = NULL;
    BOOL aborted = TRUE, ok = FALSE;
    const DWORD flags = FOFX_RECYCLEONDELETE | FOFX_EARLYFAILURE | FOFX_NOCOPYHOOKS |
                        FOF_NORECURSION | FOF_SILENT | FOF_NOCONFIRMATION | FOF_NOERRORUI;
    if (FAILED(SHCreateItemFromParsingName(path, NULL, &IID_IShellItem, (void **)&item)) ||
        FAILED(CoCreateInstance(&CLSID_FileOperation, NULL, CLSCTX_INPROC_SERVER,
                                &IID_IFileOperation, (void **)&op)) ||
        FAILED(IFileOperation_SetOperationFlags(op, flags)) ||
        FAILED(IFileOperation_DeleteItem(op, item, NULL))) goto done;
    CloseHandle(verified);
    verified = NULL;
    ok = SUCCEEDED(IFileOperation_PerformOperations(op)) &&
         SUCCEEDED(IFileOperation_GetAnyOperationsAborted(op, &aborted)) && !aborted &&
         GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES && GetLastError() == ERROR_FILE_NOT_FOUND;
done:
    if (verified) CloseHandle(verified);
    if (op) IFileOperation_Release(op);
    if (item) IShellItem_Release(item);
    return ok;
#endif
}

static int migrate_v11(const wchar_t *old, const wchar_t *app) {
    HANDLE file = verified_exe(old, TRUE, app != NULL);
    if (!file) return V11_UNVERIFIED;
    int result = V11_KEEP;
    if (running_v11(old)) { result = V11_IN_USE; goto done; }
    if (!app) { result = V11_OK; goto done; }
    HANDLE installed = verified_exe(app, FALSE, FALSE);
    if (!installed) goto done;
    if (SUCCEEDED(CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE))) {
        if (redirect_links(old, app) && redirect_startup(old, app) && !running_v11(old)) {
            if (recycle_v11(old, file)) result = V11_RECYCLED;
            file = NULL;
        }
        CoUninitialize();
    }
    CloseHandle(installed);
done:
    if (file) CloseHandle(file);
    return result;
}
