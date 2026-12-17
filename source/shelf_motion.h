#ifndef LOL_SHELF_MOTION_H
#define LOL_SHELF_MOTION_H

/* The logical page changes on every input. A visible spread always contains
   at most two *complete* pages. Neither one is ever made from an interrupted
   frame. Keep one destination, never a queue of wheel ticks. */
enum { SHELF_GLIDE_MS=264,SHELF_GATHER_MS=72,SHELF_BURST_MS=112,SHELF_LOAD_MS=156,
       SHELF_EDGE_MS=18 };
typedef struct {
    int from,to,want,lead;
    unsigned elapsed,phase;
    uint64_t firstInput,lastInput,lastFrame;
    BOOL active,sliding;
} ShelfTravel;

static int shelfWheelStep(int *carry,int delta) {
    int sum=*carry+delta;
    *carry=sum%WHEEL_DELTA;
    return -(sum/WHEEL_DELTA);
}

static int shelfDestination(const ShelfGrid *g,int steps) {
    int page=g->first/g->capacity;
    return clamp(page+steps,0,g->pages-1)*g->capacity;
}

static void aimShelf(ShelfTravel *t,int first,int target,uint64_t now) {
    if(!t->active) *t=(ShelfTravel){.from=first,.to=first,.firstInput=now,.lastFrame=now};
    t->lastInput=now;
    t->want=target;
    t->active=TRUE;
}

/* A late notch can still redirect a launched turn while its entire
   incoming page is behind the gutter. Preserve the exact last offset. */
static void redirectUnseenShelf(ShelfTravel *t,uint64_t now) {
    t->lead=t->to>t->from?(int)t->elapsed:-(int)t->elapsed;
    t->to=t->from;
    t->lastFrame=now;
    t->sliding=FALSE;
}

/* Start moving on the first tick. While gathering input, only reveal
   the page gutter. An opposite notch takes this short lead-in back to
   zero without ever exposing the cancelled page. */
static void leadShelf(ShelfTravel *t,uint64_t now) {
    int reach=max(SHELF_EDGE_MS,abs(t->lead));
    int target=t->want==t->from?0:t->want>t->from?reach:-reach;
    /* Spread the lead-in over the gathering window. A cancellation
       should settle more quickly than a forward gesture starts. */
    unsigned interval=!target||target*t->lead<0?3:6;
    int step=(int)min((uint64_t)2*SHELF_EDGE_MS,(now-t->lastFrame+interval/2)/interval);
    if(step){
        t->lastFrame=now;
        t->lead+=clamp(target-t->lead,-step,step);
    }
    t->phase=easeInOut(motionPhase(abs(t->lead),SHELF_GLIDE_MS));
}

static int shelfDirection(const ShelfTravel *t) {
    return (t->sliding?t->to-t->from:t->lead)>0?1:-1;
}

/* Coalesce close notches before exposing a new title. Bound the dwell for
   a sustained gesture. Art may be decoded and composed during this time. */
static BOOL shelfCanLaunch(const ShelfTravel *t,uint64_t now) {
    return t->active&&!t->sliding&&t->want!=t->from&&
           (t->want>t->from?t->lead>=0:t->lead<=0)&&
           (now-t->lastInput>=SHELF_GATHER_MS||now-t->firstInput>=SHELF_BURST_MS);
}

static void launchShelf(ShelfTravel *t,uint64_t now) {
    t->to=t->want;
    t->elapsed=abs(t->lead);
    t->lastFrame=now;
    t->sliding=TRUE;
}

/* Reverse on the same curve, at the very pixel last presented. A further
   target in the same direction expedites this spread without replacing
   either face while it is visible. Return true at either endpoint. */
static BOOL advanceShelf(ShelfTravel *t,uint64_t now) {
    if(!t->sliding) return FALSE;
    int step=(int)min((uint64_t)SHELF_GLIDE_MS,now-t->lastFrame);
    t->lastFrame=now;
    BOOL back=t->to>t->from?t->want<=t->from:t->want>=t->from;
    if(t->want!=t->to&&t->want!=t->from) step+=step/2;
    int time=clamp((int)t->elapsed+(back?-step:step),0,SHELF_GLIDE_MS);
    t->elapsed=(unsigned)time;
    t->phase=easeInOut(motionPhase(t->elapsed,SHELF_GLIDE_MS));
    if(back?time>0:time<SHELF_GLIDE_MS) return FALSE;
    if(!back) t->from=t->to;
    t->to=t->from;
    t->lead=t->phase=0;
    t->sliding=FALSE;
    t->active=t->from!=t->want;
    t->firstInput=t->lastInput;
    return TRUE;
}

static int shelfDisplayedFirst(const ShelfTravel *t,int requested) {
    if(!t->active) return requested;
    return t->sliding&&t->phase>=MOTION_FULL/2?t->to:t->from;
}
#endif
