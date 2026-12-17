#ifndef LOL_SEARCH_HINTS_H
#define LOL_SEARCH_HINTS_H

/* A suggestion is always an explicit action. A miss must not quietly
   broaden a search, guess an ID or change the user's collection filters. */
enum { HINT_SEARCH,HINT_TIER,HINT_OWNER,HINT_SCOPE,HINT_COUNT=3 };
typedef struct {
    int kind,value,count,skin,priority;
    wchar_t word[HINT_WORD];
} SearchHint;
static HWND hHints[HINT_COUNT];
static SearchHint hints[HINT_COUNT];
static int hintCount;
static const wchar_t *hintHeading;

static BOOL suggestionAllowed(int i) {
    return (!personalPage||ownedCatalog[i])&&(scopeMask(skins+i)&(1u<<scopeFilters[personalPage]))&&
           skinPassesFilters(&skins[i],tierFilters[personalPage],appliedOwnershipFilter(),ownedCatalog[i]);
}

static void insertHint(SearchHint candidate) {
    if(!candidate.count) return;
    int at=0;
    while(at<hintCount&&hints[at].priority<=candidate.priority) at++;
    if(at>=HINT_COUNT) return;
    if(hintCount<HINT_COUNT) hintCount++;
    for(int i=hintCount-1;i>at;i--) hints[i]=hints[i-1];
    hints[at]=candidate;
}

static void offerSearch(const wchar_t *word,int priority) {
    if(!word||!*word||wcslen(word)>=HINT_WORD||
       (hintCount==HINT_COUNT&&priority>=hints[hintCount-1].priority)) return;
    for(int i=0;i<hintCount;i++)
        if(!_wcsicmp(hints[i].word,word)) return;
    SkinQuery query=prepareSkinQuery(word);
    if(!*query.words) return;
    SearchHint hint={.kind=HINT_SEARCH,.priority=priority,.skin=-1};
    lstrcpynW(hint.word,word,HINT_WORD);
    for(int i=0;i<SKIN_COUNT;i++) if(suggestionAllowed(i)&&matchesPreparedQuery(&skins[i],&query)){
        if(hint.skin<0) hint.skin=i;
        hint.count++;
    }
    if(personalPage&&!tierFilters[1]&&!scopeFilters[1]&&wcsspn(query.words,L"0123456789")==wcslen(query.words)){
        for(unsigned i=0;i<unmatchedCount;i++){
            wchar_t id[24];swprintf(id,ARRAYSIZE(id),L"%u",unmatched[i]);
            if(matchesPreparedQuery(&(Skin){.id=id,.search=id},&query)) hint.count++;
        }
    }
    insertHint(hint);
}

static void offerRelatedWords(void) {
    wchar_t term[HINT_WORD];
    int len=hintKey(appliedQuery,term);
    if(!len||displayedQuery.exactId) return;
    /* Reuse successful words first, before suggesting a spelling. */
    const wchar_t *part=appliedQuery;
    for(int parts=0;parts<8&&*part;parts++){
        while(separator(*part)) part++;
        const wchar_t *start=part;
        while(*part&&!separator(*part)) part++;
        size_t n=(size_t)(part-start);
        if(n&&n<HINT_WORD&&n<wcslen(appliedQuery)){
            wchar_t one[HINT_WORD];
            wmemcpy(one,start,n);
            one[n]=0;
            offerSearch(one,0);
        }
    }
    if(len<2||len>28||hintCount==HINT_COUNT) return;
    for(int g=0;g<groupCount;g++){
        const wchar_t *hero=groups[g].name;
        unsigned id=(unsigned)wcstoul(skins[groups[g].head].id,NULL,10)/1000;
        const wchar_t *title=championTitle(id);
        if(similarSpelling(term,hero,TRUE)) offerSearch(hero,1);
        if(title&&similarSpelling(term,title,FALSE)) offerSearch(title,2);
    }
    if(len<3||hintCount==HINT_COUNT) return;
    for(int i=0;i<SKIN_LINE_COUNT;i++)
        if(similarSpelling(term,skinLines[i].name,FALSE)) offerSearch(skinLines[i].name,3);
    for(int i=0;i<SKIN_COUNT;i++){
        if(!suggestionAllowed(i)) continue;
        const Skin *item=skins+i;
        if(similarSpelling(term,item->name,FALSE)) offerSearch(item->name,3);
        size_t n=wcslen(item->name),hero=wcslen(item->hero);
        if(n<=hero||n>=HINT_WORD||wcscmp(item->name+n-hero,item->hero)) continue;
        n-=hero;
        while(n&&separator(item->name[n-1])) n--;
        if(n<3) continue;
        wchar_t series[HINT_WORD];
        wmemcpy(series,item->name,n);series[n]=0;
        if(similarSpelling(term,series,FALSE)) offerSearch(series,4);
    }
}

static void prepareQueryHints(void) {
    if(personalPage&&searchCounts.catalog>0){
        hintHeading=L"也可以在收藏中查看相关英雄";
        for(int g=0;g<groupCount&&hintCount<HINT_COUNT;g++) if(groups[g].owned){
            for(int i=groups[g].head;i>=0;i=nextSkin[i]) if(matchesPreparedQuery(skins+i,&displayedQuery)){
                offerSearch(groups[g].name,0);
                break;
            }
        }
        return;
    }
    offerRelatedWords();
    if(hintCount){hintHeading=L"试试这些关键词";return;}
    hintHeading=L"搜索示例";
    const wchar_t *examples[]={PATCH_LABEL,L"李青 神龙",L"神话精萃",L"K/DA",L"冰雪节"};
    for(unsigned i=0;i<ARRAYSIZE(examples)&&hintCount<HINT_COUNT;i++) offerSearch(examples[i],6);
    for(int g=0;g<groupCount&&hintCount<HINT_COUNT;g++){
        for(int i=groups[g].head;i>=0;i=nextSkin[i]) if(suggestionAllowed(i)){
            offerSearch(skins[i].hero,7);
            break;
        }
    }
}

static void prepareFilterHints(void) {
    hintHeading=L"可用的筛选条件";
    for(int t=1;t<=6;t++) if(searchCounts.tiers[t]){
        SearchHint item={.kind=HINT_TIER,.value=t,.count=searchCounts.tiers[t],
                         .priority=-searchCounts.tiers[t],.skin=-1};
        swprintf(item.word,ARRAYSIZE(item.word),L"T%d",t-1);
        insertHint(item);
    }
    if(scopeFilters[personalPage]){
        for(int s=0;s<SCOPE_COUNT;s++) if(searchCounts.scopes[s]){
            SearchHint item={.kind=HINT_SCOPE,.value=s,.count=searchCounts.scopes[s],
                             .priority=-searchCounts.scopes[s],.skin=-1};
            lstrcpynW(item.word,s?scopeNames[s]:L"全部资料",HINT_WORD);
            insertHint(item);
        }
    }
    if(!personalPage&&appliedOwnershipFilter()!=OWNERSHIP_ANY){
        for(int o=1;o<=2;o++) if(searchCounts.ownership[o]){
            SearchHint item={.kind=HINT_OWNER,.value=o,.count=searchCounts.ownership[o],
                             .priority=-searchCounts.ownership[o],.skin=-1};
            lstrcpynW(item.word,o==OWNERSHIP_OWNED?L"已拥有":L"未拥有",HINT_WORD);
            insertHint(item);
        }
    }
}

static void prepareSearchHints(void) {
    hintCount=0;
    hintHeading=L"";
    if(emptyState==EMPTY_QUERY) prepareQueryHints();
    if(emptyState==EMPTY_FILTER) prepareFilterHints();
    for(int i=0;i<hintCount;i++){
        wchar_t caption[128];
        swprintf(caption,ARRAYSIZE(caption),L"%ls%ls  ·  %d 款",
                 hints[i].kind==HINT_SEARCH?L"搜索 ":L"筛选 ",hints[i].word,hints[i].count);
        SetWindowTextW(hHints[i],caption);
        InvalidateRect(hHints[i],NULL,FALSE);
    }
}

static void chooseSearchHint(HWND window,unsigned slot) {
    if(slot>=(unsigned)hintCount||queryComposing||!IsWindowVisible(hHints[slot])) return;
    SearchHint item=hints[slot];
    if(item.kind==HINT_TIER) tierFilters[personalPage]=item.value;
    else if(item.kind==HINT_OWNER) ownershipFilter=item.value;
    else if(item.kind==HINT_SCOPE) scopeFilters[personalPage]=item.value;
    else SetWindowTextW(hQuery,item.word);
    KillTimer(window,1);
    renderCatalog(TRUE,INT_MIN);
    SetFocus(hQuery);
    SendMessageW(hQuery,EM_SETSEL,0,-1);
}
#endif
