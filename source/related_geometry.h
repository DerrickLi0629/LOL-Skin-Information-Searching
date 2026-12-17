#ifndef LOL_RELATED_GEOMETRY_H
#define LOL_RELATED_GEOMETRY_H
#include "gallery_geometry.h"

/* The caller supplies the full height of the actual results (expanded).
   Related artwork never causes a scrollbar and never displaces a result.
   Coordinates are relative to the inside of the left pane. */
enum { RELATED_LIMIT=12 };

typedef struct {
    int split,header,columns,rows,capacity,first,shown,pages;
    GalleryBox card[RELATED_LIMIT],previous,next;
} RelatedGrid;

static inline RelatedGrid relatedGrid(int width,int height,int occupied,int dpi,int count,int anchor) {
    RelatedGrid g={.split=height};
    if(count<1||dpi<1||occupied<1||occupied>=height||width<gridPx(333,dpi)) return g;
    int margin=gridPx(14,dpi),gap=gridPx(10,dpi);
    int head=gridPx(62,dpi),bottom=gridPx(15,dpi);
    int available=height-occupied-head-bottom;
    const int minHeight=gridPx(113,dpi);
    if(available<minHeight) return g;
    int inner=width-2*margin;
    int columns=gridClamp((inner+gap)/(gridPx(173,dpi)+gap),2,5);
    if(columns>count) columns=count;
    int tile=(inner+gap)/columns-gap;
    int target=gridClamp((tile*63+50)/100,minHeight,gridPx(191,dpi));
    int rows=gridClamp((available+gap)/(target+gap),1,RELATED_LIMIT/columns);
    if(rows>(count+columns-1)/columns) rows=(count+columns-1)/columns;
    g.split=occupied;
    g.header=occupied+head/2;
    g.capacity=rows*columns;
    g.pages=(count+g.capacity-1)/g.capacity;
    g.first=(gridClamp(anchor,0,count-1)/g.capacity)*g.capacity;
    g.shown=gridClamp(count-g.first,1,g.capacity);
    g.columns=gridClamp(columns,1,g.shown);
    g.rows=(g.shown+g.columns-1)/g.columns;
    int tileHeight=(available+gap)/g.rows-gap;
    /* The final page can have fewer rows. Give those covers more space
       without making a single recommendation dominate the query. */
    int cap=gridClamp((inner/g.columns)*85/100,gridPx(143,dpi),gridPx(230,dpi));
    if(tileHeight>cap) tileHeight=cap;
    for(int i=0;i<g.shown;i++){
        int row=i/g.columns,col=i%g.columns;
        int n=gridClamp(g.shown-row*g.columns,1,g.columns);
        int room=inner-(n-1)*gap;
        int top=occupied+head+row*(tileHeight+gap);
        int x=margin+col*gap;
        g.card[i]=(GalleryBox){x+room*col/n,top,x+room*(col+1)/n,top+tileHeight};
    }
    if(g.pages>1){
        int edge=gridPx(30,dpi),right=width-margin;
        int top=g.header-edge/2;
        g.next=(GalleryBox){right-edge,top,right,top+edge};
        right-=edge+gridPx(59,dpi);
        g.previous=(GalleryBox){right-edge,top,right,top+edge};
    }
    return g;
}
#endif
