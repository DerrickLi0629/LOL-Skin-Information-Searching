#ifndef LOL_GALLERY_GEOMETRY_H
#define LOL_GALLERY_GEOMETRY_H
#include <stdint.h>

/* Pure geometry, independent of HWNDs and font selection. One set of
   boundaries is shared by painting, hit testing and keyboard navigation. */
enum { GALLERY_SMALL=0, GALLERY_NORMAL, GALLERY_LARGE, GALLERY_EXTRA,
       GALLERY_LEVELS, GALLERY_MAX_COLUMNS=8, GALLERY_FRACTION=65536 };

typedef struct {
    int width,height,count,columns,rows,margin,gap,tileHeight,pitch,content;
    int facts,spread;
} GalleryGrid;
typedef struct { int left,top,right,bottom; } GalleryBox;
typedef struct { int slot,offset; int atEnd; } GalleryAnchor;

static inline int gridClamp(int n,int low,int high) {
    return n<low?low:n>high?high:n;
}
static inline int gridPx(int n,int dpi) {
    return (int)(((int64_t)n*dpi+48)/96);
}
static inline int galleryMaximum(GalleryGrid g) {
    return g.content>g.height?g.content-g.height:0;
}
static inline int galleryMinWidth(int level) {
    static const int minCard[GALLERY_LEVELS]={134,174,225,298};
    return minCard[gridClamp(level,0,GALLERY_LEVELS-1)];
}
static inline int galleryRatio(int level) {
    return level==GALLERY_SMALL?75:level==GALLERY_NORMAL?68:62;
}
static inline GalleryGrid galleryNaturalGrid(int width,int height,int dpi,int count,int level) {
    if(width<1) width=1;
    if(height<1) height=1;
    if(dpi<1) dpi=96;
    if(count<0) count=0;
    level=gridClamp(level,0,GALLERY_LEVELS-1);
    int gap=gridPx(level==GALLERY_SMALL?8:10,dpi);
    int margin=gridClamp(gridPx(level==GALLERY_SMALL?10:12,dpi),0,(width-1)/2);
    int inner=width-2*margin;
    int minimum=gridPx(galleryMinWidth(level),dpi);
    if(minimum<1) minimum=1;
    int columns=gridClamp((inner+gap)/(minimum+gap),1,GALLERY_MAX_COLUMNS);
    /* Keep a useful pair even at the narrowest split. Four patch results
       form a balanced square when a third column would leave an orphan. */
    if(level==GALLERY_NORMAL&&columns==1&&inner>=2*gridPx(143,dpi)+gap) columns=2;
    if(count==4&&columns==3) columns=2;
    if(count&&columns>count) columns=count;
    if(!count) columns=1;
    int rows=(count+columns-1)/columns;
    int tileWidth=(inner-gap*(columns-1))/columns;
    int ratio=galleryRatio(level);
    if(columns==1||count==1) ratio=54;
    int h=gridClamp((tileWidth*ratio+50)/100,gridPx(111,dpi),gridPx(315,dpi));
    int maxHeight=height-2*margin;
    if(h>maxHeight&&maxHeight>=gridPx(106,dpi)) h=maxHeight;
    if(h<1) h=1;
    /* A few pixels of overflow do not justify a scrollbar of their own.
       Never squeeze the caption area or change the size of a long list. */
    if(rows>0&&rows<=12){
        int fit=(maxHeight-(rows-1)*gap)/rows;
        if(fit>=gridPx(106,dpi)&&fit<h&&h-fit<=h/10) h=fit;
    }
    int pitch=h+gap;
    int content=rows?margin*2+rows*pitch-gap:0;
    return (GalleryGrid){width,height,count,columns,rows,margin,gap,h,pitch,content,0,0};
}

/* Short queries may leave most of a tall pane empty. Use only that spare
   area for a larger crop, release date and acquisition details. The grid
   below is decided after reserving any same-hero recommendations. */
static inline GalleryGrid galleryGrid(int width,int height,int dpi,int count,int level) {
    GalleryGrid g=galleryNaturalGrid(width,height,dpi,count,level);
    if(!g.count||g.count>12||g.rows>4||g.content>g.height) return g;
    int inner=g.width-2*g.margin;
    int pair=(g.height-2*g.margin-g.gap)/2;
    if(level!=GALLERY_SMALL&&g.rows==1&&g.count>=2&&g.count<=4){
        int balance=g.count==2?48:30;
        if(pair>=gridPx(g.count==2?195:150,dpi)&&100*pair>=balance*inner){
            g.columns=g.count==2?1:2;
            g.rows=2;
            int basis=(inner+g.gap)/g.columns-g.gap;
            int desired=basis*(g.columns==1?49:63)/100;
            g.tileHeight=gridClamp(desired,gridPx(111,dpi),gridClamp(pair,1,gridPx(337,dpi)));
        }
    }
    int tile=(inner+g.gap)/g.columns-g.gap;
    int room=(g.height-2*g.margin-(g.rows-1)*g.gap)/g.rows;
    int extra=room-g.tileHeight;
    if(extra>=gridPx(74,dpi)&&tile>=gridPx(225,dpi)) g.facts=gridPx(74,dpi);
    else if(extra>=gridPx(37,dpi)&&tile>=gridPx(178,dpi)) g.facts=gridPx(37,dpi);
    int limit=gridClamp(tile*(g.columns==1?65:108)/100,g.tileHeight,gridPx(407,dpi));
    g.tileHeight=gridClamp(room-g.facts,g.tileHeight,limit)+g.facts;
    g.pitch=g.tileHeight+g.gap;
    g.content=g.margin*2+g.rows*g.pitch-g.gap;
    g.spread=g.count%g.columns!=0;
    return g;
}

/* A native scrollbar can make every poster slightly narrower and shorter.
   If the narrower rows all fit, keep the full pane and shorten its crops
   just enough, instead of adding a one-pixel range to keep the bar alive. */
static inline GalleryGrid galleryWithBar(GalleryGrid full,int clientWidth,int dpi,int level) {
    if(full.content<=full.height||clientWidth<=0||clientWidth>=full.width) return full;
    GalleryGrid reduced=galleryGrid(clientWidth,full.height,dpi,full.count,level);
    if(reduced.content>full.height) return reduced;
    int room=(full.height-2*full.margin-(full.rows-1)*full.gap)/full.rows;
    full.tileHeight=room;
    full.pitch=room+full.gap;
    full.content=2*full.margin+full.pitch*full.rows-full.gap;
    return full;
}

static inline GalleryBox galleryBounds(GalleryGrid g,int index,int scroll) {
    if(index<0||index>=g.count||g.columns<1) return (GalleryBox){0};
    int col=index%g.columns;
    int span=g.count-(index-col);
    int columns=g.spread&&span<g.columns?span:g.columns;
    int room=g.width-2*g.margin-(columns-1)*g.gap;
    int x=g.margin+col*g.gap;
    int left=x+(room*col+columns/2)/columns;
    int right=x+(room*(col+1)+columns/2)/columns;
    int top=g.margin+index/g.columns*g.pitch-scroll;
    return (GalleryBox){left,top,right,top+g.tileHeight};
}

/* While a resize is in progress the full, continuous grid still determines
   column breaks, row positions and scroll anchors. Give a few spare pixels
   to the gutters so live dragging can reuse sharp captions at their native
   pixel size. At rest the card occupies the entire box again. */
static inline GalleryBox galleryResizeBox(GalleryGrid g,GalleryBox box,int dpi,int level) {
    int w=box.right-box.left,h=box.bottom-box.top;
    if(g.columns<2||w<=0||h<=0||g.spread||g.facts||g.count<=12) return box;
    int base=gridPx(level==GALLERY_NORMAL?143:galleryMinWidth(level),dpi);
    int step=gridPx(g.columns>=5?16:10,dpi);
    if(step<1||w<base) return box;
    int width=base+(w-base)/step*step;
    int height=gridClamp((width*galleryRatio(level)+50)/100,gridPx(111,dpi),gridPx(315,dpi));
    if(height>h) height=h;
    int x=box.left+(w-width)/2,y=box.top+(h-height)/2;
    return (GalleryBox){x,y,x+width,y+height};
}

static inline int galleryHit(GalleryGrid g,int scroll,int x,int y) {
    if(!g.count||g.pitch<1||x<g.margin||x>=g.width-g.margin||
       y<0||y>=g.height||y+scroll<g.margin) return -1;
    int row=(scroll+y-g.margin)/g.pitch;
    for(int col=0;col<g.columns;col++){
        int index=row*g.columns+col;
        if(index>=g.count) break;
        GalleryBox b=galleryBounds(g,index,scroll);
        if(x>=b.left&&x<b.right&&y>=b.top&&y<b.bottom) return index;
    }
    return -1;
}

/* The first card that intersects a vertical slice, including partial rows.
   A return of count is the exclusive end sentinel. */
static inline int galleryFirst(GalleryGrid g,int scroll,int y) {
    if(!g.count||g.pitch<1) return 0;
    int pos=scroll+y-g.margin;
    if(pos<0) return 0;
    int row=pos/g.pitch+(pos%g.pitch>=g.tileHeight);
    return gridClamp(row*g.columns,0,g.count);
}
static inline int galleryEnd(GalleryGrid g,int scroll,int y) {
    if(!g.count||g.pitch<1) return 0;
    int pos=scroll+y-g.margin;
    if(pos<=0) return 0;
    return gridClamp(((pos-1)/g.pitch+1)*g.columns,0,g.count);
}
typedef struct { int first,end; } GalleryRange;

/* A sliver at either edge should not move the reading position to a
   different hero. Keep at least one intersecting row in a short pane. */
static inline GalleryRange galleryReadingRange(GalleryGrid g,int scroll) {
    int first=galleryFirst(g,scroll,0),end=galleryEnd(g,scroll,g.height);
    if(first>=end) return (GalleryRange){0,0};
    int threshold=gridClamp(g.tileHeight/3,1,g.height/2+1);
    if(first+g.columns<end&&galleryBounds(g,first,scroll).bottom<threshold)
        first+=g.columns;
    int tail=((end-1)/g.columns)*g.columns;
    if(tail>first&&galleryBounds(g,tail,scroll).top>g.height-threshold) end=tail;
    return (GalleryRange){first,end};
}

static inline int galleryReveal(GalleryGrid g,int index,int scroll) {
    if(index<0||index>=g.count) return scroll;
    GalleryBox b=galleryBounds(g,index,scroll);
    if(b.top<0) scroll+=b.top-g.margin;
    else if(b.bottom>g.height) scroll+=b.bottom+g.margin-g.height;
    return gridClamp(scroll,0,galleryMaximum(g));
}

/* Keep a single artwork under consideration for an entire Ctrl+wheel
   gesture. The same pointer x can fall in a different column after every
   change. Preserve the vertical position inside the original card. */
typedef struct { int slot,y,fraction; } GalleryPin;

static inline GalleryPin galleryPinAt(GalleryGrid g,int scroll,int slot,int y) {
    if(slot<0||slot>=g.count||g.tileHeight<=0) return (GalleryPin){.slot=-1};
    GalleryBox b=galleryBounds(g,slot,scroll);
    if(b.bottom<=0||b.top>=g.height) return (GalleryPin){.slot=-1};
    if(y<0) y=gridClamp((b.top+b.bottom)/2,0,g.height-1);
    int offset=gridClamp(y-b.top,0,g.tileHeight);
    int fraction=(int)(((int64_t)offset*GALLERY_FRACTION+g.tileHeight/2)/g.tileHeight);
    return (GalleryPin){slot,y,fraction};
}

static inline int galleryPinScroll(GalleryGrid g,GalleryPin p,int fallback) {
    if(p.slot<0||p.slot>=g.count) return fallback;
    int top=galleryBounds(g,p.slot,0).top;
    int offset=(int)(((int64_t)g.tileHeight*p.fraction+GALLERY_FRACTION/2)/GALLERY_FRACTION);
    return gridClamp(top+offset-gridClamp(p.y,0,g.height-1),0,galleryMaximum(g));
}

/* Keep a semantic anchor while the window or divider is being resized.
   Re-quantizing to the first column on every WM_SIZE would walk backwards
   through the catalog whenever the column count changed. */
static inline GalleryAnchor galleryAnchor(GalleryGrid g,int scroll) {
    if(!g.count||g.pitch<1||scroll<=0) return (GalleryAnchor){0};
    return (GalleryAnchor){scroll/g.pitch*g.columns,
        (int)(((int64_t)(scroll%g.pitch)*GALLERY_FRACTION+g.pitch/2)/g.pitch),
        scroll>=galleryMaximum(g)};
}
static inline int galleryRestore(GalleryGrid g,GalleryAnchor a) {
    if(!g.count||!g.columns) return 0;
    if(a.atEnd) return galleryMaximum(g);
    int slot=gridClamp(a.slot,0,g.count-1);
    int offset=(int)(((int64_t)g.pitch*a.offset+GALLERY_FRACTION/2)/GALLERY_FRACTION);
    return gridClamp(slot/g.columns*g.pitch+offset,0,galleryMaximum(g));
}
#endif
