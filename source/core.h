#ifndef LOL_QUERY_CORE_H
#define LOL_QUERY_CORE_H
#include <wchar.h>
#include <stddef.h>
#include "runtime/model.h"
enum { FIELD_TIER=3, FIELD_RARITY=4, FIELD_PRICE=5, FIELD_DATE=6,
       FIELD_ACCESS=7, FIELD_LIMITED=8, FIELD_NOTE=9, FIELD_MYTHIC=10 };
static int separator(wchar_t c) {
 return c==L' '||c==L'\t'||c==L'\r'||c==L'\n'||c==0x3000;
}

static inline const wchar_t *listPrice(const wchar_t *price, wchar_t *buffer, size_t capacity) {
    if(wcsstr(price,L"原价待核实")) return L"待核实";
    size_t length=wcscspn(price,L"（(");
    if(!price[length]||!capacity) return price;
    while(length&&separator(price[length-1])) length--;
    /* Keep the qualification next to the amount even on a narrow tile.
       A bundle, a pass and an estimate cannot stand in for a single price. */
    const wchar_t *prefix=L"";
    if(wcsstr(price,L"（精粹折算）")||wcsstr(price,L"（折算）")) prefix=L"折算 ";
    else if(wcsstr(price,L"（礼包）")) prefix=L"礼包 ";
    else if(wcsstr(price,L"（整款）")) prefix=L"整款 ";
    else if(wcsstr(price,L"（通行证估算）")) prefix=L"通行证约";
    else if(wcsstr(price,L"（通行证）")) prefix=L"通行证 ";
    else if(wcsstr(price,L"（待核）")) prefix=L"待核 ";
    size_t n=wcslen(prefix);
    if(n+length>=capacity) return price; /* Never truncate a numeric amount. */
    wmemcpy(buffer,prefix,n);
    wmemcpy(buffer+n,price,length);
    buffer[n+length]=L'\0';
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
    if(character==0xFF03) character=L'#';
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

/* Full localized names may include spaces. In the general search, a
   partial word in a shared series must not turn a search for Nightbringer
   into results for its Dawnbringer counterpart. The directory can use
   partial line names because it displays the name of the matching line. */
static inline int sameLineWords(const SkinLine *line,const wchar_t *words) {
    if(!line||!*words) return 0;
    const wchar_t *key=line->key;
    for(const wchar_t *w=words;*w;w+=wcslen(w)+1){
        const wchar_t *part=w+(w==words&&*w==L'#');
        while(*part) if(*part++!=*key++) return 0;
    }
    return !*key;
}

static int matchesPreparedQuery(const Skin *skin,const SkinQuery *query) {
    if(query->exactId) return wcscmp(skin->id,query->words)==0;
    for(const wchar_t *word=query->words;*word;word+=wcslen(word)+1) {
        if(*word!=L'#'&&wcsstr(skin->search,word)) continue;
        const SkinLine *a=skin->review.lines[0],*b=skin->review.lines[1];
        const wchar_t *key=word+(*word==L'#');
        if((a&&!wcscmp(a->key,key))||(b&&!wcscmp(b->key,key))) continue;
        return sameLineWords(a,query->words)||sameLineWords(b,query->words);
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
