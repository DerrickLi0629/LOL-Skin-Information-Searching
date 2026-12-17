#ifndef LOL_MOTION_H
#define LOL_MOTION_H
#include <stdint.h>

/* All tracks are sampled from elapsed time. Dropping a frame must never make a
   transition run longer or leave the view between states. */
enum { MOTION_FULL=1000 };
typedef struct {
    uint64_t started;
    int from,to;
    unsigned duration;
} Motion;

static inline unsigned motionPhase(uint64_t elapsed,unsigned duration) {
    if(!duration||elapsed>=duration) return MOTION_FULL;
    return (unsigned)(elapsed*MOTION_FULL/duration);
}

static inline unsigned easeOut(unsigned phase) {
    if(phase>=MOTION_FULL) return MOTION_FULL;
    unsigned left=MOTION_FULL-phase;
    return MOTION_FULL-left*left*left/(MOTION_FULL*MOTION_FULL);
}

static inline unsigned easeInOut(unsigned phase) {
    if(phase>=MOTION_FULL) return MOTION_FULL;
    return phase*phase*(3*MOTION_FULL-2*phase)/(MOTION_FULL*MOTION_FULL);
}

static inline int mixPosition(int start,int end,unsigned amount) {
    if(amount>=MOTION_FULL) return end;
    int64_t value=(int64_t)start*(MOTION_FULL-amount)+(int64_t)end*amount;
    return (int)((value+(value<0?-MOTION_FULL/2:MOTION_FULL/2))/MOTION_FULL);
}

static inline int motionDone(const Motion *track,uint64_t now) {
    return !track->duration||(now>=track->started&&now-track->started>=track->duration);
}

static inline int motionValue(const Motion *track,uint64_t now) {
    uint64_t elapsed=now>=track->started?now-track->started:0;
    return mixPosition(track->from,track->to,easeOut(motionPhase(elapsed,track->duration)));
}

static inline void retarget(Motion *track,int target,uint64_t now,unsigned duration) {
    int current=motionValue(track,now);
    *track=(Motion){now,current,target,current==target?0:duration};
}

static inline unsigned staggeredPhase(unsigned progress,unsigned delay) {
    if(progress>=MOTION_FULL) return MOTION_FULL;
    if(progress<=delay) return 0;
    return (progress-delay)*MOTION_FULL/(MOTION_FULL-delay);
}
#endif
