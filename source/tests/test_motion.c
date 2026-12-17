#include <assert.h>
#include <stdio.h>
#include <limits.h>
#include "../motion.h"

int main(void) {
    Motion t={0};
    assert(motionDone(&t,0)&&motionValue(&t,0)==0);
    retarget(&t,1000,5,200);
    assert(motionValue(&t,3)==0);
    assert(motionValue(&t,105)==875);
    int last=0;
    for(unsigned n=5;n<=205;n++){
        int x=motionValue(&t,n);
        assert(x>=last&&x<=1000);
        last=x;
    }
    assert(motionDone(&t,205)&&last==1000);
    retarget(&t,0,240,145);
    int halfway=motionValue(&t,270);
    retarget(&t,1000,270,100);
    assert(motionValue(&t,270)==halfway);
    assert(motionValue(&t,400)==1000);
    assert(motionValue(&t,UINT64_MAX)==1000);
    retarget(&t,0,400,0);
    assert(motionValue(&t,400)==0&&motionDone(&t,400));
    assert(mixPosition(INT_MIN,INT_MAX,0)==INT_MIN);
    assert(mixPosition(INT_MIN,INT_MAX,1000)==INT_MAX);
    assert(mixPosition(-50,60,500)==5);
    for(unsigned i=0;i<1000;i++) {
        assert(easeOut(i)<=easeOut(i+1));
        assert(easeInOut(i)<=easeInOut(i+1));
        assert(staggeredPhase(i,250)<=staggeredPhase(i+1,250));
    }
    assert(staggeredPhase(200,250)==0);
    assert(staggeredPhase(1000,1000)==1000);
    assert(easeInOut(500)==500);
    puts("PASS motion endpoints, reversal, reduced motion, frame skips and easing");
    return 0;
}
