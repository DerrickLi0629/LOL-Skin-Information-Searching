/* Exercise supplemental art without opening a window or reading a profile. */
#define wWinMain catalogMainUnused
#include "../main.c"
#undef wWinMain
#include <assert.h>

static unsigned sets,layouts,tiles;

static void checkRelatedSet(int key,int mask) {
    personalPage=mask==3;
    ownershipFilter=personalPage?OWNERSHIP_ANY:mask;
    int tier=tierFilters[personalPage];
    int required=appliedOwnershipFilter();
    if(personalPage&&!ownedCatalog[key]) return;
    if(!skinPassesFilters(skins+key,tier,required,ownedCatalog[key])) return;
    resultOrder[0]=key;
    matching[key]=TRUE;
    int group=skinGroup[key];
    indexRelated();
    assert(related.group==group&&resultTotal==1&&resultOrder[0]==key&&matching[key]);
    int actual=0;
    for(int i=groups[group].head;i>=0;i=nextSkin[i]){
        if(i==key||(personalPage&&!ownedCatalog[i])) continue;
        if(required==OWNERSHIP_OWNED&&!ownedCatalog[i]) continue;
        if(required==OWNERSHIP_UNOWNED&&ownedCatalog[i]) continue;
        if(tier&&catalogTierIndex(skins[i].quality)+1!=tier) continue;
        assert(actual<related.count&&related.keys[actual]==i);
        actual++;
    }
    assert(related.count==actual);
    matching[key]=FALSE;
    sets++;
}

static void checkIndex(void) {
    groupCatalog();
    assert(groupCount>2);
    for(int i=0;i<SKIN_COUNT;i++) ownedCatalog[i]=i%3==1;
    activeCollection.account.key[0]='D';
    related.ready=TRUE;
    displayedQuery=prepareSkinQuery(L"267069");
    resultHeroes=1;
    resultTotal=1;
    for(int tier=0;tier<=6;tier++){
        tierFilters[1]=tierFilters[0]=tier;
        for(int mode=0;mode<4;mode++)
            for(int i=0;i<SKIN_COUNT;i++) checkRelatedSet(i,mode);
    }
    tierFilters[1]=tierFilters[0]=ownershipFilter=0;
    personalPage=FALSE;
    resultOrder[0]=groups[0].head;
    resultTotal=2;
    resultOrder[1]=nextSkin[resultOrder[0]];
    matching[resultOrder[0]]=matching[resultOrder[1]]=TRUE;
    indexRelated();
    assert(related.count==groups[0].available-2);
    resultOrder[1]=groups[1].head;
    indexRelated();
    assert(!related.count);
    resultOrder[1]=SKIN_COUNT;
    indexRelated();
    assert(!related.count);
    resultTotal=0;
    indexRelated();
    assert(!related.count);
}

static void checkLayout(int width,int height,int occupied,int count,int dpi) {
    int visited=0,pages=0;
    while(visited<count){
        RelatedGrid grid=relatedGrid(width,height,occupied,dpi,count,visited);
        if(!grid.shown){
            assert(!visited&&grid.split==height);
            break;
        }
        assert(grid.split==occupied&&grid.first==visited);
        assert(grid.shown<=grid.capacity&&grid.capacity<=RELATED_LIMIT);
        assert(grid.header>grid.split&&grid.header<grid.card[0].top);
        if(grid.pages>1){
            assert(grid.previous.left>=gridPx(188,dpi)&&grid.next.right<width);
            assert(grid.previous.right<grid.next.left&&grid.next.top>occupied);
            assert(grid.next.bottom<grid.card[0].top);
        }
        for(int i=0;i<grid.shown;i++){
            GalleryBox b=grid.card[i];
            assert(b.left>0&&b.top>grid.split&&b.right<width&&b.bottom<height);
            assert(b.right-b.left>=gridPx(142,dpi)&&b.bottom-b.top>=gridPx(112,dpi));
            if(i){
                GalleryBox prior=grid.card[i-1];
                assert(prior.right<b.left||prior.bottom<b.top);
            }
            RelatedGrid focus=relatedGrid(width,height,occupied,dpi,count,visited+i);
            assert(focus.first==visited&&focus.shown==grid.shown);
            tiles++;
        }
        visited+=grid.shown;
        assert(visited<=count);
        pages++;
        if(visited==count) assert(pages==grid.pages);
    }
    layouts++;
}

int main(void) {
    SetErrorMode(SEM_NOGPFAULTERRORBOX|SEM_FAILCRITICALERRORS);
    checkIndex();
    int sizes[]={333,346,355,389,487,544,567,692,760,921,1040,1320,1680};
    int counts[]={1,2,3,4,5,7,8,9,10,11,12,13,14,15,16,18,21,22};
    int heights[]={188,212,308,359,411,469,534,630,792,928,1120,1488};
    for(int dpi=96;dpi<=288;dpi+=24)
        for(unsigned w=0;w<ARRAYSIZE(sizes);w++)
            for(unsigned h=0;h<ARRAYSIZE(heights);h++)
                for(unsigned n=0;n<ARRAYSIZE(counts);n++){
                    int width=gridPx(sizes[w],dpi),height=gridPx(heights[h],dpi);
                    for(int results=1;results<=3;results++){
                        checkLayout(width,height,gridPx(38+(results+1)*41,dpi),counts[n],dpi);
                        for(int level=0;level<GALLERY_LEVELS;level++){
                            GalleryGrid g=galleryNaturalGrid(width,height,dpi,results,level);
                            if(g.content<height){
                                GalleryGrid reserved=galleryGrid(width,g.content,dpi,results,level);
                                assert(reserved.content<=g.content);
                            }
                            checkLayout(width,height,g.content,counts[n],dpi);
                        }
                    }
                }
    printf("PASS %u same-hero sets, %u layouts, %u reachable artwork tiles\n",sets,layouts,tiles);
    return 0;
}
