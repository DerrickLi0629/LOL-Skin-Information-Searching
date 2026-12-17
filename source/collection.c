#include <winsock2.h>
#include "collection.h"
#include <iphlpapi.h>
#include <shellapi.h>
#include <tlhelp32.h>
#include <wincrypt.h>
#include <winhttp.h>
#include <inttypes.h>
#include <stddef.h>
#include <stdio.h>
#include <wchar.h>
#include "client_json.h"
#include "runtime/paths.h"

#define MAX_CLIENT_PROCESSES 32
#define MAX_RESPONSE (8u * 1024u * 1024u)

typedef struct {
    DWORD pid;
    wchar_t image[1024];
} ClientProcess;

typedef struct {
    DWORD pid, port;
    wchar_t token[128];
} LocalClient;

typedef struct {
    HINTERNET session, connection;
    DWORD port, owner;
    wchar_t auth[256];
} ClientConnection;

static BOOL safeKey(const char *key) {
    size_t length = 0;
    for (; key[length] && length < PROFILE_KEY - 1; length++) {
        unsigned char c = key[length];
        if (!isalnum(c) && c != '-' && c != '_') return FALSE;
    }
    return length && !key[length];
}

static BOOL profilePath(const char *key, wchar_t *path, size_t size) {
    if (!userDataDirectory(path,size,TRUE) || wcslen(path)+PROFILE_KEY+32>=size) return FALSE;
    wcscat(path, L"\\");
    if (!key) return TRUE;
    if (!safeKey(key)) return FALSE;
    size_t end = wcslen(path);
    for (size_t i = 0; key[i]; i++) path[end++] = (unsigned char)key[i];
    path[end] = 0;
    wcscat(path, L".skins-v1");
    return TRUE;
}

static int compareIds(const void *a, const void *b) {
    unsigned x = *(const unsigned *)a, y = *(const unsigned *)b;
    return (x > y) - (x < y);
}

BOOL collectionContains(const Collection *collection, unsigned id) {
    return bsearch(&id, collection->ids, collection->count, sizeof(id), compareIds) != NULL;
}

static BOOL saveCollection(const Collection *collection) {
    wchar_t path[1024], temporary[1060];
    if (!profilePath(collection->account.key, path, 1024)) return FALSE;
    swprintf(temporary, 1060, L"%ls.%lu.%llu.tmp", path, (unsigned long)GetCurrentProcessId(),
             (unsigned long long)GetTickCount64());
    HANDLE file = CreateFileW(temporary, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return FALSE;
    DWORD written = 0, size = (DWORD)(offsetof(Collection, ids) + collection->count * sizeof(unsigned));
    BOOL ok = WriteFile(file, collection, size, &written, NULL) && written == size && FlushFileBuffers(file);
    CloseHandle(file);
    if (ok) ok = MoveFileExW(temporary, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
    if (!ok) DeleteFileW(temporary);
    return ok;
}

BOOL loadCollection(const char *key, Collection *collection) {
    wchar_t path[1024];
    if (!profilePath(key, path, 1024)) return FALSE;
    HANDLE file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, NULL,
                              OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return FALSE;
    DWORD bytes = 0;
    BOOL ok = ReadFile(file, collection, sizeof(*collection), &bytes, NULL) && bytes == GetFileSize(file, NULL);
    CloseHandle(file);
    if (!ok || bytes < offsetof(Collection, ids) || collection->count > MAX_OWNED_SKINS ||
        bytes != offsetof(Collection, ids) + collection->count * sizeof(unsigned) ||
        !memchr(collection->account.key, 0, PROFILE_KEY) || strcmp(collection->account.key, key) ||
        !wmemchr(collection->account.name, 0, PROFILE_NAME) || !collection->account.name[0]) return FALSE;
    for (unsigned i = 0; i < collection->count; i++) {
        if (!collection->ids[i] || (i && collection->ids[i - 1] >= collection->ids[i])) return FALSE;
    }
    collection->count = keepStandardSkinIds(collection->ids, collection->count);
    return TRUE;
}

unsigned listCollections(Account *accounts, unsigned capacity) {
    wchar_t pattern[1024];
    if (!capacity || !profilePath(NULL, pattern, 1024)) return 0;
    wcscat(pattern, L"*.skins-v1");
    WIN32_FIND_DATAW entry;
    HANDLE scan = FindFirstFileW(pattern, &entry);
    if (scan == INVALID_HANDLE_VALUE) return 0;
    FILETIME *times = calloc(capacity, sizeof(*times));
    if (!times) { FindClose(scan); return 0; }
    unsigned count = 0;
    do {
        wchar_t *suffix = wcsrchr(entry.cFileName, L'.');
        if (!suffix || suffix - entry.cFileName >= PROFILE_KEY) continue;
        char key[PROFILE_KEY] = {0};
        for (wchar_t *p = entry.cFileName; p < suffix; p++) {
            if (*p > 127 || *p == 0) { key[0] = 0; break; }
            key[p - entry.cFileName] = (char)*p;
        }
        if (!safeKey(key)) continue;
        unsigned position = 0;
        while (position < count && CompareFileTime(&times[position], &entry.ftLastWriteTime) >= 0) position++;
        if (position == capacity) continue;
        Collection collection = {0};
        if (!loadCollection(key, &collection)) continue;
        if (count < capacity) count++;
        memmove(accounts + position + 1, accounts + position, (count - position - 1) * sizeof(*accounts));
        memmove(times + position + 1, times + position, (count - position - 1) * sizeof(*times));
        accounts[position] = collection.account;
        times[position] = entry.ftLastWriteTime;
    } while (FindNextFileW(scan, &entry));
    FindClose(scan);
    free(times);
    return count;
}

static unsigned findProcesses(ClientProcess *processes) {
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) return 0;
    PROCESSENTRY32W process = {.dwSize = sizeof(process)};
    unsigned count = 0;
    if (Process32FirstW(snapshot, &process)) do {
        if (_wcsicmp(process.szExeFile, L"LeagueClientUx.exe") &&
            _wcsicmp(process.szExeFile, L"LeagueClient.exe")) continue;
        HANDLE handle = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, process.th32ProcessID);
        if (!handle) continue;
        DWORD size = 1024;
        if (QueryFullProcessImageNameW(handle, 0, processes[count].image, &size))
            processes[count++].pid = process.th32ProcessID;
        CloseHandle(handle);
    } while (count < MAX_CLIENT_PROCESSES && Process32NextW(snapshot, &process));
    CloseHandle(snapshot);
    return count;
}

static BOOL parsePort(const wchar_t *value, DWORD *port) {
    wchar_t *end = NULL;
    unsigned long n = wcstoul(value, &end, 10);
    if (!n || n > 65535 || *end) return FALSE;
    *port = (DWORD)n;
    return TRUE;
}

static BOOL copyToken(LocalClient *client, const wchar_t *source) {
    size_t n = wcslen(source);
    if (!n || n >= sizeof(client->token) / sizeof(*client->token)) return FALSE;
    for (size_t i = 0; i < n; i++) {
        wchar_t c = source[i];
        if (c < 33 || c > 126 || c == L':') return FALSE;
    }
    memcpy(client->token, source, (n + 1) * sizeof(*source));
    return TRUE;
}

static BOOL fromLockfile(const ClientProcess *process, LocalClient *client) {
    wchar_t path[1024];
    wcscpy(path, process->image);
    wchar_t *slash = wcsrchr(path, L'\\');
    if (!slash || slash - path > 1000) return FALSE;
    wcscpy(slash + 1, L"lockfile");
    HANDLE file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                              NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return FALSE;
    char contents[512];
    DWORD size = 0;
    BOOL ok = ReadFile(file, contents, sizeof(contents) - 1, &size, NULL);
    CloseHandle(file);
    if (!ok || !size || size == sizeof(contents) - 1) return FALSE;
    contents[size] = 0;
    contents[strcspn(contents, "\r\n")] = 0;
    char *fields[5] = {contents};
    for (int i = 1; i < 5; i++) {
        fields[i] = strchr(fields[i - 1], ':');
        if (!fields[i]) return FALSE;
        *fields[i]++ = 0;
    }
    if (strcmp(fields[4], "https") ||
        (_stricmp(fields[0], "LeagueClient") && _stricmp(fields[0], "LeagueClientUx"))) return FALSE;
    char *end;
    unsigned long pid = strtoul(fields[1], &end, 10);
    if (!pid || *end) return FALSE;
    unsigned long port = strtoul(fields[2], &end, 10);
    if (!port || port > 65535 || *end) return FALSE;
    wchar_t token[128];
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, fields[3], -1, token, 128) ||
        !copyToken(client, token)) return FALSE;
    SecureZeroMemory(contents, sizeof(contents));
    SecureZeroMemory(token, sizeof(token));
    client->pid = (DWORD)pid;
    client->port = (DWORD)port;
    return TRUE;
}

/* Some launchers supply the local API details only as arguments to LeagueClientUx. */
static BOOL fromProcessArguments(const ClientProcess *process, LocalClient *client) {
    const wchar_t *filename = wcsrchr(process->image, L'\\');
    if (!filename || _wcsicmp(filename + 1, L"LeagueClientUx.exe")) return FALSE;
    typedef LONG (NTAPI *QueryProcess)(HANDLE, ULONG, PVOID, ULONG, PULONG);
    union { FARPROC raw; QueryProcess query; } function;
    function.raw = GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQueryInformationProcess");
    if (!function.raw) return FALSE;
    HANDLE handle = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, process->pid);
    if (!handle) return FALSE;
    union {
        struct { USHORT length, maximum; PWSTR buffer; } text;
        wchar_t room[32768];
    } arguments;
    const ULONG commandLineInformation = 60;
    LONG status = function.query(handle, commandLineInformation, &arguments, sizeof(arguments), NULL);
    CloseHandle(handle);
    BOOL ok = FALSE;
    if (status >= 0) {
        uintptr_t start = (uintptr_t)arguments.text.buffer, begin = (uintptr_t)&arguments;
        size_t length = arguments.text.length;
        if (start >= begin && start - begin <= sizeof(arguments) - sizeof(wchar_t) &&
            !(length % sizeof(wchar_t)) && length <= sizeof(arguments) - (start - begin) - sizeof(wchar_t)) {
            arguments.text.buffer[length / sizeof(wchar_t)] = 0;
            int count = 0;
            wchar_t **argv = CommandLineToArgvW(arguments.text.buffer, &count);
            if (argv) {
                const wchar_t port[] = L"--app-port=", token[] = L"--remoting-auth-token=";
                for (int i = 1; i < count; i++) {
                    if (!wcsncmp(argv[i], port, ARRAYSIZE(port) - 1))
                        parsePort(argv[i] + ARRAYSIZE(port) - 1, &client->port);
                    if (!wcsncmp(argv[i], token, ARRAYSIZE(token) - 1))
                        copyToken(client, argv[i] + ARRAYSIZE(token) - 1);
                }
                for (int i = 0; i < count; i++) SecureZeroMemory(argv[i], wcslen(argv[i]) * sizeof(wchar_t));
                LocalFree(argv);
                client->pid = process->pid;
                ok = client->port && client->token[0];
            }
        }
    }
    SecureZeroMemory(&arguments, sizeof(arguments));
    return ok;
}

/* The API uses a local certificate. Accept it only on a verified local client listener. */
static DWORD listenerOwner(DWORD port) {
    DWORD bytes = 0;
    GetExtendedTcpTable(NULL, &bytes, FALSE, AF_INET, TCP_TABLE_OWNER_PID_LISTENER, 0);
    MIB_TCPTABLE_OWNER_PID *table = malloc(bytes);
    if (!table) return 0;
    DWORD owner = 0;
    if (!GetExtendedTcpTable(table, &bytes, FALSE, AF_INET, TCP_TABLE_OWNER_PID_LISTENER, 0)) {
        for (DWORD i = 0; i < table->dwNumEntries; i++) {
            MIB_TCPROW_OWNER_PID *row = &table->table[i];
            DWORD local = row->dwLocalAddr;
            DWORD p = ((row->dwLocalPort & 255) << 8) | ((row->dwLocalPort >> 8) & 255);
            if (p != port) continue;
            if (local == 0x0100007F) { owner = row->dwOwningPid; break; }
            if (!local) owner = row->dwOwningPid;
        }
    }
    free(table);
    return owner;
}

static BOOL validListener(DWORD owner, DWORD clientPid, const ClientProcess *processes, unsigned count) {
    const wchar_t *client = NULL, *listener = NULL;
    for (unsigned i = 0; i < count; i++) {
        if (processes[i].pid == clientPid) client = processes[i].image;
        if (processes[i].pid == owner) listener = processes[i].image;
    }
    if (!client || !listener) return FALSE;
    const wchar_t *a = wcsrchr(client, L'\\'), *b = wcsrchr(listener, L'\\');
    if (!a || !b) return FALSE;
    size_t length = (size_t)(a - client);
    return (size_t)(b - listener) == length && !_wcsnicmp(client, listener, length);
}

static BOOL openConnection(ClientConnection *connection, const LocalClient *client, DWORD owner) {
    *connection = (ClientConnection){.port = client->port, .owner = owner};
    wchar_t secret[140], encoded[220];
    char ascii[140];
    swprintf(secret, ARRAYSIZE(secret), L"riot:%ls", client->token);
    int count = WideCharToMultiByte(CP_UTF8, 0, secret, -1, ascii, sizeof(ascii), NULL, NULL);
    DWORD length = ARRAYSIZE(encoded);
    BOOL ok = count && CryptBinaryToStringW((BYTE *)ascii, (DWORD)count - 1,
                                            CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF, encoded, &length);
    if (ok) swprintf(connection->auth, ARRAYSIZE(connection->auth), L"Authorization: Basic %ls\r\n", encoded);
    SecureZeroMemory(secret, sizeof(secret));
    SecureZeroMemory(ascii, sizeof(ascii));
    SecureZeroMemory(encoded, sizeof(encoded));
    if (!ok) return FALSE;
    connection->session = WinHttpOpen(L"LOL Skin Information Searching/1.1", WINHTTP_ACCESS_TYPE_NO_PROXY,
                                       WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!connection->session) return FALSE;
    WinHttpSetTimeouts(connection->session, 1000, 1500, 3000, 3000);
    connection->connection = WinHttpConnect(connection->session, L"127.0.0.1", (INTERNET_PORT)client->port, 0);
    return connection->connection != NULL;
}

static void closeConnection(ClientConnection *connection) {
    if (connection->connection) WinHttpCloseHandle(connection->connection);
    if (connection->session) WinHttpCloseHandle(connection->session);
    SecureZeroMemory(connection, sizeof(*connection));
}

static char *clientGet(const ClientConnection *connection, const wchar_t *path) {
    if (listenerOwner(connection->port) != connection->owner) return NULL;
    HINTERNET request = WinHttpOpenRequest(connection->connection, L"GET", path, NULL,
                                           WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
    if (!request) return NULL;
    DWORD disable = WINHTTP_DISABLE_REDIRECTS | WINHTTP_DISABLE_COOKIES;
    DWORD security = SECURITY_FLAG_IGNORE_UNKNOWN_CA | SECURITY_FLAG_IGNORE_CERT_CN_INVALID;
    DWORD status = 0, statusSize = sizeof(status);
    char *body = NULL;
    if (WinHttpSetOption(request, WINHTTP_OPTION_DISABLE_FEATURE, &disable, sizeof(disable)) &&
        WinHttpSetOption(request, WINHTTP_OPTION_SECURITY_FLAGS, &security, sizeof(security)) &&
        WinHttpSendRequest(request, connection->auth, (DWORD)-1, NULL, 0, 0, 0) &&
        WinHttpReceiveResponse(request, NULL) &&
        WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                            NULL, &status, &statusSize, NULL) && status == 200) {
        size_t length = 0;
        DWORD available = 0;
        while (WinHttpQueryDataAvailable(request, &available)) {
            if (length + available > MAX_RESPONSE) break;
            char *next = realloc(body, length + available + 1);
            if (!next) break;
            body = next;
            if (!available) {
                body[length] = 0;
                if (strlen(body) == length) {
                    WinHttpCloseHandle(request);
                    return body;
                }
                break;
            }
            DWORD read = 0;
            if (!WinHttpReadData(request, body + length, available, &read) || !read) break;
            length += read;
        }
    }
    free(body);
    WinHttpCloseHandle(request);
    return NULL;
}

static BOOL readText(const Json *json, const char *field, wchar_t *out, size_t capacity) {
    out[0] = 0;
    const JsonToken *token = jsonField(json, json->tokens, field);
    if (!token || token->type != '"') return FALSE;
    size_t offset = token->first + 1, finish = token->last - 1, length = 0;
    while (offset < finish) {
        if (length + 1 >= capacity) return FALSE;
        if (json->input[offset] == '\\') {
            unsigned c = (unsigned char)json->input[++offset];
            offset++;
            if (c == 'u') {
                c = 0;
                for (int i = 0; i < 4; i++) {
                    unsigned h = (unsigned char)tolower((unsigned char)json->input[offset++]);
                    c = c * 16 + (h >= 'a' ? h - 'a' + 10 : h - '0');
                }
            } else if (c != '"' && c != '\\' && c != '/') c = ' ';
            out[length++] = c < 32 ? L' ' : (wchar_t)c;
        } else {
            size_t start = offset;
            while (offset < finish && json->input[offset] != '\\') offset++;
            int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, json->input + start,
                                        (int)(offset - start), out + length, (int)(capacity - length - 1));
            if (!n) return FALSE;
            length += (size_t)n;
        }
    }
    out[length] = 0;
    return length != 0;
}

static uint64_t currentAccount(const ClientConnection *connection, Account *account) {
    char *body = clientGet(connection, L"/lol-summoner/v1/current-summoner");
    uint64_t summoner = 0;
    if (!body) return 0;
    Json json;
    if (jsonParse(&json, body) && json.tokens->type == '{') {
        summoner = jsonUnsigned(&json, jsonField(&json, json.tokens, "summonerId"));
        const JsonToken *puuid = jsonField(&json, json.tokens, "puuid");
        size_t length = puuid && puuid->type == '"' ? puuid->last - puuid->first - 2 : 0;
        memset(account, 0, sizeof(*account));
        if (length && length < PROFILE_KEY - 24) {
            snprintf(account->key, PROFILE_KEY, "p-%.*s-%" PRIu64, (int)length,
                     body + puuid->first + 1, summoner);
            if (!safeKey(account->key)) account->key[0] = 0;
        }
        if (!account->key[0]) {
            uint64_t accountId = jsonUnsigned(&json, jsonField(&json, json.tokens, "accountId"));
            snprintf(account->key, PROFILE_KEY, "lcu-%" PRIu64 "-%" PRIu64, accountId, summoner);
        }
        wchar_t tag[32];
        if (readText(&json, "gameName", account->name, PROFILE_NAME)) {
            if (readText(&json, "tagLine", tag, ARRAYSIZE(tag)) &&
                wcslen(account->name) + wcslen(tag) + 2 <= PROFILE_NAME) {
                wcscat(account->name, L"#");
                wcscat(account->name, tag);
            }
        } else if (!readText(&json, "displayName", account->name, PROFILE_NAME) &&
                   !readText(&json, "internalName", account->name, PROFILE_NAME)) {
            swprintf(account->name, PROFILE_NAME, L"召唤师 %llu", (unsigned long long)summoner);
        }
    }
    free(json.tokens);
    free(body);
    return summoner;
}

static BOOL readInventory(const ClientConnection *connection, uint64_t summoner, Collection *collection) {
    wchar_t path[120];
    swprintf(path, ARRAYSIZE(path), L"/lol-champions/v1/inventories/%llu/skins-minimal",
             (unsigned long long)summoner);
    char *body = clientGet(connection, path);
    if (!body) return FALSE;
    Json json;
    BOOL ok = jsonParse(&json, body) && json.tokens->type == '[';
    collection->count = 0;
    if (ok) {
        for (size_t i = 1; i < json.tokens[0].next; i = json.tokens[i].next) {
            unsigned id;
            if (!jsonOwnedSkin(&json, &json.tokens[i], &id)) { ok = FALSE; break; }
            if (!id) continue;
            if (collection->count == MAX_OWNED_SKINS) { ok = FALSE; break; }
            collection->ids[collection->count++] = id;
        }
        if (ok) {
            qsort(collection->ids, collection->count, sizeof(unsigned), compareIds);
            unsigned count = 0;
            for (unsigned i = 0; i < collection->count; i++) {
                if (!count || collection->ids[i] != collection->ids[count - 1])
                    collection->ids[count++] = collection->ids[i];
            }
            collection->count = count;
        }
    }
    free(json.tokens);
    free(body);
    return ok;
}

DWORD WINAPI readClient(void *argument) {
    ClientJob *job = argument;
    /* Portable offline sessions and UI tests must not touch a running client. */
    wchar_t offline[2];
    if (GetEnvironmentVariableW(L"LOL_SKIN_SEARCH_OFFLINE", offline, 2) == 1 && *offline == L'1') {
        job->status = CLIENT_OFFLINE;
        return 0;
    }
    ClientProcess processes[MAX_CLIENT_PROCESSES];
    unsigned count = findProcesses(processes);
    job->status = count ? CLIENT_LOGIN_REQUIRED : CLIENT_OFFLINE;
    DWORD checked[MAX_CLIENT_PROCESSES * 2];
    unsigned checkedCount = 0;
    for (unsigned i = 0; i < count; i++) {
        for (int fallback = 0; fallback < 2; fallback++) {
            LocalClient client = {0};
            BOOL found = fallback ? fromProcessArguments(&processes[i], &client) : fromLockfile(&processes[i], &client);
            if (!found) continue;
            DWORD owner = listenerOwner(client.port);
            BOOL duplicate = FALSE;
            for (unsigned j = 0; j < checkedCount; j++) {
                if (checked[j] == client.port) duplicate = TRUE;
            }
            if (!duplicate && validListener(owner, client.pid, processes, count)) {
                ClientConnection connection;
                BOOL opened = openConnection(&connection, &client, owner);
                DWORD attempted = client.port;
                SecureZeroMemory(&client, sizeof(client));
                if (opened) {
                    uint64_t summoner = currentAccount(&connection, &job->collection.account);
                    // A stale lockfile can advertise the same port as the running client.
                    if (!summoner && fallback) checked[checkedCount++] = attempted;
                    if (summoner) {
                        job->status = CLIENT_CONNECTED;
                        if (job->import) {
                            Account after;
                            job->status = CLIENT_INVENTORY_ERROR;
                            if (readInventory(&connection, summoner, &job->collection) &&
                                currentAccount(&connection, &after) == summoner &&
                                !strcmp(job->collection.account.key, after.key)) {
                                job->collection.account = after;
                                GetSystemTimeAsFileTime(&job->collection.imported);
                                job->status = saveCollection(&job->collection) ? CLIENT_IMPORTED : CLIENT_SAVE_ERROR;
                            }
                        }
                        closeConnection(&connection);
                        return 0;
                    }
                }
                closeConnection(&connection);
            }
            SecureZeroMemory(&client, sizeof(client));
        }
    }
    return 0;
}
