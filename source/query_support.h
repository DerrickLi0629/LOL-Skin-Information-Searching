#ifndef LOL_QUERY_SUPPORT_H
#define LOL_QUERY_SUPPORT_H
#include "core.h"

enum { SCOPE_ALL,SCOPE_SHOP,SCOPE_TIMED,SCOPE_CN,SCOPE_GLOBAL,SCOPE_ESTIMATE,
       SCOPE_PENDING,SCOPE_COUNT };

/* The date and price groups overlap. Count independently, and never infer
   permanent availability or "limited edition" from a listing interval. */
static inline unsigned scopeMask(const Skin *skin) {
    unsigned mask=1u<<SCOPE_ALL;
    if(!skin) return mask;
    const SkinReview *r=&skin->review;
    if(r->shopDate&&*r->shopDate) mask|=1u<<SCOPE_SHOP;
    if(r->until&&*r->until) mask|=1u<<SCOPE_TIMED;
    if(r->dateBasis&&!wcsncmp(r->dateBasis,L"国服",2)) mask|=1u<<SCOPE_CN;
    if(r->dateBasis&&!wcscmp(r->dateBasis,L"海外参考")) mask|=1u<<SCOPE_GLOBAL;
    if(r->priceBasis&&!wcscmp(r->priceBasis,L"精粹折算")) mask|=1u<<SCOPE_ESTIMATE;
    if(r->pending&&*r->pending) mask|=1u<<SCOPE_PENDING;
    return mask;
}

/* Counts for the visible search, before applying each individual filter.
   Unknown quality and collection-only IDs count towards "all" but do not
   get assigned a quality. The catalog total is independent of ownership. */
typedef struct {
    int catalog,beforeFilters;
    int tiers[7],ownership[3],scopes[SCOPE_COUNT];
} SearchCounts;

static inline void countSearchHit(SearchCounts *counts,int quality,int tier,int ownership,int owned) {
    int group=owned?OWNERSHIP_OWNED:OWNERSHIP_UNOWNED;
    counts->beforeFilters++;
    if(!ownership||ownership==group){
        counts->tiers[0]++;
        if(quality>0&&quality<=6) counts->tiers[quality]++;
    }
    if(!tier||tier==quality){
        counts->ownership[0]++;
        counts->ownership[group]++;
    }
}

/* Each facet shows the result count if that choice were made, after the
   other groups are applied. Unlisted collection IDs match only "all". */
static inline int includeSearchHit(SearchCounts *counts,const Skin *skin,int quality,
                                   int tier,int ownership,int owned,int scope) {
    unsigned mask=scopeMask(skin);
    int allowed=(!tier||tier==quality)&&(!ownership||ownership==(owned?OWNERSHIP_OWNED:OWNERSHIP_UNOWNED));
    if(allowed) for(int i=0;i<SCOPE_COUNT;i++)
        if(mask&(1u<<i)) counts->scopes[i]++;
    if(!(mask&(1u<<scope))){
        counts->beforeFilters++;
        return 0;
    }
    countSearchHit(counts,quality,tier,ownership,owned);
    return allowed;
}

/* The edit box and the search engine share word boundaries. Keep an ID,
   patch number or label such as K/DA intact. Native edit positions are
   UTF-16 offsets. Never split a surrogate pair at a selection boundary. */
typedef struct { int first,limit; } QueryRange;
static inline int queryInsidePair(const wchar_t *s,int i) {
    return i>0&&s[i-1]>=0xD800&&s[i-1]<=0xDBFF&&s[i]>=0xDC00&&s[i]<=0xDFFF;
}
static inline QueryRange queryEraseRange(const wchar_t *s,int first,int limit,int backward) {
    int n=(int)wcslen(s);
    if(first<0||limit<first||limit>n) return (QueryRange){0,0};
    if(first==limit){
        if(backward){
            while(first&&separator(s[first-1])) first--;
            while(first&&!separator(s[first-1])) first--;
        } else {
            while(limit<n&&separator(s[limit])) limit++;
            while(limit<n&&!separator(s[limit])) limit++;
            if(!first||separator(s[first-1])) while(limit<n&&separator(s[limit])) limit++;
        }
    }
    if(queryInsidePair(s,first)) first--;
    if(queryInsidePair(s,limit)) limit++;
    return (QueryRange){first,limit};
}

enum { HINT_WORD=48 };
/* A proposed spelling may omit separators. Never shorten a long query to
   make it match and never replace the user's search automatically. */
static inline int hintKey(const wchar_t *text,wchar_t out[HINT_WORD]) {
    int length=0;
    while(*text){
        wchar_t ch=narrowSearchCharacter(*text++);
        if(ignored(ch)) continue;
        if(length>=HINT_WORD-1){out[0]=0;return 0;}
        out[length++]=ch;
    }
    out[length]=0;
    return length;
}

/* One inserted, omitted or changed character, or one pair transposed.
   Numeric-only input is an ID, not a spelling to guess. */
static inline int similarSpelling(const wchar_t *word,const wchar_t *candidate,int shortHero) {
    wchar_t name[HINT_WORD];
    int a=(int)wcslen(word),b=hintKey(candidate,name);
    if(a<2||b<2||a-b>1||b-a>1||(a==2&&(!shortHero||b!=2))) return 0;
    if(wcsspn(word,L"0123456789.")==(size_t)a) return 0;
    int i=0;
    while(i<a&&i<b&&word[i]==name[i]) i++;
    if(a<b) return !wcscmp(word+i,name+i+1);
    if(a>b) return !wcscmp(word+i+1,name+i);
    if(i==a) return 0;
    if(!wcscmp(word+i+1,name+i+1)) return 1;
    return i+1<a&&word[i]==name[i+1]&&word[i+1]==name[i]&&!wcscmp(word+i+2,name+i+2);
}
#endif
