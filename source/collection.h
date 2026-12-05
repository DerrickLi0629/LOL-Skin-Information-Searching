#ifndef LOL_COLLECTION_H
#define LOL_COLLECTION_H
#include <windows.h>

#define PROFILE_KEY 128
#define PROFILE_NAME 128
#define MAX_OWNED_SKINS 8192

typedef struct {
    char key[PROFILE_KEY];
    wchar_t name[PROFILE_NAME];
} Account;

typedef struct {
    Account account;
    FILETIME imported;
    unsigned count;
    unsigned ids[MAX_OWNED_SKINS];
} Collection;

typedef enum {
    CLIENT_OFFLINE, CLIENT_LOGIN_REQUIRED, CLIENT_CONNECTED,
    CLIENT_IMPORTED, CLIENT_INVENTORY_ERROR, CLIENT_SAVE_ERROR
} ClientStatus;

typedef struct {
    BOOL import;
    ClientStatus status;
    Collection collection;
} ClientJob;

DWORD WINAPI readClient(void *argument);
BOOL loadCollection(const char *key, Collection *collection);
unsigned listCollections(Account *accounts, unsigned capacity);
BOOL collectionContains(const Collection *collection, unsigned id);
#endif
