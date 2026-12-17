#include <stdio.h>
#include <locale.h>
#include "../core.h"
#include "../skins_data.h"
int main(void){
 setlocale(LC_ALL,"");
 if(DETAIL_COUNT!=11||wcscmp(detailLabels[4],L"官服稀有度"))return 3;
 int patch=0,snow=0;
 for(int i=0;i<SKIN_COUNT;i++){
  if(skinMatches(&skins[i],L"26.24")){
   patch++;
   if(skinMatches(&skins[i],L"冰雪节 2026")) snow++;
  }
 }
 if(patch!=4||snow!=3)return 14;
 wchar_t price[64];
 if(wcscmp(listPrice(L"7900点券（2012标价）",price,64),L"7900点券")||
    wcscmp(listPrice(L"100神话精粹 (首发40宝石折算)",price,64),L"100神话精粹")||
    wcscmp(listPrice(L"无独立售价",price,64),L"无独立售价"))return 10;
 for(int i=0;i<SKIN_COUNT;i++){
  if(!skinMatches(&skins[i],skins[i].id)||!skinMatches(&skins[i],skins[i].name)||!skinMatches(&skins[i],skins[i].hero))return 2;
  if(wcscmp(skins[i].cells[3],skins[i].quality)||wcscmp(skins[i].cells[5],skins[i].price))return 3;
  if(wcspbrk(skins[i].cells[4],L"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz"))return 11;
  for(int j=0;j<DETAIL_COUNT;j++)if(!skins[i].cells[j]||(j<10&&!skins[i].cells[j][0]))return 4;
  if(wcscmp(skins[i].quality,L"T0")&&wcscmp(skins[i].quality,L"T1")&&wcscmp(skins[i].quality,L"T2")&&wcscmp(skins[i].quality,L"T3")&&wcscmp(skins[i].quality,L"T4")&&wcscmp(skins[i].quality,L"T5")&&wcscmp(skins[i].quality,L"T级待核实"))return 5;
 }
 const wchar_t *queries[]={L"安妮",L"黑暗之女",L"铁哥们儿",L"奥拉夫",L"K/DA",L"kda",L"1001",L"不存在的皮肤XYZ",L"安妮 冰霜",L"李青 神龙",L"Annie",L"   "};
 const int expected[]={19,19,1,11,25,25,1,0,1,1,19,SKIN_COUNT};
 _Static_assert(sizeof(expected)/sizeof(expected[0])==sizeof(queries)/sizeof(queries[0]),"Check search cases");
 for(size_t q=0;q<sizeof(queries)/sizeof(queries[0]);q++){
  int count=0;for(int i=0;i<SKIN_COUNT;i++)count+=skinMatches(&skins[i],queries[q]);
  if(count!=expected[q]){
   fprintf(stderr,"Query %u expected %d hits, got %d\n",(unsigned)q,expected[q],count);
   return 15;
  }
 }
 Skin sample={.id=L"1001",.search=L"1001kda安妮白色",.quality=L"T3"};
 if(!skinMatches(&sample,L"　１００１　")||skinMatches(&sample,L"１００"))return 6;
 if(!skinMatches(&sample,L"Ｋ／ＤＡ　安妮")||skinMatches(&sample,L"Ｋ／ＤＡ 佐伊"))return 7;
 if(!skinPassesFilters(&sample,4,OWNERSHIP_OWNED,1)||skinPassesFilters(&sample,3,OWNERSHIP_ANY,1))return 8;
 if(!skinPassesFilters(&sample,0,OWNERSHIP_UNOWNED,0)||skinPassesFilters(&sample,4,OWNERSHIP_UNOWNED,1))return 9;
 unsigned char marks[MAX_MATCH_LABEL]={0};
 SkinQuery terms=prepareSkinQuery(L"Ｋ／ＤＡ 安妮");
 if(!labelMatchSpans(L"K/DA 安妮",7,&terms,marks)||!marks[0]||!marks[1]||
    !marks[3]||marks[4]||!marks[5]||!marks[6])return 12;
 SkinQuery id=prepareSkinQuery(L"１００１");
 if(labelMatchSpans(L"1001",4,&id,marks))return 13;
 printf("PASS %d IDs, names, heroes, folded terms, labels and filters\n",SKIN_COUNT);
 return 0;
}
