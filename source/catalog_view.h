#ifndef LOL_CATALOG_VIEW_H
#define LOL_CATALOG_VIEW_H

typedef struct {
    const wchar_t *name;
    int head, tail;
    BOOL expanded;
    int matches,available,owned,portrait;
} HeroGroup;

static HeroGroup groups[SKIN_COUNT + 1];
static int groupCount, nextSkin[SKIN_COUNT];
static BOOL rebuilding, matching[SKIN_COUNT];
static wchar_t appliedQuery[512];
static Collection activeCollection;
static unsigned unmatched[MAX_OWNED_SKINS], unmatchedCount;
static BOOL ownedCatalog[SKIN_COUNT], unmatchedMatching[MAX_OWNED_SKINS];
static int tierFilters[2], ownershipFilter;
enum { SORT_CATALOG, SORT_OWNED, SORT_PROGRESS };
static int collectionSort,collectionOrder[SKIN_COUNT];

static int compareCollectionGroups(const void *left,const void *right) {
    int a=*(const int*)left,b=*(const int*)right;
    if(collectionSort==SORT_PROGRESS){
        int first=groups[a].owned*groups[b].available,second=groups[b].owned*groups[a].available;
        if(first!=second) return first>second?-1:1;
    }
    if(groups[a].owned!=groups[b].owned) return groups[b].owned-groups[a].owned;
    return a-b;
}

static void orderCollection(void) {
    for(int i=0;i<groupCount;i++) collectionOrder[i]=i;
    if(collectionSort!=SORT_CATALOG) qsort(collectionOrder,(size_t)groupCount,sizeof(collectionOrder[0]),compareCollectionGroups);
}

static BOOL showOwnedMarker(int value) {
    return !personalPage&&value>=0&&value<SKIN_COUNT&&ownedCatalog[value];
}

static int appliedOwnershipFilter(void) {
    return !personalPage&&activeCollection.account.key[0]?ownershipFilter:OWNERSHIP_ANY;
}

static void updateFilterCaption(void) {
    wchar_t condition[32],caption[40];
    int tier=tierFilters[personalPage],ownership=appliedOwnershipFilter();
    const wchar_t *owned=ownership==OWNERSHIP_OWNED?L"已拥有":L"未拥有";
    filtersActive=tier||ownership!=OWNERSHIP_ANY;
    if(tier&&ownership!=OWNERSHIP_ANY) swprintf(condition,ARRAYSIZE(condition),L"T%d · %ls",tier-1,owned);
    else if(tier) swprintf(condition,ARRAYSIZE(condition),L"T%d",tier-1);
    else if(ownership!=OWNERSHIP_ANY) wcscpy(condition,owned);
    else wcscpy(condition,filtersOpen?L"收起筛选":personalPage?L"筛选排序":L"筛选");
    swprintf(caption,ARRAYSIZE(caption),L"%ls %ls",condition,filtersOpen?L"▴":L"▾");
    SetWindowTextW(hFilter,caption);
    InvalidateRect(hFilter,NULL,FALSE);
}

static int visibleGroups;

static void updateScrollHeading(void) {
    if(rebuilding||!hList) return;
    int value=directoryOnly?INT_MIN:rowValue(ListView_GetTopIndex(hList));
    const wchar_t *name=value>=SKIN_COUNT?L"暂无档案":value>=0?skins[value].hero:NULL;
    wchar_t title[100],existing[100]={0};
    if(name) swprintf(title,ARRAYSIZE(title),L"%ls · 皮肤",name);
    else wcscpy(title,directoryOnly?L"英雄":L"英雄与皮肤");
    LVCOLUMNW column={.mask=LVCF_TEXT,.pszText=existing,.cchTextMax=ARRAYSIZE(existing)};
    if(ListView_GetColumn(hList,0,&column)&&wcscmp(title,existing)){
        column.pszText=title;
        ListView_SetColumn(hList,0,&column);
        InvalidateRect(ListView_GetHeader(hList),NULL,FALSE);
    }
}

static BOOL collectionProgressVisible(void);

static void refreshCatalogHeader(void) {
    static BOOL showedProgress;
    BOOL progress=collectionProgressVisible();
    BOOL compact=ListView_GetItemCount(hList)==visibleGroups;
    if(directoryOnly==compact && showedProgress==progress) return;
    showedProgress=progress;
    directoryOnly=compact;
    const wchar_t *labels[]={compact?L"英雄":L"英雄与皮肤",compact?L"":L"英雄",
                             compact?L"":L"品质",compact?(progress?L"已拥有 / 图鉴":L"皮肤数量"):L"国服售价"};
    for(int i=0;i<4;i++){
        LVCOLUMNW column={.mask=LVCF_TEXT,.pszText=(LPWSTR)labels[i]};
        ListView_SetColumn(hList,i,&column);
    }
    InvalidateRect(ListView_GetHeader(hList),NULL,FALSE);
}

static void groupCatalog(void) {
    for (int i = 0; i < SKIN_COUNT; i++) {
        int group = 0;
        while (group < groupCount && wcscmp(groups[group].name, skins[i].hero)) group++;
        if (group == groupCount) {
            groups[groupCount++] = (HeroGroup){.name=skins[i].hero,.head=i,.tail=i,.portrait=portraitIndex(skins[i].id)};
        } else {
            nextSkin[groups[group].tail] = i;
            groups[group].tail = i;
        }
        groups[group].available++;
        nextSkin[i] = -1;
    }
    groups[groupCount].name = L"暂无档案的皮肤";
}

static void findUnmatched(void) {
    unmatchedCount = 0;
    unsigned matchedIds[SKIN_COUNT];
    unsigned matchCount = 0;
    for (int i = 0; i < SKIN_COUNT; i++) {
        unsigned id = (unsigned)wcstoul(skins[i].id, NULL, 10);
        ownedCatalog[i] = collectionContains(&activeCollection, id);
        if (ownedCatalog[i]) matchedIds[matchCount++] = id;
    }
    leaderCount=0;
    for(int group=0;group<groupCount;group++) {
        groups[group].owned=0;
        for(int i=groups[group].head;i>=0;i=nextSkin[i]) groups[group].owned+=ownedCatalog[i]!=0;
        if(!groups[group].owned) continue;
        unsigned position=0;
        while(position<leaderCount&&leaders[position].owned>=groups[group].owned) position++;
        if(position<ARRAYSIZE(leaders)){
            if(leaderCount<ARRAYSIZE(leaders)) leaderCount++;
            for(unsigned j=leaderCount-1;j>position;j--) leaders[j]=leaders[j-1];
            leaders[position]=(CollectionLeader){groups[group].name,group,groups[group].owned,groups[group].portrait};
        }
    }
    for(unsigned i=0;i<leaderCount;i++){
        wchar_t label[160];
        swprintf(label,ARRAYSIZE(label),L"查看%ls的收藏，已拥有 %d 款",leaders[i].name,leaders[i].owned);
        SetWindowTextW(hLeader[i],label);
    }
    orderCollection();
    for (unsigned i = 0; i < activeCollection.count; i++) {
        unsigned id = activeCollection.ids[i], j = 0;
        while (j < matchCount && matchedIds[j] != id) j++;
        if (j == matchCount) unmatched[unmatchedCount++] = id;
    }
}

static int rowValue(int row) {
    LVITEMW item = {.mask = LVIF_PARAM, .iItem = row};
    return row >= 0 && ListView_GetItem(hList, &item) ? (int)item.lParam : INT_MIN;
}

static int insertRow(int row, int value, const wchar_t *label, const wchar_t *hero,
                     const wchar_t *tier, const wchar_t *price) {
    LVITEMW item={.mask=LVIF_TEXT|LVIF_PARAM,.iItem=row,.pszText=(LPWSTR)label,.lParam=value};
    row=ListView_InsertItem(hList,&item);
    if(row>=0&&value>=0) {
        const wchar_t *columns[]={hero,tier,price};
        for(int i=0;i<(int)ARRAYSIZE(columns);i++) ListView_SetItemText(hList,row,i+1,(LPWSTR)columns[i]);
    }
    return row;
}

static int groupPortrait(int value) {
    if(value>=0||value==INT_MIN||-value-1>=groupCount) return -1;
    return groups[-value-1].portrait;
}

static BOOL collectionProgressVisible(void) {
    const wchar_t *query=appliedQuery;
    while(separator(*query)) query++;
    return personalPage && !*query && !tierFilters[1];
}

static int collectionGroupProgress(int value,int *owned) {
    if(value>=0 || value==INT_MIN || !collectionProgressVisible()) return 0;
    int group=-value-1;
    if(group>=groupCount) return 0;
    *owned=groups[group].owned;
    return groups[group].available;
}

static void heroTitle(int group, wchar_t title[128]) {
    int owned=0,total=collectionGroupProgress(-group-1,&owned);
    if(total){
        swprintf(title,128,L"%ls  %ls   ·   已拥有 %d / %d",groups[group].expanded?L"▾":L"▸",groups[group].name,owned,total);
        return;
    }
    swprintf(title,128,L"%ls  %ls   ·   %d 款",
             groups[group].expanded?L"▾":L"▸",groups[group].name,groups[group].matches);
}

static int insertGroupSkins(int row,int group) {
    if(group==groupCount) {
        for(unsigned i=0;i<unmatchedCount;i++) {
            if(!unmatchedMatching[i]) continue;
            wchar_t label[48];
            swprintf(label,ARRAYSIZE(label),L"皮肤 ID %u",unmatched[i]);
            if(insertRow(row,SKIN_COUNT+(int)i,label,L"",L"",L"")<0) break;
            row++;
        }
        return row;
    }
    for(int i=groups[group].head;i>=0;i=nextSkin[i]) {
        if(!matching[i]) continue;
        const Skin *skin=&skins[i];
        wchar_t priceText[64];
        const wchar_t *price=listPrice(skin->price,priceText,ARRAYSIZE(priceText));
        wchar_t label[180];
        const wchar_t *name=skin->name;
        if(!personalPage&&ownedCatalog[i]) {
            swprintf(label,ARRAYSIZE(label),L"%ls  · 已拥有",skin->name);
            name=label;
        }
        if(insertRow(row,i,name,skin->hero,skin->quality,price)<0) break;
        row++;
    }
    return row;
}

static void appendHero(int group) {
    wchar_t title[128];
    heroTitle(group,title);
    int row=insertRow(ListView_GetItemCount(hList),-group-1,title,NULL,NULL,NULL);
    if(row>=0&&groups[group].expanded) insertGroupSkins(row+1,group);
}

static int catalogTierIndex(const wchar_t *quality) {
    return quality[0]==L'T' && quality[1]>=L'0' && quality[1]<=L'5' && !quality[2]
        ? (int)(quality[1]-L'0') : 6;
}

static int resultCounts[7],resultOwned;
static void selectOverview(int value) {
    overviewName=NULL;
    overviewPortrait=groupPortrait(value);
    progressOwned=progressPossible=progressUnlisted=0;
    if(collectionProgressVisible()&&activeCollection.account.key[0]){
        if(value==INT_MIN){
            progressPossible=SKIN_COUNT;
            progressOwned=(int)(activeCollection.count-unmatchedCount);
            progressUnlisted=(int)unmatchedCount;
        } else progressPossible=collectionGroupProgress(value,&progressOwned);
    }
    overviewOwned=0;
    overviewHasSnapshot=!personalPage&&activeCollection.account.key[0]!=0;
    if(value==INT_MIN) {
        memcpy(overviewCounts,resultCounts,sizeof(overviewCounts));
        overviewOwned=resultOwned;
    } else if(value<0) {
        int group=-value-1;
        overviewName=groups[group].name;
        memset(overviewCounts,0,sizeof(overviewCounts));
        if(group==groupCount) overviewCounts[6]=groups[group].matches;
        else for(int i=groups[group].head;i>=0;i=nextSkin[i])
            if(matching[i]){
                overviewCounts[catalogTierIndex(skins[i].quality)]++;
                overviewOwned+=ownedCatalog[i]!=0;
            }
    } else {
        overviewTotal=0;
        return;
    }
    overviewTotal=0;
    for(int i=0;i<7;i++) overviewTotal+=overviewCounts[i];
}

static void showSelected(void) {
    int value = rowValue(ListView_GetNextItem(hList, -1, LVNI_SELECTED));
    int prior=selected;
    selected = value >= 0 && value < SKIN_COUNT ? value : -1;
    detailPortrait=selected>=0?portraitIndex(skins[selected].id):-1;
    selectOverview(value);
    if(prior!=selected) {
        KillTimer(GetParent(hCopy),2);
        SetWindowTextW(hCopy,L"复制表格");
    }
    detailMessage = noSelectionMessage;
    if (value >= SKIN_COUNT && (unsigned)(value - SKIN_COUNT) < unmatchedCount) {
        swprintf(unknownMessage, ARRAYSIZE(unknownMessage),
                 L"已拥有 · 皮肤 ID %u。当前档案没有这款皮肤的名称和其他详情。",
                 unmatched[value - SKIN_COUNT]);
        detailMessage = unknownMessage;
    }
    detailOwned=selected>=0&&ownedCatalog[selected];
    SetWindowTextW(hDetailLabel,overviewTotal?(overviewName?L"英雄概览":personalPage?L"收藏概览":L"图鉴概览"):L"皮肤详情");
    if(personalPage&&!overviewName&&overviewTotal&&!progressPossible) SetWindowTextW(hDetailLabel,L"结果概览");
    if(selected>=0) SetWindowTextW(hDetail,skins[selected].detail);
    else if(overviewTotal>0){
        wchar_t summary[360];
        int used=swprintf(summary,ARRAYSIZE(summary),L"%ls，%d 款皮肤。",overviewName?overviewName:L"当前结果",overviewTotal);
        if(progressPossible) used+=swprintf(summary+used,ARRAYSIZE(summary)-used,L"图鉴收集进度 %d / %d。",progressOwned,progressPossible);
        if(progressUnlisted) used+=swprintf(summary+used,ARRAYSIZE(summary)-used,L"另有 %d 款暂无档案。",progressUnlisted);
        if(overviewHasSnapshot) used+=swprintf(summary+used,ARRAYSIZE(summary)-used,L"已拥有 %d 款。",overviewOwned);
        for(int i=0;i<7;i++) if(overviewCounts[i]){
            wchar_t tier[]={L'T',(wchar_t)(L'0'+i),0};
            used+=swprintf(summary+used,ARRAYSIZE(summary)-used,L"%ls %d 款。",i<6?tier:(personalPage?L"未分级":L"待核实"),overviewCounts[i]);
        }
        SetWindowTextW(hDetail,summary);
    } else SetWindowTextW(hDetail,detailMessage);
    SetWindowTextW(hInspect,value>=0?L"查看详情":L"查看概览");
    SetWindowTextW(hCollectionOverview,collectionProgressVisible()?L"收藏概览":L"结果概览");
    updatePaneVisibility();
    EnableWindow(hCopy, selected >= 0);
    SendMessageW(hDetail, DETAIL_REFRESH, 0, 0);
}

static void scrollCatalogTo(int top) {
    RECT bounds;
    int count=ListView_GetItemCount(hList);
    if(!count||!ListView_GetItemRect(hList,0,&bounds,LVIR_BOUNDS)) return;
    if(top<0) top=0;
    if(top>=count) top=count-1;
    ListView_Scroll(hList,0,(top-ListView_GetTopIndex(hList))*(bounds.bottom-bounds.top));
}

static void stopGroupMotion(void) {
    if(groupMotion.first<0) return;
    KillTimer(GetParent(hList),GROUP_MOTION_TIMER);
    groups[-groupMotion.value-1].expanded=groupMotion.to!=0;
    groupMotion.first=-1;
}

static void renderCatalog(BOOL resetExpansion, int keepValue) {
    stopGroupMotion();
    wchar_t query[512];
    GetWindowTextW(hQuery, query, ARRAYSIZE(query));
    wcscpy(appliedQuery, query);
    const wchar_t *first = query;
    while (separator(*first)) first++;
    BOOL queried = *first != 0;
    displayedQuery=prepareSkinQuery(query);
    int tier=tierFilters[personalPage], ownership=appliedOwnershipFilter();
    BOOL filtering=tier||ownership!=OWNERSHIP_ANY;
    int total = 0, heroes = 0;
    BOOL queryMatched=FALSE;
    int oldTop = resetExpansion ? 0 : ListView_GetTopIndex(hList);
    rebuilding = TRUE;
    animatedRow=-1;
    hotCatalogRow=-1;
    SendMessageW(hList, WM_SETREDRAW, FALSE, 0);
    ListView_DeleteAllItems(hList);
    memset(resultCounts,0,sizeof(resultCounts));
    resultOwned=0;
    for (int i = 0; i < SKIN_COUNT; i++) {
        BOOL hit=(!personalPage||ownedCatalog[i])&&matchesPreparedQuery(&skins[i],&displayedQuery);
        queryMatched|=hit;
        matching[i]=hit&&skinPassesFilters(&skins[i],tier,ownership,ownedCatalog[i]);
        if(matching[i]){
            resultCounts[catalogTierIndex(skins[i].quality)]++;
            resultOwned+=ownedCatalog[i]!=0;
        }
    }
    for(int position=0;position<groupCount;position++) {
        int group=personalPage?collectionOrder[position]:position;
        int count=0;
        for(int i=groups[group].head;i>=0;i=nextSkin[i]) count+=matching[i];
        groups[group].matches=count;
        if(resetExpansion) groups[group].expanded=queried;
        if(!count) continue;
        heroes++;
        total+=count;
        appendHero(group);
    }
    if(resetExpansion) groups[groupCount].expanded=queried;
    if(personalPage) {
        int count=0;
        for(unsigned i=0;i<unmatchedCount;i++) {
            wchar_t id[24];
            swprintf(id,ARRAYSIZE(id),L"%u",unmatched[i]);
            Skin unknown={.id=id,.search=id};
            BOOL hit=matchesPreparedQuery(&unknown,&displayedQuery);
            queryMatched|=hit;
            unmatchedMatching[i]=!tier&&hit;
            count+=unmatchedMatching[i];
        }
        groups[groupCount].matches=count;
        resultCounts[6]+=count;
        if(count) {
            total+=count;
            appendHero(groupCount);
        }
    }
    int rows = ListView_GetItemCount(hList), choice = -1;
    if (keepValue != INT_MIN) {
        for (int row = 0; row < rows; row++) {
            if (rowValue(row) == keepValue) { choice = row; break; }
        }
    } else if (queried) {
        for (int row = 0; row < rows; row++) {
            if (rowValue(row) >= 0) { choice = row; break; }
        }
    }
    visibleGroups=heroes+(personalPage&&groups[groupCount].matches>0);
    refreshCatalogHeader();
    scrollCatalogTo(oldTop);
    if (choice >= 0) {
        ListView_SetItemState(hList, choice, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
        if (resetExpansion) ListView_EnsureVisible(hList, choice, FALSE);
    }
    SendMessageW(hList, WM_SETREDRAW, TRUE, 0);
    RedrawWindow(hList,NULL,NULL,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN);
    rebuilding = FALSE;
    updateScrollHeading();
    wchar_t label[100];
    swprintf(label, ARRAYSIZE(label), L"%d 位英雄  ·  %d 款皮肤", heroes, total);
    SetWindowTextW(hResultsLabel, queried?L"查询结果":filtering?L"筛选结果":personalPage?L"收藏目录":L"英雄目录");
    SetWindowTextW(hResultCount, label);
    updateSearchActions();
    updateFilterCaption();
    syncFilterControls();
    EmptyState state=RESULTS_AVAILABLE;
    if(!total){
        if(personalPage&&!activeCollection.account.key[0]) state=EMPTY_PROFILE;
        else if(personalPage&&!activeCollection.count) state=EMPTY_COLLECTION;
        else state=filtering&&(!queried||queryMatched)?EMPTY_FILTER:EMPTY_QUERY;
    }
    setEmptyState(state);
    showSelected();
}

static int lastGroupRow(int first) {
    int last=first,count=ListView_GetItemCount(hList);
    while(last+1<count&&rowValue(last+1)>=0) last++;
    return last;
}

static int updateGroupRows(int first,int last,int value,BOOL open) {
    int group=-value-1;
    groups[group].expanded=open;
    int selectedRow=ListView_GetNextItem(hList,-1,LVNI_SELECTED);
    BOOL removesSelection=!open&&selectedRow>first&&selectedRow<=last;
    rebuilding=TRUE;
    animatedRow=-1;
    hotCatalogRow=-1;
    SendMessageW(hList,WM_SETREDRAW,FALSE,0);
    wchar_t title[128];
    heroTitle(group,title);
    ListView_SetItemText(hList,first,0,title);
    if(open) {
        last=insertGroupSkins(first+1,group)-1;
    } else {
        for(int row=last;row>first;row--) ListView_DeleteItem(hList,row);
        if(removesSelection) {
            ListView_SetItemState(hList,first,LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED);
            ListView_SetSelectionMark(hList,first);
        }
        last=first;
    }
    refreshCatalogHeader();
    SendMessageW(hList,WM_SETREDRAW,TRUE,0);
    rebuilding=FALSE;
    updateScrollHeading();
    RECT area,rowBounds;
    GetClientRect(hList,&area);
    if(ListView_GetItemRect(hList,first,&rowBounds,LVIR_BOUNDS)&&rowBounds.top>area.top)
        area.top=rowBounds.top;
    InvalidateRect(hList,&area,TRUE);
    if(removesSelection) showSelected();
    return last;
}

static void redrawGroupMotion(void) {
    int top=ListView_GetTopIndex(hList);
    int bottom=top+ListView_GetCountPerPage(hList)+1;
    int first=groupMotion.first>top?groupMotion.first:top;
    int last=groupMotion.last<bottom?groupMotion.last:bottom;
    if(first<=last) ListView_RedrawItems(hList,first,last);
}

static void completeGroupMotion(void) {
    if(groupMotion.first<0) return;
    int first=groupMotion.first,last=groupMotion.last,value=groupMotion.value;
    BOOL collapsed=groupMotion.to==0;
    if(!collapsed) redrawGroupMotion();
    stopGroupMotion();
    if(collapsed) updateGroupRows(first,last,value,FALSE);
}

static void groupMotionTick(void) {
    if(groupMotion.first<0) return;
    ULONGLONG now=GetTickCount64();
    if(!animateControls||now-groupMotion.started>=groupMotion.duration) {
        completeGroupMotion();
        return;
    }
    groupMotion.frame=groupOpenness(now);
    redrawGroupMotion();
}

static void toggleHero(int row,int value,int direction) {
    if(row<0||value>=0||value==INT_MIN) return;
    HeroGroup *group=&groups[-value-1];
    BOOL reversing=groupMotion.first>=0&&groupMotion.value==value;
    BOOL expanded=reversing?groupMotion.to!=0:group->expanded;
    BOOL target=direction?direction>0:!expanded;
    if(target==expanded) return;
    if(reversing&&animateControls) {
        ULONGLONG now=GetTickCount64();
        groupMotion.from=groupOpenness(now);
        groupMotion.to=target?GROUP_OPEN:0;
        groupMotion.frame=groupMotion.from;
        groupMotion.started=now;
        unsigned distance=target?GROUP_OPEN-groupMotion.from:groupMotion.from;
        groupMotion.duration=45+(GROUP_DURATION-45)*distance/GROUP_OPEN;
        return;
    }
    if(groupMotion.first>=0&&!groupMotion.to&&groupMotion.first<row) {
        row-=groupMotion.last-groupMotion.first;
    } else if(reversing&&!animateControls&&target) {
        row=groupMotion.first;
    }
    completeGroupMotion();
    if(rowValue(row)!=value) return;
    int last=lastGroupRow(row);
    if(!animateControls) {
        updateGroupRows(row,last,value,target);
        return;
    }
    if(target) last=updateGroupRows(row,last,value,TRUE);
    groupMotion.value=value;
    groupMotion.first=row;
    groupMotion.last=last;
    groupMotion.from=target?0:GROUP_OPEN;
    groupMotion.to=target?GROUP_OPEN:0;
    groupMotion.frame=groupMotion.from;
    groupMotion.started=GetTickCount64();
    groupMotion.duration=GROUP_DURATION;
    if(SetTimer(GetParent(hList),GROUP_MOTION_TIMER,MOTION_FRAME,NULL)) redrawGroupMotion();
    else completeGroupMotion();
}

static void moveCatalogSelection(int row) {
    ListView_SetItemState(hList,row,LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED);
    ListView_SetSelectionMark(hList,row);
    ListView_EnsureVisible(hList,row,FALSE);
}

static void openCollectionHero(unsigned slot) {
    if(!showLeaders()||slot>=leaderCount) return;
    int value=-leaders[slot].group-1;
    completeGroupMotion();
    LVFINDINFOW find={.flags=LVFI_PARAM,.lParam=value};
    int row=ListView_FindItem(hList,-1,&find);
    if(row<0) return;
    if(compactWindow) inspectCompact(FALSE);
    SetFocus(hList);
    moveCatalogSelection(row);
    toggleHero(row,value,1);
    if(rowValue(row+1)>=0&&rowValue(row+1)!=INT_MIN)
        ListView_EnsureVisible(hList,row+1,FALSE);
}

static void catalogTreeKey(WORD key) {
    int row=ListView_GetNextItem(hList,-1,LVNI_SELECTED);
    int value=rowValue(row);
    if(value==INT_MIN) return;
    if(key==VK_LEFT&&value>=0) {
        while(--row>=0&&rowValue(row)>=0) {}
        if(row>=0) moveCatalogSelection(row);
    } else if(key==VK_RIGHT&&value<0&&groups[-value-1].expanded&&
              !(groupMotion.first>=0&&groupMotion.value==value&&!groupMotion.to)) {
        if(rowValue(row+1)>=0) moveCatalogSelection(row+1);
    } else {
        toggleHero(row,value,key==VK_LEFT?-1:key==VK_RIGHT?1:0);
    }
}

#endif
