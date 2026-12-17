/* Fixed-width, read-only library for the Windows installation. */
#define WIN32_LEAN_AND_MEAN
#define ATLAS_READER
#include <windows.h>
#include <wincrypt.h>
#include <stdint.h>
#include "paths.h"
#include "library.h"

typedef struct {
    const wchar_t *relative;
    DWORD size;
    BYTE digest[32];
} AssetSpec;

static const AssetSpec files[]={
#include "asset_manifest.h"
};
enum { CATALOG=0, SPLASH_PACK=ASSET_SPLASHES-ASSET_PORTRAITS+1 };
_Static_assert(ARRAYSIZE(files)==4,"Catalog, portraits, splashes, samples");
_Static_assert(sizeof(wchar_t)==2&&sizeof(DWORD)==4,"Windows UTF-16 catalog");
_Static_assert(DETAIL_COUNT==11,"Update catalog layout before adding a field");

typedef struct {
    BYTE magic[8];
    DWORD count,lines,rowBytes,lineBytes,tableBytes,poolBytes;
} FileHeader;
typedef struct { DWORD name,key,query; } FileLine;
typedef struct { DWORD text[12],cell[11],review[7],series[2]; } FileRow;
_Static_assert(sizeof(FileHeader)==32&&sizeof(FileLine)==12&&sizeof(FileRow)==128,
               "Unexpected padding in the catalog format");

static BYTE *maps[ARRAYSIZE(files)];
static const BYTE *imageHashes;
static const wchar_t *cells[SKIN_COUNT][DETAIL_COUNT];
Skin skins[SKIN_COUNT];
SkinLine skinLines[SKIN_LINE_COUNT];

static BOOL matchesDigest(const BYTE *data,DWORD size,const BYTE *expected) {
    DWORD length=32;
    BYTE hash[32];
    return CryptHashCertificate2(L"SHA256",0,NULL,data,size,hash,&length)&&
           length==sizeof(hash)&&!memcmp(hash,expected,sizeof(hash));
}

static BYTE *mapAsset(const AssetSpec *file) {
    wchar_t path[32768];
    if(!installedPath(path,ARRAYSIZE(path),file->relative)) return NULL;
    HANDLE input=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,
                             FILE_ATTRIBUTE_NORMAL,NULL);
    if(input==INVALID_HANDLE_VALUE) return NULL;
    LARGE_INTEGER size;
    HANDLE mapping=NULL;
    if(GetFileType(input)==FILE_TYPE_DISK&&GetFileSizeEx(input,&size)&&size.QuadPart==file->size)
        mapping=CreateFileMappingW(input,NULL,PAGE_READONLY,0,0,NULL);
    CloseHandle(input);
    if(!mapping) return NULL;
    BYTE *data=(BYTE*)MapViewOfFile(mapping,FILE_MAP_READ,0,0,file->size);
    CloseHandle(mapping);
    return data;
}

static const wchar_t *catalogString(const wchar_t *pool,DWORD count,DWORD pos) {
    /* The pool ends in NUL. Only the first unit of a whole string is valid. */
    return pos<count&&(!pos||!pool[pos-1])?pool+pos:NULL;
}

static BOOL readCatalog(const BYTE *data,DWORD bytes) {
    const FileHeader *header=(const FileHeader*)data;
    const size_t tableSize=SKIN_LINE_COUNT*sizeof(FileLine)+SKIN_COUNT*(sizeof(FileRow)+32u);
    if(bytes<sizeof(*header)+tableSize+2||memcmp(header->magic,"ATLAS01",8)||
       header->count!=SKIN_COUNT||header->lines!=SKIN_LINE_COUNT||
       header->rowBytes!=sizeof(FileRow)||header->lineBytes!=sizeof(FileLine)||
       header->tableBytes!=tableSize||header->poolBytes%2||
       header->poolBytes!=bytes-sizeof(*header)-tableSize) return FALSE;
    const FileLine *lines=(const FileLine*)(header+1);
    const FileRow *rows=(const FileRow*)(lines+SKIN_LINE_COUNT);
    const wchar_t *pool=(const wchar_t*)(data+sizeof(*header)+tableSize);
    DWORD units=header->poolBytes/sizeof(wchar_t);
    if(pool[units-1]) return FALSE;
    for(unsigned i=0;i<SKIN_LINE_COUNT;i++){
        SkinLine *line=skinLines+i;
        line->name=catalogString(pool,units,lines[i].name);
        line->key=catalogString(pool,units,lines[i].key);
        line->query=catalogString(pool,units,lines[i].query);
        if(!line->name||!line->key||!line->query||!*line->key) return FALSE;
    }
    for(unsigned i=0;i<SKIN_COUNT;i++){
        const FileRow *row=&rows[i];
        const wchar_t *t[12],*r[7];
        for(unsigned j=0;j<ARRAYSIZE(t);j++)
            if(!(t[j]=catalogString(pool,units,row->text[j]))) return FALSE;
        for(unsigned j=0;j<DETAIL_COUNT;j++)
            if(!(cells[i][j]=catalogString(pool,units,row->cell[j]))) return FALSE;
        for(unsigned j=0;j<ARRAYSIZE(r);j++)
            if(!(r[j]=catalogString(pool,units,row->review[j]))) return FALSE;
        DWORD a=row->series[0],b=row->series[1];
        if(a>SKIN_LINE_COUNT||b>SKIN_LINE_COUNT||(!a&&b)||(b&&a==b)||
           !*t[0]||wcscmp(t[0],cells[i][0])||wcslen(t[3])!=2) return FALSE;
        skins[i]=(Skin){t[0],t[1],t[2],t[3],t[4],t[5],t[6],t[7],t[8],t[9],t[10],t[11],
                        cells[i],{r[0],r[1],r[2],r[3],r[4],r[5],r[6],
                        {a?skinLines+(a-1):NULL,b?skinLines+(b-1):NULL}}};
    }
    imageHashes=(const BYTE*)(rows+SKIN_COUNT);
    return TRUE;
}

void closeLibrary(void) {
    imageHashes=NULL;
    for(unsigned i=0;i<ARRAYSIZE(maps);i++){
        if(maps[i]) UnmapViewOfFile(maps[i]);
        maps[i]=NULL;
    }
}

int openLibrary(BOOL verifyAll) {
    /* Validate the small tables before the UI can use them. The large pack
       is demand paged and each JPEG is checked before entering the decoder.
       Full verification is also available without showing a window. */
    for(unsigned i=0;i<ARRAYSIZE(files);i++){
        maps[i]=mapAsset(&files[i]);
        if(!maps[i]||((verifyAll||i!=SPLASH_PACK)&&
           !matchesDigest(maps[i],files[i].size,files[i].digest))||
           (i==CATALOG&&!readCatalog(maps[i],files[i].size))){
            closeLibrary();
            return 10+(int)i;
        }
    }
    return 0;
}

const wchar_t *libraryFileName(int status) {
    return status>=10&&status<10+(int)ARRAYSIZE(files)?files[status-10].relative:L"";
}

/* Reopen by name for the maintenance page. Do not modify the live maps or
   the catalog pointers used by the UI and the thumbnail thread. */
int verifyLibraryFiles(void) {
    for(unsigned i=0;i<ARRAYSIZE(files);i++){
        BYTE *copy=mapAsset(&files[i]);
        if(!copy) return 10+(int)i;
        BOOL valid=matchesDigest(copy,files[i].size,files[i].digest);
        UnmapViewOfFile(copy);
        if(!valid) return 10+(int)i;
    }
    return 0;
}

BYTE *assetData(UINT resource,DWORD *size) {
    *size=0;
    if(resource<ASSET_PORTRAITS||resource>ASSET_COLORS) return NULL;
    UINT i=resource-ASSET_PORTRAITS+1;
    if(maps[i]) *size=files[i].size;
    return maps[i];
}

BOOL validSplash(UINT index,const BYTE *bytes,DWORD length) {
    return index<SKIN_COUNT&&imageHashes&&matchesDigest(bytes,length,imageHashes+32u*index);
}
