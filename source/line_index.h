#ifndef LOL_LINE_INDEX_H
#define LOL_LINE_INDEX_H

/* The directory groups localized client series, not name prefixes. Multiple
   matches in one series still produce a single button. A dual membership
   contributes to both series but just once to the search summary. */
enum { SHELF_SLOTS=24 };
enum { SHELF_ORDER_FEATURED,SHELF_ORDER_COUNT,SHELF_ORDER_NAME };
typedef struct {
    int line,art,total,owned,priority,score;
    BOOL patch;
} ShelfItem;
typedef struct {
    ShelfItem items[SKIN_LINE_COUNT];
    int order[SKIN_LINE_COUNT],count,matched,sort;
    BOOL mine;
} LineIndex;

static const unsigned lineStars[]={
    267069,92073,103027,202004,84032,145040,236008,238049,64031,
    17018,51022,202005,157009,103017,16063,267042,1010
};

static int lineRank(unsigned id) {
    for(int i=0;i<(int)ARRAYSIZE(lineStars);i++) if(lineStars[i]==id) return i;
    return (int)ARRAYSIZE(lineStars);
}

static BOOL earlierLine(const LineIndex *index,int a,int b) {
    const ShelfItem *first=index->items+a,*second=index->items+b;
    if(index->sort==SHELF_ORDER_FEATURED&&first->priority!=second->priority)
        return first->priority<second->priority;
    int x=index->mine?first->owned:first->total;
    int y=index->mine?second->owned:second->total;
    if(index->sort!=SHELF_ORDER_NAME&&x!=y) return x>y;
    if(index->sort==SHELF_ORDER_NAME){
        int order=CompareStringW(0x804,NORM_IGNORECASE,skinLines[a].name,-1,skinLines[b].name,-1);
        if(order==CSTR_LESS_THAN||order==CSTR_GREATER_THAN) return order==CSTR_LESS_THAN;
    }
    return a<b;
}

static BOOL matchesLineSearch(const Skin *skin,const SkinLine *line,const SkinQuery *q) {
    if(q->exactId) return !wcscmp(skin->id,q->words);
    if(sameLineWords(line,q->words)) return TRUE;
    for(const wchar_t *w=q->words;*w;w+=wcslen(w)+1){
        if(*w==L'#'){
            if(wcscmp(w+1,line->key)) return FALSE;
        } else if(!wcsstr(line->key,w)&&!wcsstr(skin->search,w)) return FALSE;
    }
    return TRUE;
}

static void buildLineIndex(LineIndex *index,const wchar_t *text,BOOL mine,int sort) {
    *index=(LineIndex){.sort=sort,.mine=mine};
    for(int j=0;j<SKIN_LINE_COUNT;j++)
        index->items[j]=(ShelfItem){.line=j,.art=-1,.priority=INT_MAX,.score=-1};
    SkinQuery query=prepareSkinQuery(text);
    for(int i=0;i<SKIN_COUNT;i++){
        const Skin *item=skins+i;
        if(!item->review.lines[0]) continue;
        BOOL owned=skinIsOwned(i);
        BOOL counted=FALSE;
        int rank=lineRank(wcstoul(item->id,NULL,10));
        for(int k=0;k<2&&item->review.lines[k];k++){
            const SkinLine *line=item->review.lines[k];
            ShelfItem *entry=index->items+(line-skinLines);
            entry->total++;
            if(owned) entry->owned++;
            if((mine&&!owned)||!matchesLineSearch(item,line,&query)) continue;
            if(wcsstr(item->search,L"26.24")) entry->patch=TRUE;
            if(!counted){index->matched++;counted=TRUE;}
            entry->priority=min(entry->priority,rank);
            int score=rank<(int)ARRAYSIZE(lineStars)?1000000-rank:
                      (6-(item->quality[1]-L'0'))*SKIN_COUNT+i;
            if(score>entry->score){entry->score=score;entry->art=i;}
        }
    }
    for(int j=0;j<SKIN_LINE_COUNT;j++) if(index->items[j].art>=0){
        int p=index->count++;
        while(p>0&&earlierLine(index,j,index->order[p-1])){
            index->order[p]=index->order[p-1];p--;
        }
        index->order[p]=j;
    }
}

typedef struct {
    RECT slots[SHELF_SLOTS],query,clear,mine,sort[3],prev,next,counter,summary,track;
    int capacity,first,shown,pages,columns,rows,edge;
    BOOL featured;
} ShelfGrid;

static ShelfGrid lineGrid(RECT rc,int count,int anchor,BOOL profile) {
    ShelfGrid p={0};
    int w=max(1,(int)rc.right),h=max(1,(int)rc.bottom);
    int gap=px(w<px(870)?10:14);
    int edge=clamp(w/46,px(16),px(36)),end=w-edge,content=end-edge;
    p.edge=edge;
    int mineW=profile?px(w<px(805)?94:121):0;
    if(profile) p.mine=boxAt(end-mineW,px(14),mineW,px(36));
    int last=end-(profile?mineW+px(12):0);
    int queryW=min(last-px(w<px(743)?221:251),px(585));
    p.query=boxAt(last-queryW,px(12),queryW,px(40));
    p.clear=boxAt(last-px(36),px(16),px(31),px(32));
    int heading=px(h<px(544)?54:64),mid=px(64)+heading/2;
    int button=px(32),number=px(74);
    p.next=boxAt(end-button,mid-button/2,button,button);
    p.counter=boxAt(p.next.left-number,mid-button/2,number,button);
    p.prev=boxAt(p.counter.left-button,mid-button/2,button,button);
    int step=px(w>=px(833)?76:56);
    int start=p.prev.left-px(w<px(773)?10:25)-3*step;
    for(int i=0;i<3;i++) p.sort[i]=boxAt(start+step*i,mid-button/2,step-px(4),button);
    p.summary=(RECT){edge,mid-px(18),start-px(7),mid+px(18)};
    int top=px(64)+heading,bottom=h-px(27);
    int high=max(bottom-top,px(112));
    p.track=boxAt(edge,h-px(14),content,px(3));
    int cols=clamp((content+gap)/px(240),2,6);
    int rows=clamp((high+gap)/px(150),1,4);
    p.columns=cols;p.rows=rows;
    p.featured=cols>=3&&rows>=3;
    p.capacity=cols*rows-(p.featured?3:0);
    p.pages=max(1,(count+p.capacity-1)/p.capacity);
    p.first=clamp(anchor,0,max(0,count-1))/p.capacity*p.capacity;
    p.shown=min(count-p.first,p.capacity);
    /* For small search results, make the covers larger, without stretching
       a lone illustration across an ultrawide monitor. */
    if(count<p.capacity){
        if(count==1){
            int wide=min(content,min(px(930),high*2));
            int tall=min(high,MulDiv(wide,58,100));
            p.slots[0]=boxAt((w-wide)/2,top+(high-tall)/4,wide,tall);
            p.featured=wide>=px(440)&&tall>=px(219);
            return p;
        }
        if(count<=cols){
            p.featured=FALSE;
            cols=max(2,count);
            rows=1;
        } else if(count<=cols*2){
            p.featured=FALSE;
            rows=2;
        } else if(count<=cols*3-3&&rows>3) rows=3;
        high=min(high,rows*min(px(405),MulDiv(content/cols,68,100))+(rows-1)*gap);
    }
    int slot=0;
    for(int y=0;y<rows;y++) for(int x=0;x<cols;x++){
        if(slot>=p.shown) return p;
        if(p.featured&&x<2&&y<2&&(x||y)) continue;
        int span=!slot&&p.featured?2:1;
        p.slots[slot++]=(RECT){edge+MulDiv(content+gap,x,cols),top+MulDiv(high+gap,y,rows),
                         edge+MulDiv(content+gap,x+span,cols)-gap,top+MulDiv(high+gap,y+span,rows)-gap};
    }
    return p;
}

/* A page is one segment of the whole track. Keeping the hit region larger
   than the visual bar makes the last few pages reachable on compact layouts. */
static RECT shelfMarker(const ShelfGrid *grid,int page) {
    RECT r=grid->track;
    int span=r.right-r.left;
    r.left+=MulDiv(span,page-1,grid->pages);
    r.right=grid->track.left+MulDiv(span,page,grid->pages);
    return r;
}

static int shelfTargetPage(const ShelfGrid *grid,POINT point) {
    if(grid->pages<2) return 0;
    RECT track=grid->track;
    InflateRect(&track,0,px(9));
    if(!PtInRect(&track,point)) return 0;
    int page=1+((point.x-track.left)*grid->pages)/(track.right-track.left);
    RECT marker=shelfMarker(grid,page);
    return page+(point.x>=marker.right)-(point.x<marker.left);
}
#endif

