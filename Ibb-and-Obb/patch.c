#define FM_STAMP 0x4f7c721du
#define FM_SIZE 0x14e000u
/* Redirects slow x87 routines of the game's fmodex.dll to SSE2 equivalents. */
#include <windows.h>
#include <string.h>
#include "sites.c"
extern unsigned char sse_begin[]; extern const unsigned fxoff[],hkoff[]; extern void **fxptr[]; extern void *hkptr[];
char fmimg[4];
/* returns number of hooked functions, or a negative reason */
int patch_fmod(HMODULE m){
  unsigned char*b=(unsigned char*)m; IMAGE_NT_HEADERS*nt; int i; DWORD o; static int done; if(done) return done; if(!m) return -1;
  nt=(IMAGE_NT_HEADERS*)(b+((IMAGE_DOS_HEADER*)b)->e_lfanew);
  if(nt->FileHeader.TimeDateStamp!=FM_STAMP||nt->OptionalHeader.SizeOfImage!=FM_SIZE) return -2;
  for(i=0;hkoff[i];i++) if(memcmp(b+hkoff[i],"\x55\x8b\xec",3)) return -3;
  for(i=0;sitefix[i]!=0xffffffffu;i++){ unsigned v; memcpy(&v,sse_begin+sitefix[i],4); v=v-(unsigned)fmimg+(unsigned)b; memcpy(sse_begin+sitefix[i],&v,4); }
  for(i=0;fxoff[i];i++) *fxptr[i]=b+fxoff[i];
  VirtualProtect(sse_begin,1,PAGE_EXECUTE_READWRITE,&o); FlushInstructionCache(GetCurrentProcess(),0,0);
  for(i=0;hkoff[i];i++){ unsigned char*p=b+hkoff[i]; int r=(unsigned char*)hkptr[i]-(p+5); DWORD o2;
    if(!VirtualProtect(p,5,PAGE_EXECUTE_READWRITE,&o)) return -4; p[0]=0xe9; memcpy(p+1,&r,4); VirtualProtect(p,5,o,&o2); }
  FlushInstructionCache(GetCurrentProcess(),0,0); return done=i; }
