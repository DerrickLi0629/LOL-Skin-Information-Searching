/* Temporary, user-context shell helper for Setup. Never installed with the app.
 * Explorer extensions run in this process only. A slow extension must not hold
 * the installation wizard open. There is no operation for removing a pin. */
#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#ifndef UNICODE
#define UNICODE
#endif
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <shellapi.h>
#include <wchar.h>
#include "binding.h"
#include "migrate_v11.h"

enum { UNKNOWN = 0, AVAILABLE = 1, PINNED = 2, TIMED_OUT = 3, REQUESTED = 4 };
typedef struct {
    const wchar_t *path;
    BOOL request;
#ifdef ATLAS_TEST_ONLY
    BOOL stall;
#endif
} Options;

/* Only handle the exact app launcher or executable supplied by Setup. */
static BOOL known_target(const wchar_t *path) {
    if (!path || wcslen(path) < 4 || path[1] != L':' || path[2] != L'\\') return FALSE;
    const wchar_t *name = wcsrchr(path, L'\\');
    return name && (!lstrcmpiW(name + 1, L"英雄联盟皮肤图鉴.lnk") ||
                    !lstrcmpiW(name + 1, L"SkinAtlas.exe"));
}

static DWORD inspect(const wchar_t *path) {
    IShellItem *item = NULL;
    IContextMenu *menu = NULL;
    HMENU popup = NULL;
    DWORD result = UNKNOWN;
    if (FAILED(SHCreateItemFromParsingName(path, NULL, &IID_IShellItem, (void **)&item))) goto done;
    if (FAILED(IShellItem_BindToHandler(item, NULL, &BHID_SFUIObject,
                                        &IID_IContextMenu, (void **)&menu))) goto done;
    popup = CreatePopupMenu();
    if (!popup || FAILED(IContextMenu_QueryContextMenu(menu, popup, 0, 1, 0x7FFF, CMF_NORMAL))) goto done;
    int count = GetMenuItemCount(popup);
    for (int n = 0; n < count; ++n) {
        UINT id = GetMenuItemID(popup, n);
        wchar_t verb[128] = {0};
        if (!id || id > 0x7FFF) continue;
        if (FAILED(IContextMenu_GetCommandString(menu, id - 1, GCS_VERBW, NULL,
                                                  (char *)verb, ARRAYSIZE(verb) - 1))) continue;
        if (!lstrcmpiW(verb, L"UnpinFromStartScreen") || !lstrcmpiW(verb, L"StartUnpin")) {
            result = PINNED;
            goto done;
        }
        if (!lstrcmpiW(verb, L"PinToStartScreen") &&
            !(GetMenuState(popup, id, MF_BYCOMMAND) & (MF_DISABLED | MF_GRAYED))) {
            result = AVAILABLE;
            break;
        }
    }
done:
    if (popup) DestroyMenu(popup);
    if (menu) IContextMenu_Release(menu);
    if (item) IShellItem_Release(item);
    return result;
}

static DWORD WINAPI query_thread(void *argument) {
    Options *args = (Options *)argument;
#ifdef ATLAS_TEST_ONLY
    if (args->stall) Sleep(12000);
#endif
    if (FAILED(CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE))) return UNKNOWN;
    DWORD state = UNKNOWN;
#ifndef ATLAS_TEST_ONLY
    if (args->request) {
        /* Address only the explicit Windows verb. Never run a default or toggle action.
           Do not wait for unrelated menu extensions to enumerate before requesting. */
        SHELLEXECUTEINFOW action = {0};
        action.cbSize = sizeof(action);
        action.fMask = SEE_MASK_INVOKEIDLIST | SEE_MASK_FLAG_NO_UI | SEE_MASK_NOASYNC;
        action.lpFile = args->path;
        action.lpVerb = L"PinToStartScreen";
        action.nShow = SW_SHOWNORMAL;
        if (ShellExecuteExW(&action)) {
            state = REQUESTED;
            for (int retry = 0; retry < 4; ++retry) {
                Sleep(145);
                if (inspect(args->path) == PINNED) {
                    state = PINNED;
                    break;
                }
            }
        }
    } else
#endif
        state = inspect(args->path);
    CoUninitialize();
    return state;
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE previous, LPWSTR line, int show) {
    (void)instance; (void)previous; (void)line; (void)show;
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
    SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32 | LOAD_LIBRARY_SEARCH_APPLICATION_DIR);
    int argc = 0;
    LPWSTR *argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (!argv) return UNKNOWN;
    if ((argc == 3 && !lstrcmpW(argv[1], L"--check-v11")) ||
        (argc == 4 && !lstrcmpW(argv[1], L"--migrate-v11"))) {
        int result = migrate_v11(argv[2], argc == 4 ? argv[3] : NULL);
        LocalFree(argv);
        return result;
    }
    if (argc != 3 || !known_target(argv[2])) return UNKNOWN;
    Options opts = {0};
    opts.path = argv[2];
#ifndef ATLAS_TEST_ONLY
    if (!lstrcmpW(argv[1], L"--pin")) opts.request = TRUE;
#else
    if (!lstrcmpW(argv[1], L"--test-timeout")) opts.stall = TRUE;
#endif
    else if (lstrcmpW(argv[1], L"--status")) return UNKNOWN;
    HANDLE thread = CreateThread(NULL, 0, query_thread, &opts, 0, NULL);
    if (!thread) return UNKNOWN;
    DWORD result = UNKNOWN;
    DWORD waited = WaitForSingleObject(thread, opts.request ? 3200 : 1100);
    if (waited != WAIT_OBJECT_0) {
        /* Stop only this disposable process, never Explorer or a third-party process. */
        TerminateProcess(GetCurrentProcess(), TIMED_OUT);
        return TIMED_OUT;
    }
    GetExitCodeThread(thread, &result);
    CloseHandle(thread);
    LocalFree(argv);
    return (int)result;
}
