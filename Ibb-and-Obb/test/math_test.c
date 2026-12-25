/* Compares every math.c replacement with the original function inside ibbobb.exe, bit for bit. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "../math_hooks.h"
extern const struct hook math_hooks[]; int patch_math(HMODULE);
static unsigned sd=1; static unsigned rn(void){ sd^=sd<<13; sd^=sd>>17; return sd^=sd<<5; }
static float rf(void){ static const float k[]={0,-0.0f,1,-1,0.5f,1e-20f,1e20f,3}; unsigned r=rn();
  if(r%8==0) return k[(r>>8)&7]; return ((int)(rn()>>4)-(1<<27))/(float)(1<<(rn()%27+1)); }
/* ecx=self, then up to 5 stack words; restores esp whatever the callee pops */
static unsigned call(void*f,void*self,unsigned*a){ unsigned r; __asm__ volatile("movl %%esp,%%esi\n pushl 16(%%edx)\n pushl 12(%%edx)\n pushl 8(%%edx)\n pushl 4(%%edx)\n pushl (%%edx)\n call *%%eax\n movl %%esi,%%esp":"=a"(r),"+c"(self),"+d"(a):"a"(f):"esi","cc","memory","xmm0","xmm1","xmm2","xmm3","xmm4","xmm5","xmm6","xmm7"); return r; }
#define KIND(s) (!strcmp(kind,s))
int main(int c,char**v){ static float b[2][80],in[80]; int i,n,k,q,bad=0; LARGE_INTEGER f,t[3];
  /* s = floats on the stack, p = pointers, i = small integer; first letter: t = thiscall, c = cdecl */
  static const char*sig[]={"tp","tsss","tssss","tp","tp","tp","tpp","tpp","tps","tp","tps","tpp","cppp","cppp","cppp","cp","tpi","tp","tp","tpp","tpp","tpp","tpppp","tpp","tpp"};
  HMODULE m=c>1?LoadLibraryExA(v[1],0,DONT_RESOLVE_DLL_REFERENCES):0; if(!m){ printf("cannot load game\n"); return 1; }
  { unsigned short cw=0x27f; __asm__ volatile("fldcw %0"::"m"(cw)); } /* MSVC default: 53-bit; MinGW starts at 64 */
  { IMAGE_NT_HEADERS*nt=(IMAGE_NT_HEADERS*)((char*)m+((IMAGE_DOS_HEADER*)m)->e_lfanew);
    if(nt->FileHeader.TimeDateStamp!=EXE_STAMP||nt->OptionalHeader.SizeOfImage!=EXE_SIZE){ printf("different ibbobb.exe build\n"); return 1; } }
  QueryPerformanceFrequency(&f);
  for(k=0;math_hooks[k].rva;k++){ int wrong=0; void*fn[2]={(char*)m+math_hooks[k].rva,math_hooks[k].fn}; double sec[2];
    for(n=0;n<1000000;n++){ unsigned r[2],off[5]; float s[5]; for(i=0;i<80;i++) in[i]=rf(); for(i=0;i<5;i++){ off[i]=n%4?i*16:(rn()%17)*4; s[i]=rf(); } /* every 4th run may overlap, also partly */
      for(q=0;q<2;q++){ unsigned a[5]={0}; const char*z=sig[k]+1; memcpy(b[q],in,sizeof in);
        for(i=0;z[i];i++) if(z[i]=='p') a[i]=(unsigned)(b[q]+off[i]); else if(z[i]=='s') memcpy(&a[i],&s[i],4); else a[i]=n&3;
        r[q]=call(fn[q],b[q]+off[4],a); if(math_hooks[k].rva!=0x279f30) r[q]-=(unsigned)b[q]; }
      if(r[0]!=r[1]||memcmp(b[0],b[1],sizeof in)) wrong++; }
    for(q=0;q<2;q++){ unsigned a[5]; const char*z=sig[k]+1; for(i=0;i<5;i++) a[i]=z[0]&&i<(int)strlen(z)&&z[i]=='p'?(unsigned)(b[q]+i*16):0x3f800000; if(strchr(z,'i')) a[1]=1;
      QueryPerformanceCounter(&t[0]); for(n=0;n<200000;n++) call(fn[q],b[q]+64,a); QueryPerformanceCounter(&t[1]); sec[q]=(double)(t[1].QuadPart-t[0].QuadPart)/f.QuadPart/200000*1e9; }
    printf("%06x mismatches %d  original %.0f ns  new %.0f ns\n",math_hooks[k].rva,wrong,sec[0],sec[1]); bad+=wrong; }
  n=patch_math(m); printf("patch_math %d, total mismatches %d\n",n,bad); return bad||n!=k; }
