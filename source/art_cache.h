#ifndef LOL_ART_CACHE_H
#define LOL_ART_CACHE_H

/* Cache the decoded originals. Every destination is sampled once, including
   portrait crops, even at high DPI. The UI owns the LRU and its bitmaps.
   The decoder never holds the queue lock during WIC or GDI calls. */
enum { THUMB_LIMIT=52, THUMB_BATCH=8, THUMB_PLAN=384,
       THUMB_NONE=0,THUMB_PENDING=1,THUMB_GALLERY=2,THUMB_ROW=3,THUMBS_READY=WM_APP+3 };
typedef struct {
    int skin,width,height;
    HBITMAP bitmap;
    uint64_t used,ready;
    ArtRaster prepared;
} Thumbnail;
static Thumbnail thumbCache[THUMB_LIMIT];
static uint64_t useCounter;
static struct {
    HANDLE thread,wake;
    CRITICAL_SECTION lock;
    HWND owner;
    BOOL stopping;
    unsigned waiting,completed,planned;
    unsigned char requested[SKIN_COUNT];
    SIZE dimensions[SKIN_COUNT];
    int queue[THUMB_LIMIT],plan[THUMB_PLAN];
    Thumbnail batch[THUMB_BATCH];
} loader;

static Thumbnail makeThumbnail(int skin) {
    Thumbnail out={.skin=skin};
    const Splash *asset=findSplash(wcstoul(skins[skin].id,NULL,10));
    if(asset){
        out.bitmap=decodeSplash(asset);
        out.width=asset->width;
        out.height=asset->height;
    }
    return out;
}

/* The next gallery row has a known physical size. Pre-sample its artwork
   off the UI thread, using only immutable data. Keep the original for
   pointer zoom, changes of size and caption adjustments. */
static void prepareRaster(Thumbnail *image,SIZE size,BOOL row) {
    int w=size.cx,h=size.cy;
    if(!image->bitmap||w<=0||h<=0||(uint64_t)w*h>98304) return;
    SkinFrame frame=skinFrame(image->width,image->height,boxAt(0,0,w,h),image->skin,row?frameRow:frameCard,1000);
    BITMAP out={.bmWidth=w,.bmHeight=h,.bmWidthBytes=w*4,.bmBitsPixel=32,
                .bmBits=malloc((size_t)w*h*4)};
    if(!out.bmBits) return;
    if(sampleArtCrop(out,image->bitmap,frame.sample))
        image->prepared=(ArtRaster){w,h,frame.sample,out.bmBits};
    else free(out.bmBits);
}

static DWORD WINAPI loadThumbnails(LPVOID unused) {
    (void)unused;
    HRESULT com=CoInitializeEx(NULL,COINIT_APARTMENTTHREADED);
    for(;;){
        EnterCriticalSection(&loader.lock);
        if(loader.stopping){LeaveCriticalSection(&loader.lock);break;}
        if((!loader.waiting&&!loader.planned)||loader.completed==THUMB_BATCH){
            LeaveCriticalSection(&loader.lock);
            if(WaitForSingleObject(loader.wake,INFINITE)!=WAIT_OBJECT_0) break;
            continue;
        }
        /* The preview strip and hero overview always get the next slot.
           Scrolling only replaces the low-priority gallery queue. */
        int *queue=loader.waiting?loader.queue:loader.plan;
        unsigned *count=loader.waiting?&loader.waiting:&loader.planned;
        int skin=queue[0];
        int request=loader.requested[skin];
        SIZE size=request>=THUMB_GALLERY?loader.dimensions[skin]:(SIZE){0};
        --*count;
        memmove(queue,queue+1,sizeof(int)*(*count));
        loader.requested[skin]=THUMB_PENDING;
        LeaveCriticalSection(&loader.lock);

        Thumbnail result=makeThumbnail(skin);
        prepareRaster(&result,size,request==THUMB_ROW);
        EnterCriticalSection(&loader.lock);
        loader.batch[loader.completed++]=result;
        BOOL notify=loader.completed==1;
        LeaveCriticalSection(&loader.lock);
        if(notify) PostMessageW(loader.owner,THUMBS_READY,0,0);
    }
    if(SUCCEEDED(com)) CoUninitialize();
    return 0;
}

static void startThumbnailLoader(HWND window) {
    loader.owner=window;
    InitializeCriticalSection(&loader.lock);
    loader.wake=CreateEventW(NULL,FALSE,FALSE,NULL);
    if(loader.wake) loader.thread=CreateThread(NULL,0,loadThumbnails,NULL,0,NULL);
}

static void releaseThumbnail(Thumbnail *image) {
    if(image->bitmap) DeleteObject(image->bitmap);
    free(image->prepared.pixels);
    *image=(Thumbnail){0};
}

static void stopThumbnailLoader(void) {
    if(!loader.owner) return;
    if(loader.thread){
        EnterCriticalSection(&loader.lock);
        loader.stopping=TRUE;
        LeaveCriticalSection(&loader.lock);
        SetEvent(loader.wake);
        WaitForSingleObject(loader.thread,INFINITE);
        CloseHandle(loader.thread);
    }
    if(loader.wake) CloseHandle(loader.wake);
    DeleteCriticalSection(&loader.lock);
    for(unsigned i=0;i<loader.completed;i++) releaseThumbnail(&loader.batch[i]);
    for(unsigned i=0;i<THUMB_LIMIT;i++) releaseThumbnail(&thumbCache[i]);
    loader.owner=NULL;
    loader.thread=loader.wake=NULL;
}

static Thumbnail *cacheThumbnail(Thumbnail item) {
    unsigned victim=0;
    for(unsigned i=1;i<THUMB_LIMIT;i++)
        if(thumbCache[i].used<thumbCache[victim].used) victim=i;
    Thumbnail *slot=&thumbCache[victim];
    releaseThumbnail(slot);
    *slot=item;
    slot->used=++useCounter;
    slot->ready=motionNow();
    return slot;
}

static void refreshThumbnail(int skin);
static void receiveThumbnails(void) {
    if(!loader.thread) return;
    Thumbnail batch[THUMB_BATCH];
    EnterCriticalSection(&loader.lock);
    unsigned n=loader.completed;
    memcpy(batch,loader.batch,n*sizeof(*batch));
    for(unsigned i=0;i<n;i++) loader.requested[batch[i].skin]=THUMB_NONE;
    loader.completed=0;
    LeaveCriticalSection(&loader.lock);
    SetEvent(loader.wake);
    for(unsigned i=0;i<n;i++){
        cacheThumbnail(batch[i]);
        refreshThumbnail(batch[i].skin);
    }
}

/* Drop a stale gallery plan without disturbing a decode in flight. The
   lock covers only plain integers. Bitmap lookup/eviction is UI-only. */
static void clearThumbnailPlanLocked(void) {
    for(unsigned i=0;i<loader.planned;i++)
        loader.requested[loader.plan[i]]=THUMB_NONE;
    loader.planned=0;
}

static void planThumbnails(const int *skinsToLoad,unsigned count,const SIZE *sizes,int request) {
    if(!loader.thread) return;
    EnterCriticalSection(&loader.lock);
    clearThumbnailPlanLocked();
    for(unsigned i=0;i<count&&loader.planned<THUMB_PLAN;i++){
        int skin=skinsToLoad[i];
        if(skin<0||skin>=SKIN_COUNT||loader.requested[skin]) continue;
        loader.plan[loader.planned++]=skin;
        loader.dimensions[skin]=sizes?sizes[request==THUMB_ROW?0:i]:(SIZE){0};
        loader.requested[skin]=(unsigned char)request;
    }
    if(loader.planned) SetEvent(loader.wake);
    LeaveCriticalSection(&loader.lock);
}

/* Keep the preview strip and the detail panel queued while changing grids. */
static void cancelThumbnailPlan(void) {
    if(!loader.thread) return;
    EnterCriticalSection(&loader.lock);
    clearThumbnailPlanLocked();
    LeaveCriticalSection(&loader.lock);
}

static void cancelQueuedThumbnails(void) {
    if(!loader.thread) return;
    EnterCriticalSection(&loader.lock);
    clearThumbnailPlanLocked();
    for(unsigned i=0;i<loader.waiting;i++) loader.requested[loader.queue[i]]=THUMB_NONE;
    loader.waiting=0;
    LeaveCriticalSection(&loader.lock);
}

static Thumbnail *findThumbnail(int skin) {
    for(unsigned i=0;i<THUMB_LIMIT;i++){
        if(thumbCache[i].used&&thumbCache[i].skin==skin){
            thumbCache[i].used=++useCounter;
            return &thumbCache[i];
        }
    }
    return NULL;
}

static Thumbnail *requestThumbnail(int skin,BOOL galleryRequest) {
    if(skin<0||skin>=SKIN_COUNT||!loader.owner) return NULL;
    Thumbnail *cached=findThumbnail(skin);
    if(cached) return cached;
    if(!loader.thread) return cacheThumbnail(makeThumbnail(skin));
    EnterCriticalSection(&loader.lock);
    if(!galleryRequest&&loader.requested[skin]>=THUMB_GALLERY&&loader.waiting<THUMB_LIMIT){
        /* Promote a planned image without ever queuing the same ID twice. */
        for(unsigned i=0;i<loader.planned;i++) if(loader.plan[i]==skin){
            loader.planned--;
            memmove(loader.plan+i,loader.plan+i+1,(loader.planned-i)*sizeof(int));
            loader.requested[skin]=THUMB_NONE;
            break;
        }
    }
    if(!loader.requested[skin]){
        if(galleryRequest&&loader.planned<THUMB_PLAN){
            loader.plan[loader.planned++]=skin;
            loader.dimensions[skin]=(SIZE){0};
            loader.requested[skin]=THUMB_GALLERY;
        } else if(!galleryRequest&&loader.waiting<THUMB_LIMIT){
            loader.queue[loader.waiting++]=skin;
            loader.requested[skin]=THUMB_PENDING;
        }
        SetEvent(loader.wake);
    }
    LeaveCriticalSection(&loader.lock);
    return NULL;
}

static Thumbnail *thumbnail(int skin) {
    return requestThumbnail(skin,FALSE);
}
#endif
