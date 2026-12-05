#ifndef LOL_QUERY_CORE_H
#define LOL_QUERY_CORE_H
#include <wchar.h>
#include <stddef.h>
typedef struct {
 const wchar_t *id,*name,*hero,*quality,*price,*date,*access,*limited,*note;
 const wchar_t *search,*detail,*source;
 const wchar_t **cells;
} Skin;
static int separator(wchar_t c) {
 return c==L' '||c==L'\t'||c==L'\r'||c==L'\n'||c==0x3000;
}

static inline const wchar_t *listPrice(const wchar_t *price, wchar_t *buffer, size_t capacity) {
    if(wcsstr(price,L"原价待核实")) return L"待核实";
    size_t length=wcscspn(price,L"（(");
    if(!price[length]||!capacity) return price;
    while(length&&separator(price[length-1])) length--;
    if(length>=capacity) length=capacity-1;
    wmemcpy(buffer,price,length);
    buffer[length]=L'\0';
    return buffer;
}

static int ignored(wchar_t c) {
 return separator(c)||c==L'/'||c==L'\\'||c==L':'||c==0xFF1A||c==L'-'||c==L'_'||c==0x00B7;
}
typedef struct {
    wchar_t words[512];
    int exactId;
} SkinQuery;

static wchar_t narrowSearchCharacter(wchar_t character) {
    if((character>=0xFF10&&character<=0xFF19)||
       (character>=0xFF21&&character<=0xFF3A)||
       (character>=0xFF41&&character<=0xFF5A)||character==0xFF0F) character-=0xFEE0;
    if(character>=L'A'&&character<=L'Z') character+=L'a'-L'A';
    return character;
}

static SkinQuery prepareSkinQuery(const wchar_t *text) {
    SkinQuery query={0};
    while(separator(*text)) text++;
    const wchar_t *digits=text;
    while(narrowSearchCharacter(*digits)>=L'0'&&narrowSearchCharacter(*digits)<=L'9') digits++;
    const wchar_t *rest=digits;
    while(separator(*rest)) rest++;
    query.exactId=digits>text&&!*rest;

    size_t used=0;
    while(*text&&used+2<sizeof(query.words)/sizeof(*query.words)) {
        while(separator(*text)) text++;
        size_t start=used;
        while(*text&&!separator(*text)) {
            wchar_t character=narrowSearchCharacter(*text++);
            if(!ignored(character)&&used+2<sizeof(query.words)/sizeof(*query.words))
                query.words[used++]=character;
        }
        if(used>start) query.words[used++]=0;
    }
    return query;
}

/* Map normalized search terms back to their visible UTF-16 spans.
   Only a match present in the label is highlighted. */
enum { MAX_MATCH_LABEL=256 };
static inline int labelMatchSpans(const wchar_t *text,int length,const SkinQuery *query,
                                  unsigned char marks[MAX_MATCH_LABEL]) {
    wchar_t folded[MAX_MATCH_LABEL+1];
    int positions[MAX_MATCH_LABEL],used=0,found=0;
    if(!*query->words||query->exactId||length<1||length>MAX_MATCH_LABEL) return 0;
    for(int i=0;i<length;i++){
        wchar_t ch=narrowSearchCharacter(text[i]);
        if(ignored(ch)) continue;
        positions[used]=i;
        folded[used++]=ch;
    }
    folded[used]=0;
    for(const wchar_t *word=query->words;*word;word+=wcslen(word)+1){
        size_t n=wcslen(word);
        for(const wchar_t *hit=folded;(hit=wcsstr(hit,word))!=NULL;hit++){
            int start=(int)(hit-folded);
            for(int i=positions[start];i<=positions[start+(int)n-1];i++) marks[i]=1;
            found=1;
        }
    }
    return found;
}

static int matchesPreparedQuery(const Skin *skin,const SkinQuery *query) {
    if(query->exactId) return wcscmp(skin->id,query->words)==0;
    for(const wchar_t *word=query->words;*word;word+=wcslen(word)+1) {
        if(!wcsstr(skin->search,word)) return 0;
    }
    return 1;
}

static inline int skinMatches(const Skin *skin,const wchar_t *query) {
    SkinQuery prepared=prepareSkinQuery(query);
    return matchesPreparedQuery(skin,&prepared);
}

enum { OWNERSHIP_ANY, OWNERSHIP_OWNED, OWNERSHIP_UNOWNED };

static int skinPassesFilters(const Skin *skin,int tier,int ownership,int owned) {
    if(tier&&(skin->quality[0]!=L'T'||skin->quality[1]!=L'0'+tier-1||skin->quality[2])) return 0;
    if(ownership==OWNERSHIP_OWNED) return owned;
    if(ownership==OWNERSHIP_UNOWNED) return !owned;
    return 1;
}
#endif
