#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "../update_core.h"
#include "../update_config.h"
static int release(const char *s){char tag[64];return parseRelease(s,strlen(s),tag);}
int main(void){
 assert(!strcmp(APP_VERSION, "1.2"));
 assert(!newerVersion("v1.2",APP_VERSION) && !newerVersion("1.2.0",APP_VERSION));
 assert(newerVersion("v1.3",APP_VERSION) && newerVersion("v1.2.1", APP_VERSION));
 assert(newerVersion("v1.1","1.0"));assert(newerVersion("v1.0.1","1.0"));
 assert(newerVersion("v1.10","1.9"));assert(newerVersion("v2.0","1.99.99"));
 assert(!newerVersion("v1.0.0","1.0"));assert(!newerVersion("v0.9","1.0"));
 assert(!newerVersion("v1.1-beta","1.0"));assert(!newerVersion("1.1+build","1.0"));
 assert(!newerVersion("1.1/../../evil","1.0"));assert(!newerVersion("1.9999999999999999","1.0"));
 assert(!newerVersion("1.1.1.1.1","1.0"));assert(!newerVersion("1.","1.0"));
 assert(validRepository(L"owner/LOL-Skin-Information-Searching"));
 assert(validRepository(L"abc123/my_repo.test"));
 const wchar_t *bad[]={L"",L"owner",L"/repo",L"owner/",L"owner/../../repo",L"owner/repo?x",L"owner/repo#x",L"https://github.com/owner/repo",L"owner/..",L"owner/repo\r\n",L"-owner/repo"};
 for(size_t i=0;i<sizeof(bad)/sizeof(*bad);i++)assert(!validRepository(bad[i]));
 wchar_t path[160];
 assert(parseRepositoryInput(L" \t ",path,160)&&!*path);
 assert(parseRepositoryInput(L"  HtTpS://GitHub.Com/Org/demo-x.Git/ \t",path,160));
 assert(!wcscmp(path,L"Org/demo-x"));
 assert(parseRepositoryInput(L"Org/demo-x/",path,160)&&!wcscmp(path,L"Org/demo-x"));
 assert(parseRepositoryInput(L"a/b",path,4)&&!wcscmp(path,L"a/b"));
 assert(!parseRepositoryInput(L"a/b",path,3));
 const wchar_t *invalid[]={L"/",L" //  ",L"https://github.com/",L"https://github.com",
     L"https://github.com////",L"http://github.com/a/b",L"https://example.com/a/b",
     L"https://github.com/a/b/releases",L"a/.git",L"a/b?x",L"org repo"};
 for(size_t i=0;i<sizeof(invalid)/sizeof(*invalid);i++)
  assert(!parseRepositoryInput(invalid[i],path,160)&&!wcscmp(path,L"a/b"));
 wchar_t boundary[180];
 wmemset(boundary,L'x',141);
 boundary[39]=L'/';boundary[141]=0;
 assert(!parseRepositoryInput(boundary,path,160));
 boundary[140]=0;
 assert(parseRepositoryInput(boundary,path,160)&&wcslen(path)==140);
 assert(release("{\"tag_name\":\"v1.1\",\"draft\":false,\"prerelease\":false}"));
 assert(release("{\"body\":\"tag_name: v99.0 \\\"\",\"assets\":[{\"tag_name\":\"v999.0\"}],\"tag_name\":\"v1.0.1\",\"draft\":false,\"prerelease\":false}"));
 assert(release("{\"tag_name\":\"v1.\\u0031\",\"draft\":false,\"prerelease\":false}"));
 assert(!release("{\"tag_name\":\"v1.1\",\"draft\":true,\"prerelease\":false}"));
 assert(!release("{\"tag_name\":\"v1.1\",\"draft\":false,\"prerelease\":true}"));
 assert(!release("{\"tag_name\":\"v1.1\"}"));
 assert(!release("{\"tag_name\":\"v1.1\",\"draft\":false,\"prerelease\":false,\"tag_name\":\"v9.0\"}"));
 assert(!release("{\"tag_name\":\"v1.1\\u0000evil\",\"draft\":false,\"prerelease\":false}"));
 assert(!release("{\"tag_name\":\"v1.1\",\"draft\":false,\"prerelease\":false}evil"));
 assert(!release("{\"tag_name\":\"v1.1\",\"draft\":false,\"prerelease\":false,\"x\":01}"));
 const char *s="{\"body\":[1,true,false,null,{},[1.5e-2]],\"tag_name\":\"v1.1\",\"draft\":false,\"prerelease\":false}";
 assert(release(s));char tag[64];
 for(size_t n=0;n<strlen(s);n++)assert(!parseRelease(s,n,tag));
 /* Fixed-seed malformed byte inputs exercise bounds without network access. */
 unsigned state=137;char buffer[512];
 for(int i=0;i<20000;i++){
  size_t len=(size_t)i%sizeof(buffer);
  for(size_t k=0;k<len;k++){state=state*1664525+1013904223;buffer[k]=(char)(state>>24);}
  (void)parseRelease(buffer,len,tag);
 }
 puts("PASS: version ordering, repository validation, stable release JSON and malformed input bounds");
 return 0;
}
