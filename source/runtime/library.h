#ifndef ATLAS_LIBRARY_H
#define ATLAS_LIBRARY_H
#include <windows.h>
#include "model.h"

enum { ASSET_PORTRAITS=401, ASSET_SPLASHES=402, ASSET_COLORS=403 };

#ifdef LOL_INSTALLED
#include "catalog_layout.h"
/* Only the initial UI thread opens/closes the maps. The decoder can read
   them concurrently until stopThumbnailLoader has joined its worker. */
int openLibrary(BOOL verifyAll);
int verifyLibraryFiles(void);
void closeLibrary(void);
const wchar_t *libraryFileName(int status);
BYTE *assetData(UINT resource,DWORD *size);
BOOL validSplash(UINT index,const BYTE *bytes,DWORD length);
#else
static inline BYTE *assetData(UINT resource,DWORD *size) {
    HMODULE app=GetModuleHandleW(NULL);
    HRSRC found=FindResourceW(app,MAKEINTRESOURCEW(resource),MAKEINTRESOURCEW(10));
    *size=found?SizeofResource(app,found):0;
    return *size?(BYTE *)LockResource(LoadResource(app,found)):NULL;
}
#endif
#endif
