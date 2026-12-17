/* Matching stays strict. The suggestions run only after a miss. */
#include <stdio.h>
#include <stdlib.h>
#include "../query_support.h"
#include "../skins_data.h"

#define CHECK(ok) do { if(!(ok)) { \
    fprintf(stderr,"query support test failed on line %d\n",__LINE__);exit(1); \
} } while(0)

static void erase(const wchar_t *s,int a,int b,int backward,const wchar_t *remaining) {
    wchar_t copy[64];
    CHECK(wcslen(s)<64);
    wcscpy(copy,s);
    QueryRange r=queryEraseRange(s,a,b,backward);
    CHECK(r.first>=0&&r.limit>=r.first&&r.limit<=(int)wcslen(s));
    wcscpy(copy+r.first,s+r.limit);
    CHECK(!wcscmp(remaining,copy));
}

static void testEdit(void) {
    erase(L"",0,0,0,L"");
    erase(L"李青 神龙",5,5,1,L"李青 ");
    erase(L"李青　神龙",0,0,0,L"神龙");
    erase(L"娜美  26.24",9,9,1,L"娜美  ");
    erase(L"娜美  26.24",2,2,0,L"娜美");
    erase(L"K/DA  ALL OUT",4,4,1,L"  ALL OUT");
    erase(L"K/DA  ALL OUT",6,6,0,L"K/DA  OUT");
    erase(L"英雄 ２６７０６９",3,9,1,L"英雄 ");
    erase(L"娜美",0,0,1,L"娜美");
    erase(L"娜美",2,2,0,L"娜美");
    erase(L"娜美",3,5,0,L"娜美");
    const wchar_t pair[]={L'A',0xd83c,0xdf20,L'B',0};
    erase(pair,2,3,1,L"AB");
    erase(pair,1,2,0,L"AB");
}

static void testNames(void) {
    wchar_t key[HINT_WORD];
    CHECK(hintKey(L" Ｋ／ＤＡ　安妮 ",key)==5&&!wcscmp(key,L"kda安妮"));
    CHECK(hintKey(L"　—",key)==1&&!wcscmp(key,L"—"));
    CHECK(!hintKey(L"/:/_·-",key));
    CHECK(similarSpelling(L"虎景姬",L"虎鲸姬",0));
    CHECK(similarSpelling(L"虎姬鲸",L"虎鲸姬",0));
    CHECK(similarSpelling(L"冰雪乐节",L"冰雪节",0));
    CHECK(similarSpelling(L"神龙者",L"神龙尊者",0));
    CHECK(similarSpelling(L"奶美",L"娜美",1));
    CHECK(!similarSpelling(L"奶美",L"娜美",0));
    CHECK(!similarSpelling(L"娜美",L"娜美",1));
    CHECK(!similarSpelling(L"娜",L"娜美",1));
    CHECK(!similarSpelling(L"267068",L"267069",0));
    CHECK(!similarSpelling(L"26.25",L"26.24",0));
    CHECK(!similarSpelling(L"虎鲨公主",L"虎鲸姬",0));
    CHECK(!similarSpelling(L"虎鲨女",L"虎鲸姬",0));
    CHECK(!hintKey(L"01234567890123456789012345678901234567890123456789",key));
}

static int qualityNumber(const wchar_t *value) {
    return value[0]==L'T'&&value[1]>=L'0'&&value[1]<=L'5'&&!value[2]?value[1]-L'0'+1:0;
}
static void checkFacets(const wchar_t *text,int tier,int ownership,int scope) {
    SearchCounts counts={0};
    SkinQuery query=prepareSkinQuery(text);
    int expectTier[7]={0},expectOwned[3]={0},expectScope[SCOPE_COUNT]={0},unfiltered=0;
    for(int i=0;i<SKIN_COUNT;i++){
        const Skin *skin=skins+i;
        if(!matchesPreparedQuery(skin,&query)) continue;
        int have=i%3==0;
        int chosen=includeSearchHit(&counts,skin,qualityNumber(skin->quality),tier,ownership,have,scope);
        unfiltered++;
        const SkinReview *r=&skin->review;
        int match[]={1,*r->shopDate!=0,*r->until!=0,!wcsncmp(r->dateBasis,L"国服",2),
                     !wcscmp(r->dateBasis,L"海外参考"),!wcscmp(r->priceBasis,L"精粹折算"),*r->pending!=0};
        int pass=skinPassesFilters(skin,tier,ownership,have);
        CHECK(chosen==(pass&&match[scope]));
        for(int k=0;k<SCOPE_COUNT;k++) expectScope[k]+=pass&&match[k];
        if(!match[scope]) continue;
        for(int k=0;k<=6;k++) expectTier[k]+=skinPassesFilters(skin,k,ownership,have);
        for(int k=0;k<=2;k++) expectOwned[k]+=skinPassesFilters(skin,tier,k,have);
    }
    CHECK(counts.beforeFilters==unfiltered);
    for(int k=0;k<SCOPE_COUNT;k++) CHECK(counts.scopes[k]==expectScope[k]);
    CHECK(counts.scopes[scope]==counts.tiers[tier]);
    for(int k=0;k<=6;k++) CHECK(counts.tiers[k]==expectTier[k]);
    for(int k=0;k<=2;k++) CHECK(counts.ownership[k]==expectOwned[k]);
    CHECK(counts.tiers[tier]==counts.ownership[ownership]);
}
int main(void) {
    testNames();
    testEdit();
    const wchar_t *terms[]={L"",L"26.24",L"神话精萃",L"267069",L"虎景姬",
        L"李青 神龙",L"Ｋ／ＤＡ",L"至臻",L"annie",L"王者",L"阿狸",L"锐雯"};
    int sets=0;
    for(size_t q=0;q<sizeof(terms)/sizeof(*terms);q++)
        for(int tier=0;tier<=6;tier++)
            for(int ownership=0;ownership<=2;ownership++)
                for(int scope=0;scope<SCOPE_COUNT;scope++){
                    checkFacets(terms[q],tier,ownership,scope);sets++;
                }
    int expected[]={1977,762,4,226,1750,275,842};
    const wchar_t *labels[]={L"",L"道聚城",L"限时展示",L"国服日期",L"海外参考",L"精粹折算",L"待核实"};
    for(int k=0;k<SCOPE_COUNT;k++){
        int n=0;
        for(int i=0;i<SKIN_COUNT;i++){
            int match=!!(scopeMask(skins+i)&(1u<<k));
            CHECK(match==skinMatches(skins+i,labels[k]));
            n+=match;
        }
        CHECK(n==expected[k]);
        SearchCounts missing={0};
        CHECK(includeSearchHit(&missing,NULL,0,0,0,1,k)==!k);
        CHECK(missing.beforeFilters==1&&missing.scopes[0]==1&&missing.tiers[0]==!k);
    }
    SearchCounts unlisted={0};
    countSearchHit(&unlisted,0,1,OWNERSHIP_ANY,1);
    CHECK(unlisted.tiers[0]==1&&!unlisted.tiers[1]&&!unlisted.ownership[0]);
    printf("PASS %d filter count combinations, spelling, unchanged IDs and unlisted items\n",sets);
    return 0;
}
