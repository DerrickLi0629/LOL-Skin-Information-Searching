/* Does not launch the application. */
#include <stdio.h>
#include <stdlib.h>
#include "../gallery_geometry.h"

#define CHECK(expr) do { if(!(expr)){ \
    fprintf(stderr,"gallery test failed at line %d: %s\n",__LINE__,#expr); \
    exit(1); \
} } while(0)

static void oneGrid(GalleryGrid g,int dpi,int level){
    int limit=galleryMaximum(g);
    CHECK(g.columns>=1&&g.columns<=GALLERY_MAX_COLUMNS);
    CHECK(g.pitch>0&&g.rows*g.columns>=g.count);
    CHECK(galleryHit(g,0,0,-1)==-1);
    if(g.facts||g.spread){
        CHECK(g.count<=12&&g.content<=g.height&&limit==0);
        CHECK(g.tileHeight-g.facts>=gridPx(106,dpi));
        if(g.facts) CHECK(g.facts==gridPx(37,dpi)||g.facts==gridPx(74,dpi));
    }
    if(!g.count){
        CHECK(!limit&&!galleryFirst(g,0,0)&&!galleryEnd(g,0,g.height));
        return;
    }
    int positions[]={0,limit/3,limit/2,limit>0?limit-1:0,limit};
    for(unsigned i=0;i<sizeof(positions)/sizeof(*positions);i++){
        int pos=positions[i];
        GalleryAnchor anchor=galleryAnchor(g,pos);
        CHECK(galleryRestore(g,anchor)==pos);
        int first=galleryFirst(g,pos,0);
        int end=galleryEnd(g,pos,g.height);
        CHECK(first>=0&&first<=end&&end<=g.count);
        GalleryRange visible=galleryReadingRange(g,pos);
        if(first==end) CHECK(visible.first==0&&visible.end==0);
        else {
            CHECK(visible.first>=first&&visible.first<visible.end&&visible.end<=end);
            CHECK(visible.first-first<=g.columns&&end-visible.end<=g.columns);
            CHECK(visible.first%g.columns==0);
            CHECK(visible.end==g.count||visible.end%g.columns==0);
            if(pos==0) CHECK(visible.first==0);
            if(pos==limit) CHECK(visible.end==g.count);
        }
        for(int index=first;index<end;index++){
            GalleryBox b=galleryBounds(g,index,pos);
            CHECK(b.right>b.left&&b.bottom>b.top);
            CHECK(b.left>=g.margin&&b.right<=g.width-g.margin);
            CHECK(b.top<g.height&&b.bottom>0);
            if(index%g.columns==0) CHECK(b.left==g.margin);
            if(index%g.columns==g.columns-1||(g.spread&&index+1==g.count))
                CHECK(b.right==g.width-g.margin);
            if(index%g.columns) CHECK(galleryBounds(g,index-1,pos).right+g.gap==b.left);
            if(g.facts) CHECK(galleryHit(g,pos,b.left,b.bottom-1)==index);
            GalleryBox during=galleryResizeBox(g,b,dpi,level);
            CHECK(during.left>=b.left&&during.right<=b.right);
            CHECK(during.top>=b.top&&during.bottom<=b.bottom);
            CHECK(during.right>during.left&&during.bottom>during.top);
            CHECK(abs(during.top+during.bottom-b.top-b.bottom)<=1);
            CHECK(abs(during.left+during.right-b.left-b.right)<=1);
            CHECK(during.left-b.left<=gridPx(8,dpi));
            CHECK(during.top-b.top<=gridPx(8,dpi));
            int x=(b.left+b.right)/2;
            int y=gridClamp((b.top+b.bottom)/2,0,g.height-1);
            CHECK(galleryHit(g,pos,x,y)==index);
            GalleryPin pin=galleryPinAt(g,pos,index,y);
            CHECK(pin.slot==index&&pin.fraction>=0&&pin.fraction<=GALLERY_FRACTION);
            CHECK(galleryPinScroll(g,pin,0)==pos);
            pin=galleryPinAt(g,pos,index,-1);
            CHECK(galleryPinScroll(g,pin,0)==pos);
            CHECK(galleryHit(g,pos,b.right,y)<0);
            CHECK(galleryHit(g,pos,x,b.bottom)<0);
            if(b.top>=0) CHECK(galleryHit(g,pos,b.left,b.top)==index);
        }
        if(first>0) CHECK(galleryBounds(g,first-1,pos).bottom<=0);
        if(end<g.count) CHECK(galleryBounds(g,end,pos).top>=g.height);
        int choices[]={0,g.count/2,g.count-1};
        for(unsigned k=0;k<3;k++){
            int next=galleryReveal(g,choices[k],pos);
            CHECK(next>=0&&next<=limit);
            GalleryBox b=galleryBounds(g,choices[k],next);
            if(g.height>=g.tileHeight+2*g.margin) CHECK(b.top>=0&&b.bottom<=g.height);
        }
    }
}
static void checkDensityPins(void) {
    unsigned tested=0;
    for(int dpi=96;dpi<=288;dpi+=24) for(int w=330;w<1860;w+=91){
        int width=gridPx(w,dpi),height=gridPx(610,dpi);
        GalleryGrid from=galleryGrid(width,height,dpi,1977,GALLERY_SMALL);
        int pos=galleryMaximum(from)/2;
        int first=galleryFirst(from,pos,0),end=galleryEnd(from,pos,height);
        for(int i=first;i<end;i++){
            GalleryBox b=galleryBounds(from,i,pos);
            int top=gridClamp(b.top,0,height-1);
            int bottom=gridClamp(b.bottom-1,0,height-1);
            int samples[]={top,(top+bottom)/2,bottom};
            for(int j=0;j<3;j++){
                int y=samples[j];
                GalleryPin pin=galleryPinAt(from,pos,i,y);
                for(int target=0;target<GALLERY_LEVELS;target++){
                    GalleryGrid g=galleryGrid(width,height,dpi,1977,target);
                    int scroll=galleryPinScroll(g,pin,0);
                    GalleryBox now=galleryBounds(g,i,scroll);
                    CHECK(now.top<=y+1&&now.bottom>=y);
                    CHECK(abs((y-now.top)*from.tileHeight-(y-b.top)*g.tileHeight)<=from.tileHeight);
                    CHECK(galleryPinScroll(from,pin,scroll)==pos);
                    tested++;
                }
            }
        }
    }
    printf("Checked %u density changes around a fixed card\n",tested);
}

static void checkShortResults(void) {
    int cases=0,recovered=0;
    for(int dpi=96;dpi<=288;dpi+=24){
        for(int level=0;level<GALLERY_LEVELS;level++){
            for(int w=312;w<1360;w+=53) for(int n=1;n<=24;n++){
                int width=gridPx(w,dpi);
                GalleryGrid base=galleryNaturalGrid(width,gridPx(3900,dpi),dpi,n,level);
                for(int percent=80;percent<=120;percent+=4){
                    int height=base.content*percent/100;
                    if(height<gridPx(175,dpi)||height>gridPx(1620,dpi)) continue;
                    GalleryGrid g=galleryGrid(width,height,dpi,n,level);
                    for(int bar=10;bar<=31;bar+=7){
                        int available=width-gridPx(bar,dpi);
                        GalleryGrid resolved=galleryWithBar(g,available,dpi,level);
                        if(resolved.width==width){
                            CHECK(!galleryMaximum(resolved));
                            if(galleryMaximum(g)) recovered++;
                        } else {
                            CHECK(resolved.width==available&&galleryMaximum(resolved)>0);
                            CHECK(galleryMaximum(g)>0);
                        }
                        CHECK(resolved.tileHeight-resolved.facts>=gridPx(106,dpi));
                        CHECK(resolved.content==2*resolved.margin+resolved.rows*resolved.pitch-resolved.gap);
                        if((cases%107)==0) oneGrid(resolved,dpi,level);
                        cases++;
                    }
                }
            }
        }
    }
    CHECK(recovered>0);
    printf("Checked %d scrollbar layouts, %d unnecessary scrollbars avoided\n",cases,recovered);
}

int main(void){
    checkDensityPins();
    checkShortResults();
    int counts[]={0,1,2,3,4,7,13,82,1977,8192};
    int dpis[]={96,120,144,168,192,216,240,288};
    unsigned checked=0;
    for(int level=0;level<GALLERY_LEVELS;level++){
        for(unsigned d=0;d<sizeof(dpis)/sizeof(*dpis);d++){
            int dpi=dpis[d];
            for(int w=300;w<=2048;w+=23){
                for(unsigned k=0;k<sizeof(counts)/sizeof(*counts);k++){
                    int height=162+(w*31+k*173)%1007;
                    GalleryGrid g=galleryGrid(gridPx(w,dpi),gridPx(height,dpi),dpi,counts[k],level);
                    oneGrid(g,dpi,level);
                    checked++;
                }
            }
        }
    }
    GalleryGrid g=galleryGrid(612,616,96,1977,GALLERY_NORMAL);
    CHECK(g.columns==3);
    GalleryAnchor anchor=galleryAnchor(g,31310);
    for(int w=304;w<=1900;w++){
        GalleryGrid changed=galleryGrid(w,616,96,1977,GALLERY_NORMAL);
        int pos=galleryRestore(changed,anchor);
        GalleryBox b=galleryBounds(changed,anchor.slot,pos);
        CHECK(b.bottom>-changed.gap&&b.top<changed.height);
    }
    CHECK(galleryRestore(g,anchor)==31310);
    CHECK(galleryGrid(610,440,96,4,GALLERY_NORMAL).columns==2);
    GalleryGrid patch=galleryGrid(618,679,96,4,GALLERY_NORMAL);
    CHECK(patch.facts==74&&patch.columns==2&&patch.rows==2);
    GalleryGrid winter=galleryGrid(618,679,96,3,GALLERY_NORMAL);
    CHECK(winter.columns==2&&winter.spread&&winter.rows==2);
    CHECK(galleryBounds(winter,2,0).right==winter.width-winter.margin);
    printf("PASS %u gallery grids, hit tests, scroll anchors, keyboard reveal\n",checked);
    return 0;
}
