/* opengl32 proxy for ibb & obb: forwards everything to the system opengl32 and
   draws from client-memory copies of the index buffers. Apple's GL driver reads
   stale contents from a deleted and reused index buffer, faults, and leaves the
   context unusable (black screen). Also applies the fmodex.dll patch in patch.c. */
#include <windows.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#define IBO 0x8893
#define MAXIDX 0x100000u
extern void *tbl[]; extern const char *const names[]; extern const int nnames;
static FILE *lf; static int lines;
static void lg(const char *f,...){ if(!lf||lines>400)return; lines++; va_list a; va_start(a,f); vfprintf(lf,f,a); va_end(a); fflush(lf); }
typedef void (WINAPI *DE)(unsigned,int,unsigned,const void*);
typedef void (WINAPI *BB)(unsigned,unsigned);
typedef void (WINAPI *BD)(unsigned,int,const void*,unsigned);
typedef void (WINAPI *BS)(unsigned,int,int,const void*);
typedef void (WINAPI *DB)(int,const unsigned*);
typedef PROC (WINAPI *GP)(LPCSTR);
static DE rDE; static GP rGP; static BB rBB; static BD rBD; static BS rBS; static DB rDB;
typedef struct B{unsigned id;int size;unsigned char*d;struct B*n;}B;
static B *bufs[1024]; static unsigned cur;
static B *get(unsigned id,int mk){ B*b; for(b=bufs[id&1023];b;b=b->n) if(b->id==id) return b;
  if(!mk) return 0; b=calloc(1,sizeof*b); if(!b) return 0; b->id=id; b->n=bufs[id&1023]; bufs[id&1023]=b; return b; }
static void WINAPI xBB(unsigned t,unsigned id){ if(t==IBO) cur=id; rBB(t,id); }
static void WINAPI xBD(unsigned t,int s,const void*p,unsigned u){
  if(t==IBO&&cur&&s>=0){ B*b=get(cur,1); if(b){ free(b->d); b->d=calloc(1,s?s:1); b->size=s; if(p&&b->d) memcpy(b->d,p,s); } }
  { static int n; if(n++<60) lg("BufferData t %x id %u size %d p %p\n",t,cur,s,p);} rBD(t,s,p,u); }
static void WINAPI xBS(unsigned t,int o,int s,const void*p){
  if(t==IBO&&cur){ B*b=get(cur,0); if(b&&b->d&&o>=0&&s>=0&&s<=b->size-o&&p) memcpy(b->d+o,p,s); }
  rBS(t,o,s,p); }
static void WINAPI xDB(int n,const unsigned*ids){ int i; for(i=0;i<n;i++){ B**p=&bufs[ids[i]&1023],*b; while(*p&&(*p)->id!=ids[i]) p=&(*p)->n; if((b=*p)){*p=b->n;free(b->d);free(b);} if(ids[i]==cur)cur=0; } rDB(n,ids); }

typedef void (WINAPI *DR)(unsigned,unsigned,unsigned,int,unsigned,const void*); static DR rDR;
typedef void (WINAPI *GN)(int,unsigned*); static GN rGN;
static char last[2][160];
/* Returns client-memory indices for the bound index buffer, or NULL if unknown/invalid. */
static const void *client_idx(int count,unsigned type,const void*idx,const char*fn,unsigned mode){
  int sz=type==0x1405?4:type==0x1403?2:1,i; const unsigned char*p=idx; unsigned mx=0; B*b=0; size_t o=(size_t)idx;
  if(count<=0) return 0;
  if(cur){ b=get(cur,0); if(!b||!b->d||o>(size_t)b->size||(size_t)count>((size_t)b->size-o)/sz){ static int n; if(n++<30) lg("no shadow: %s mode %u count %d ibo %u off %u size %d\n",fn,mode,count,cur,(unsigned)o,b?b->size:-1); return 0; } p=b->d+o; }
  for(i=0;i<count;i++){ unsigned v=0; memcpy(&v,p+i*sz,sz); if(v>mx)mx=v; }
  memcpy(last[0],last[1],160); snprintf(last[1],160,"%s mode %u count %d type %u ibo %u max %u",fn,mode,count,type,cur,mx);
  if(mx>=MAXIDX){ static int n; if(n++<30) lg("BAD INDEX %s\n",last[1]); }
  return p; }
void WINAPI my_glDrawElements(unsigned mode,int count,unsigned type,const void*idx){
  const void*p=client_idx(count,type,idx,"DrawElements",mode);
  if(cur&&p&&rBB){ rBB(IBO,0); rDE(mode,count,type,p); rBB(IBO,cur); } else rDE(mode,count,type,idx); }
static void WINAPI xDR(unsigned mode,unsigned s,unsigned e,int count,unsigned type,const void*idx){
  const void*p=client_idx(count,type,idx,"DrawRange",mode);
  if(cur&&p&&rBB){ rBB(IBO,0); rDR(mode,s,e,count,type,p); rBB(IBO,cur); } else rDR(mode,s,e,count,type,idx); }
static void WINAPI xGN(int n,unsigned*ids){ static int z,t; if(n>0)ids[0]=0; rGN(n,ids); t++;
  if(n>0&&(!ids[0]?z++<5:t<40)) lg("GenPrograms #%d -> %u  prev: [%s] [%s]\n",t,ids[0],last[0],last[1]); }
int patch_fmod(HMODULE); int patch_math(HMODULE);
/* With IBBFIX_STATS=1, log frame times every 600 frames. "swap" is the time spent in SwapBuffers, mostly waiting for the display. */
typedef BOOL (WINAPI *SW)(HDC); static SW rSW;
static int cmpf(const void*a,const void*b){ float x=*(const float*)a,y=*(const float*)b; return (x>y)-(x<y); }
static BOOL WINAPI xSW(HDC dc){ static LARGE_INTEGER f,last; static float ms[600]; static double swap,sum; static int n,late; LARGE_INTEGER a,b; BOOL r; float t;
  QueryPerformanceCounter(&a); r=rSW(dc); QueryPerformanceCounter(&b); if(!f.QuadPart){ QueryPerformanceFrequency(&f); last=b; return r; }
  t=(float)((b.QuadPart-last.QuadPart)*1000.0/f.QuadPart); last=b; ms[n++]=t; sum+=t; swap+=(b.QuadPart-a.QuadPart)*1000.0/f.QuadPart; late+=t>25;
  if(n==600){ qsort(ms,n,sizeof*ms,cmpf); if(lf){ fprintf(lf,"frames: %.1f fps, median %.1f ms, 99%% %.1f, worst %.1f, over 25 ms: %d/600, work %.1f, swap %.1f\n",600000/sum,ms[300],ms[594],ms[599],late,(sum-swap)/600,swap/600); fflush(lf); } n=late=0; sum=swap=0; }
  return r; }
static void hook_swap(HMODULE m){ unsigned char*b=(unsigned char*)m; IMAGE_NT_HEADERS*nt=(IMAGE_NT_HEADERS*)(b+((IMAGE_DOS_HEADER*)b)->e_lfanew); DWORD o; void**p;
  IMAGE_IMPORT_DESCRIPTOR*d=(IMAGE_IMPORT_DESCRIPTOR*)(b+nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress);
  if(!nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress) return;
  rSW=(SW)GetProcAddress(GetModuleHandleA("gdi32.dll"),"SwapBuffers"); if(!rSW) return;
  for(;d->Name;d++) if(!lstrcmpiA((char*)b+d->Name,"gdi32.dll")) for(p=(void**)(b+d->FirstThunk);*p;p++) if(*p==(void*)rSW){ if(!VirtualProtect(p,4,PAGE_READWRITE,&o)) return; *p=(void*)xSW; VirtualProtect(p,4,o,&o); lg("frame statistics on\n"); return; } }
PROC WINAPI my_wglGetProcAddress(LPCSTR n){ PROC r=rGP(n); if(!r||!((ULONG_PTR)n>>16)) return r;
#define H(s,real,T,x) if(!strcmp(n,s)||!strcmp(n,s "ARB")){ real=(T)r; return (PROC)x; }
  if(!strcmp(n,"glDrawElements")) return (PROC)my_glDrawElements;
  H("glBindBuffer",rBB,BB,xBB) H("glBufferData",rBD,BD,xBD) H("glBufferSubData",rBS,BS,xBS) H("glDeleteBuffers",rDB,DB,xDB) H("glDrawRangeElements",rDR,DR,xDR) if(!strcmp(n,"glGenProgramsARB")){rGN=(GN)r;return (PROC)xGN;}
  return r; }
BOOL WINAPI DllMain(HINSTANCE h,DWORD why,LPVOID x){ if(why==DLL_PROCESS_ATTACH){ char p[MAX_PATH]; HMODULE m; int i,miss=0;
  DisableThreadLibraryCalls(h); GetModuleFileNameA(h,p,sizeof p-16); { char*s=strrchr(p,'\\'); strcpy(s?s+1:p,"ibbfix.log"); } lf=fopen(p,"w");
  GetSystemDirectoryA(p,sizeof p-16); strcat(p,"\\opengl32.dll"); m=LoadLibraryA(p); lg("ibb-and-obb proxy: real %s -> %p, self %p\n",p,m,h);
  if(!m||m==(HMODULE)h) return FALSE;
  for(i=0;i<nnames;i++){ tbl[i]=(void*)GetProcAddress(m,names[i]); if(!tbl[i]) miss++; } lg("exports %d missing %d\n",nnames,miss);
  rDE=(DE)GetProcAddress(m,"glDrawElements"); rGP=(GP)GetProcAddress(m,"wglGetProcAddress");
  /* ibbobb.exe imports fmodex.dll, so it is mapped by now and no audio thread runs yet. */
  lg("fmod: attach, %d\n",patch_fmod(GetModuleHandleA("fmodex.dll")));
  /* Set IBBFIX_NOMATH=1 to compare against the original code. */
  if(!getenv("IBBFIX_NOMATH")) lg("math: %d\n",patch_math(GetModuleHandleA(0)));
  if(getenv("IBBFIX_STATS")) hook_swap(GetModuleHandleA(0)); return rDE&&rGP; } return TRUE; }
