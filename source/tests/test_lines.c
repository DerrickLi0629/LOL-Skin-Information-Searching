/* Synthetic ownership only. Exercise exact series membership, index search,
   caption metrics, navigation and grid breakpoints on a memory DC. */
#define wWinMain catalogMainUnused
#include "../main.c"
#undef wWinMain
#include <assert.h>

static unsigned checks,grids,errors;
static void expect(int ok,const char *what,int at,int detail) {
    if(!ok&&errors++<14) printf("FAIL %s at=%d detail=%d dpi=%d\n",what,at,detail,scale);
}

static void checkLineMembership(void) {
    LineIndex groups;
    buildLineIndex(&groups,L"",FALSE,SHELF_ORDER_FEATURED);
    assert(groups.count==225&&groups.matched==1971);
    assert(!wcscmp(skinLines[groups.order[0]].name,L"冬季仙境"));
    assert(!wcscmp(skins[groups.items[groups.order[0]].art].id,L"267069"));
    int linked[SKIN_COUNT]={0};
    for(int j=0;j<SKIN_LINE_COUNT;j++){
        const SkinLine *line=skinLines+j;
        SkinQuery exact=prepareSkinQuery(line->query),plain=prepareSkinQuery(line->name);
        int n=0;
        for(int i=0;i<SKIN_COUNT;i++){
            const Skin *skin=skins+i;
            BOOL in=skin->review.lines[0]==line||skin->review.lines[1]==line;
            expect(in==matchesPreparedQuery(skin,&exact),"exact membership",j,i);
            if(in){
                expect(matchesPreparedQuery(skin,&plain),"whole series name",j,i);
                linked[i]++;n++;
            }
            checks++;
        }
        expect(n&&n==groups.items[j].total,"count",j,n);
    }
    int singles=0,doubles=0,missing=0;
    for(int i=0;i<SKIN_COUNT;i++){
        if(!linked[i]) missing++;
        else if(linked[i]==1) singles++;
        else if(linked[i]==2) doubles++;
        else expect(FALSE,"unexpected memberships",i,linked[i]);
        if(wcsstr(skins[i].name,L"黎明使者")&&!wcsstr(skins[i].name,L"黑夜使者"))
            expect(!skinMatches(skins+i,L"黑夜使者"),"shared universe in title search",i,0);
    }
    assert(singles==1970&&doubles==1&&missing==6);
    buildLineIndex(&groups,L"56007",FALSE,SHELF_ORDER_COUNT);
    assert(groups.count==2&&groups.matched==1);
    buildLineIndex(&groups,L"＃Ｋ／ＤＡ",FALSE,SHELF_ORDER_NAME);
    assert(groups.count==1&&groups.matched==25);
    buildLineIndex(&groups,L"黑夜使者",FALSE,SHELF_ORDER_FEATURED);
    assert(groups.count==1&&groups.matched==28);
    buildLineIndex(&groups,L"86043",FALSE,SHELF_ORDER_FEATURED);
    assert(!groups.count&&!groups.matched);
    buildLineIndex(&groups,L"娜美",FALSE,SHELF_ORDER_FEATURED);
    assert(groups.count==14&&groups.matched==15);
    for(int i=0;i<groups.count;i++)
        assert(!wcscmp(skins[groups.items[groups.order[i]].art].hero,L"娜美"));
    for(int step=0;step<=7;step++){
        for(int i=0;i<SKIN_COUNT;i++) ownedCatalog[i]=step&&!(i%step);
        for(int sort=0;sort<3;sort++){
            buildLineIndex(&groups,L"",TRUE,sort);
            if(!step) assert(!groups.count);
            int seen[SKIN_LINE_COUNT]={0};
            for(int i=0;i<groups.count;i++){
                int k=groups.order[i];
                ShelfItem item=groups.items[k];
                assert(!seen[k]++&&item.art>=0&&skinIsOwned(item.art));
                assert(item.owned>0&&item.owned<=item.total);
                if(i) assert(earlierLine(&groups,groups.order[i-1],k));
            }
        }
    }
}

static void verifyGrid(RECT rc,int n,int anchor,BOOL profile) {
    ShelfGrid g=lineGrid(rc,n,anchor,profile);
    assert(g.capacity>0&&g.capacity<=SHELF_SLOTS);
    assert(g.first+g.shown<=n&&g.shown<=g.capacity);
    if(n) assert(g.first<=anchor&&anchor<g.first+g.shown);
    for(int page=1;page<=g.pages;page++){
        RECT marker=shelfMarker(&g,page);
        int target=g.pages>1?page:0;
        assert(marker.right>marker.left);
        assert(shelfTargetPage(&g,(POINT){marker.left,marker.top})==target);
        assert(shelfTargetPage(&g,(POINT){marker.right-1,marker.bottom+px(5)})==target);
        assert(!shelfTargetPage(&g,(POINT){marker.left,marker.top-px(12)}));
    }
    RECT bounds[12+SHELF_SLOTS]={g.query,g.mine,g.sort[0],g.sort[1],g.sort[2],
                                g.summary,g.prev,g.next,g.counter,g.track};
    for(int i=0;i<g.shown;i++){
        bounds[10+i]=g.slots[i];
        RECT r=g.slots[i];
        expect(r.right-r.left>=px(186)&&r.bottom-r.top>=px(102),"card size",n,i);
        for(int k=VK_LEFT;k<=VK_DOWN;k++){
            int to=shelfNeighbour(&g,i,k);
            expect(to!=i&&to<g.shown,"card target",i,to);
        }
    }
    for(int i=0;i<10+g.shown;i++){
        if(i==1&&!profile) continue;
        RECT r=bounds[i];
        expect(!IsRectEmpty(&r)&&r.left>=0&&r.top>=0&&r.right<=rc.right&&r.bottom<=rc.bottom,
               "grid bounds",n,i);
        for(int j=0;j<i;j++){
            RECT overlap;
            expect(!IntersectRect(&overlap,&r,&bounds[j]),"grid overlap",i,j);
        }
    }
    grids++;
}

static void checkCaptions(HDC dc) {
    const int sizes[][3]={{198,114,0},{225,145,0},{284,159,0},{372,207,0},{438,226,1},{707,360,1}};
    for(unsigned j=0;j<ARRAYSIZE(sizes);j++) for(int i=0;i<SKIN_LINE_COUNT;i++){
        RECT r=boxAt(0,0,px(sizes[j][0]),px(sizes[j][1]));
        ShelfCaption c=shelfCaption(dc,r,skinLines[i].name,sizes[j][2]);
        expect(labelWidth(dc,c.face,skinLines[i].name)<=c.name.right-c.name.left,"series title",j,i);
        RECT overlap;
        expect(!IntersectRect(&overlap,&c.name,&c.arrow)&&!IntersectRect(&overlap,&c.sub,&c.arrow),
               "arrow overlap",j,i);
        expect(c.sub.bottom<r.bottom&&c.name.bottom<=c.sub.top&&c.name.top>=px(37),"caption bounds",j,i);
    }
}

/* Model the four-page recording, then vary timing, direction and input
   granularity. X positions always refer to complete sheets, never to the
   result of sampling a partially completed earlier turn. */
static void checkShelfTravel(void) {
    int carry=0;
    assert(!shelfWheelStep(&carry,-28)&&carry==-28);
    assert(!shelfWheelStep(&carry,-39)&&carry==-67);
    assert(shelfWheelStep(&carry,-53)==1&&!carry);
    assert(shelfWheelStep(&carry,-360)==3&&!carry);
    assert(shelfWheelStep(&carry,328)==-2&&carry==88);
    assert(!shelfWheelStep(&carry,-88)&&!carry);
    ShelfGrid grid={.capacity=17,.pages=4};
    assert(shelfDestination(&grid,50)==51&&shelfDestination(&grid,-100)==0);
    for(int delay=0;delay<=53;delay++){
        ShelfTravel t={0};
        grid.first=0;
        for(int i=0;i<3;i++){
            int next=shelfDestination(&grid,1);
            aimShelf(&t,grid.first,next,100+i*delay);
            grid.first=next;
            if(i<2) assert(!shelfCanLaunch(&t,100+(i+1)*delay));
        }
        assert(grid.first==51&&shelfCanLaunch(&t,300));
        assert(shelfDisplayedFirst(&t,51)==0);
        launchShelf(&t,300);
        assert(!advanceShelf(&t,401));
        unsigned phase=t.phase;
        assert(phase>0&&phase<MOTION_FULL/2);
        aimShelf(&t,51,0,401);
        assert(!advanceShelf(&t,401)&&t.phase==phase);
        assert(!advanceShelf(&t,433)&&t.phase<phase);
        assert(advanceShelf(&t,540)&&!t.active&&t.from==0);
    }
    /* A delayed second wheel message arriving before the first column of
       new art is visible may change the target without moving backwards. */
    for(int direction=-1;direction<=1;direction+=2){
        int start=direction<0?51:0;
        ShelfTravel redirect={0};
        aimShelf(&redirect,start,start+direction*17,100);
        leadShelf(&redirect,175);
        assert(shelfCanLaunch(&redirect,175));
        launchShelf(&redirect,175);
        assert(!advanceShelf(&redirect,182));
        unsigned before=redirect.phase;
        assert(!pageSlices(2018,42,before,direction).newWidth);
        redirectUnseenShelf(&redirect,183);
        aimShelf(&redirect,start+direction*17,start+direction*51,183);
        leadShelf(&redirect,210);
        assert(redirect.phase==before&&shelfDirection(&redirect)==direction);
        assert(shelfCanLaunch(&redirect,212));
        launchShelf(&redirect,212);
        assert(redirect.to==start+direction*51&&redirect.phase==before);
        assert(advanceShelf(&redirect,560)&&redirect.from==redirect.want);
    }
    unsigned seed=2624,steps=0;
    ShelfTravel t={0};
    int want=0;
    uint64_t now=1000;
    for(int burst=0;burst<1400;burst++){
        for(int i=0;i<36;i++){
            seed=seed*1664525u+1013904223u;
            now+=1+(seed>>16)%63;
            if((seed&3)!=0){
                int target=(int)(seed>>24)%14*17;
                if(target!=want) aimShelf(&t,want,target,now);
                want=target;
            }
            if(!t.active) continue;
            if(t.sliding){
                unsigned before=t.phase;
                BOOL back=t.to>t.from?want<=t.from:want>=t.from;
                int a=t.from,b=t.to;
                if(!advanceShelf(&t,now)){
                    assert(t.from==a&&t.to==b);
                    assert(back?t.phase<=before:t.phase>=before);
                } else assert(t.from==(back?a:b));
            } else {
                leadShelf(&t,now);
                int w=400+(seed>>17)%7200,gap=(w+63)/64;
                PageSlices s=pageSlices(w,gap,t.phase,shelfDirection(&t));
                assert(!s.newWidth&&s.oldWidth>0);
                if(shelfCanLaunch(&t,now)) launchShelf(&t,now);
            }
            int current=shelfDisplayedFirst(&t,want);
            assert(current==t.from||current==t.to);
            assert(t.phase<=MOTION_FULL&&t.want==want);
            steps++;
        }
        /* No backlog: at most the visible spread and one final target. */
        for(int i=0;t.active&&i<3;i++){
            now+=500;
            if(t.sliding) advanceShelf(&t,now);
            if(!t.sliding&&t.active){
                leadShelf(&t,now);
                if(t.want==t.from&&!t.lead) t.active=FALSE;
                else if(shelfCanLaunch(&t,now)) launchShelf(&t,now);
            }
        }
        assert(!t.active&&t.from==want);
    }
    printf("PASS %u sampled steps in 1400 rapid paging bursts\n",steps);
}

/* Give the cover row and the title row different column identifiers.
   Verify the actual rendered pixels against a continuous panorama for
   every motion phase, including the page edge and a non-zero origin. */
static unsigned spreads;
static void checkSpreadPixels(HDC dc,int width) {
    ShelfSheet output={0};
    ShelfSheet *sheets[]={&shelf.front,&shelf.next,&output};
    DWORD *bits[3];
    shelf.viewport=boxAt(11,0,width,2);
    for(int i=0;i<3;i++){
        ShelfSheet *part=sheets[i];
        BITMAP info;
        part->dc=CreateCompatibleDC(dc);
        part->bitmap=artSurface(dc,width+22,2);
        part->original=SelectObject(part->dc,part->bitmap);
        assert(part->original&&GetObjectW(part->bitmap,sizeof(info),&info)==sizeof(info));
        assert(info.bmBits&&info.bmWidthBytes==(width+22)*4);
        bits[i]=info.bmBits;
        for(int p=0;p<2*(width+22);p++) bits[i][p]=(DWORD)((i+1)*0x100000+p);
    }
    const int span=width+shelfGutter();
    const DWORD paper=RGB(GetBValue(C_PAGE),GetGValue(C_PAGE),GetRValue(C_PAGE));
    for(int sign=-1;sign<=1;sign+=2){
        for(unsigned phase=0;phase<=MOTION_FULL;phase++){
            shelf.travel=(ShelfTravel){.from=2,.to=2+sign,.active=TRUE,.sliding=TRUE,.phase=phase};
            paintShelfSpread(output.dc,11,0);
            GdiFlush();
            int offset=(span*(int)phase+MOTION_FULL/2)/MOTION_FULL;
            for(int row=0;row<2;row++){
                int line=row*(width+22);
                for(int x=0;x<width;x++){
                    int left=x+sign*offset,right=left-sign*span;
                    DWORD wanted=left>=0&&left<width?bits[0][line+left]:
                                right>=0&&right<width?bits[1][line+right]:paper;
                    assert((bits[2][line+x+11]&0xFFFFFF)==wanted);
                }
                assert(bits[2][line+10]==(DWORD)(0x300000+line+10));
                assert(bits[2][line+11+width]==(DWORD)(0x300000+line+11+width));
            }
            spreads++;
        }
    }
    for(int i=0;i<3;i++) freeShelfSheet(sheets[i]);
    shelf=(LineWorkspace){0};
}

/* Project every card onto the moving viewport, including the empty cells
   on a short last page. Clicks must follow the visible image in either
   direction, even if the stationary button at that point is hidden. */
static unsigned clickChecks;
static void checkShelfClicks(int width,int height) {
    RECT rc=boxAt(0,0,px(width),px(height));
    ShelfGrid g=lineGrid(rc,SKIN_LINE_COUNT,0,TRUE);
    int last=3*g.capacity;
    shelf.index.count=last+max(1,g.capacity/3);
    shelf.profile=TRUE;
    shelf.viewport=(RECT){g.track.left,g.slots[0].top,g.track.right,rc.bottom-px(27)};
    int w=shelf.viewport.right-shelf.viewport.left;
    int span=w+shelfGutter();
    for(int sign=-1;sign<=1;sign+=2){
        int from=sign>0?0:last,to=last-from;
        shelf.grid=lineGrid(rc,shelf.index.count,to,TRUE);
        for(unsigned phase=0;phase<=MOTION_FULL;phase+=25){
            shelf.travel=(ShelfTravel){.from=from,.to=to,.want=to,.active=TRUE,.sliding=TRUE,.phase=phase};
            int shift=-sign*MulDiv(span,phase,MOTION_FULL);
            for(int side=0;side<2;side++){
                int first=side?to:from;
                for(int i=0;i<g.shown;i++){
                    RECT projected=g.slots[i],part;
                    OffsetRect(&projected,shift+sign*side*span,0);
                    if(!IntersectRect(&part,&projected,&shelf.viewport)) continue;
                    int expected=first+i<shelf.index.count?first+i:-1;
                    POINT p={part.left,(part.top+part.bottom)/2};
                    assert(movingShelfEntry(rc,p)==expected);
                    p.x=part.right-1;
                    assert(movingShelfEntry(rc,p)==expected);
                    p.x++;
                    assert(movingShelfEntry(rc,p)==-1);
                    clickChecks+=3;
                }
            }
            POINT gap={shelf.viewport.left+shift+(sign>0?w+shelfGutter()/2:-shelfGutter()/2),
                       shelf.viewport.top+px(5)};
            assert(movingShelfEntry(rc,gap)==-1);
            clickChecks++;
        }
    }
    shelf=(LineWorkspace){0};
}

int main(void) {
    SetErrorMode(SEM_NOGPFAULTERRORBOX|SEM_FAILCRITICALERRORS);
    checkLineMembership();
    checkShelfTravel();
    HDC dc=CreateCompatibleDC(NULL);
    assert(dc);
    checkSpreadPixels(dc,610);
    checkSpreadPixels(dc,2018);
    checkSpreadPixels(dc,3831);
    printf("PASS %u complete cover and caption spreads in both directions\n",spreads);
    const int dpi[]={96,120,144,168,192,240,288};
    const int widths[]={610,640,676,733,804,810,862,984,1080,1233,1300,1512,1836,2210};
    const int heights[]={516,544,612,730,760,833,952,1190};
    const int counts[]={0,1,2,3,4,5,6,7,8,9,10,11,12,15,17,18,19,20,21,22,24,41,155,225};
    for(unsigned i=0;i<ARRAYSIZE(dpi);i++){
        scale=dpi[i];
        SelectObject(dc,GetStockObject(SYSTEM_FONT));
        assert(createUiFonts(NULL));
        checkCaptions(dc);
        checkShelfClicks(640,520);
        checkShelfClicks(1420,894);
        checkShelfClicks(1820,1110);
        for(unsigned x=0;x<ARRAYSIZE(widths);x++) for(unsigned y=0;y<ARRAYSIZE(heights);y++)
            for(unsigned k=0;k<ARRAYSIZE(counts);k++){
                RECT rc=boxAt(0,0,px(widths[x]),px(heights[y]));
                int n=counts[k];
                verifyGrid(rc,n,0,FALSE);
                verifyGrid(rc,n,max(0,n-1),TRUE);
            }
    }
    DeleteDC(dc);
    printf("PASS %u click positions on moving and partial series pages\n",clickChecks);
    printf("%s %u series memberships and %u grid states, %u errors\n",
           errors?"FAIL":"PASS",checks,grids,errors);
    return errors?1:0;
}
