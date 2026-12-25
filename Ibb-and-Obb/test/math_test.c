/* Compares every math.c replacement with the original function inside ibbobb.exe, bit for bit. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "../math_hooks.h"
extern const struct hook math_hooks[]; __attribute__((cdecl)) float rand_range(float,float); extern const struct loop trim_loops[4]; extern unsigned char**const game_base;
static int seq; static int __cdecl fake_rand(void){ return (seq=(seq*1103515245u+12345)&0x7fffffff)>>16; }
 int patch_math(HMODULE);
static unsigned sd=1; static unsigned rn(void){ sd^=sd<<13; sd^=sd>>17; return sd^=sd<<5; }
static float rf(void){ static const float k[]={0,-0.0f,1,-1,0.5f,1e-20f,1e20f,3}; unsigned r=rn();
  if(r%8==0) return k[(r>>8)&7]; return ((int)(rn()>>4)-(1<<27))/(float)(1<<(rn()%27+1)); }
/* ecx=self, then up to 5 stack words; restores esp whatever the callee pops */
static unsigned call(void*f,void*self,unsigned*a){ unsigned r; __asm__ volatile("movl %%esp,%%esi\n pushl 16(%%edx)\n pushl 12(%%edx)\n pushl 8(%%edx)\n pushl 4(%%edx)\n pushl (%%edx)\n call *%%eax\n movl %%esi,%%esp":"=a"(r),"+c"(self),"+d"(a):"a"(f):"esi","cc","memory","xmm0","xmm1","xmm2","xmm3","xmm4","xmm5","xmm6","xmm7"); return r; }
#define KIND(s) (!strcmp(kind,s))
int main(int c,char**v){ setbuf(stdout,0); static float b[2][80],in[80]; int i,n,k,q,bad=0; LARGE_INTEGER f,t[3];
  /* s = floats on the stack, p = pointers, i = small integer; first letter: t = thiscall, c = cdecl */
  static const char*sig[]={"tp","tsss","tssss","tp","tp","tp","tpp","tpp","tps","tp","tps","tpp","cppp","cppp","cppp","cp","tpi","tp","tp","tpp","tpp","tpp","tpppp","tpp","tpp","c"};
  HMODULE m=c>1?LoadLibraryExA(v[1],0,DONT_RESOLVE_DLL_REFERENCES):0; if(!m){ printf("cannot load game\n"); return 1; }
  { unsigned short cw=0x27f; __asm__ volatile("fldcw %0"::"m"(cw)); } /* MSVC default: 53-bit; MinGW starts at 64 */
  { IMAGE_NT_HEADERS*nt=(IMAGE_NT_HEADERS*)((char*)m+((IMAGE_DOS_HEADER*)m)->e_lfanew);
    if(nt->FileHeader.TimeDateStamp!=EXE_STAMP||nt->OptionalHeader.SizeOfImage!=EXE_SIZE){ printf("different ibbobb.exe build\n"); return 1; } }
  { /* Wine does not relocate a file loaded this way */ char*b=(char*)m; IMAGE_NT_HEADERS*nt=(IMAGE_NT_HEADERS*)(b+((IMAGE_DOS_HEADER*)b)->e_lfanew); IMAGE_DATA_DIRECTORY d=nt->OptionalHeader.DataDirectory[5]; DWORD o;
    IMAGE_BASE_RELOCATION*r=(void*)(b+d.VirtualAddress),*e=(void*)((char*)r+d.Size); VirtualProtect(b,EXE_SIZE,PAGE_EXECUTE_READWRITE,&o);
    if(*(void**)(b+0x29d019)!=b+0x58c650) for(;r<e&&r->SizeOfBlock;r=(void*)((char*)r+r->SizeOfBlock)) for(i=0;i<(int)(r->SizeOfBlock-8)/2;i++){ unsigned short w=((unsigned short*)(r+1))[i]; if(w>>12==3) *(int*)(b+r->VirtualAddress+(w&4095))+=b-(char*)0x400000; }
    *(void**)(b+0x464474)=fake_rand; b[0x589ba8]=1; *game_base=(unsigned char*)b; }
  QueryPerformanceFrequency(&f);
  for(k=0;math_hooks[k].rva;k++){ int wrong=0; if(math_hooks[k].fn==(void*)rand_range) continue; void*fn[2]={(char*)m+math_hooks[k].rva,math_hooks[k].fn}; double sec[2];
    for(n=0;n<300000;n++){ unsigned r[2],off[5]; float s[5]; for(i=0;i<80;i++) in[i]=rf(); for(i=0;i<5;i++){ off[i]=n%4?i*16:(rn()%17)*4; s[i]=rf(); } /* every 4th run may overlap, also partly */
      for(q=0;q<2;q++){ unsigned a[5]={0}; const char*z=sig[k]+1; memcpy(b[q],in,sizeof in);
        for(i=0;z[i];i++) if(z[i]=='p') a[i]=(unsigned)(b[q]+off[i]); else if(z[i]=='s') memcpy(&a[i],&s[i],4); else a[i]=n&3;
        r[q]=call(fn[q],b[q]+off[4],a); if(math_hooks[k].rva!=0x279f30) r[q]-=(unsigned)b[q]; }
      if(r[0]!=r[1]||memcmp(b[0],b[1],sizeof in)) wrong++; }
    for(q=0;q<2;q++){ unsigned a[5]; const char*z=sig[k]+1; for(i=0;i<5;i++) a[i]=z[0]&&i<(int)strlen(z)&&z[i]=='p'?(unsigned)(b[q]+i*16):0x3f800000; if(strchr(z,'i')) a[1]=1;
      QueryPerformanceCounter(&t[0]); for(n=0;n<200000;n++) call(fn[q],b[q]+64,a); QueryPerformanceCounter(&t[1]); sec[q]=(double)(t[1].QuadPart-t[0].QuadPart)/f.QuadPart/200000*1e9; }
    printf("%06x mismatches %d  original %.0f ns  new %.0f ns\n",math_hooks[k].rva,wrong,sec[0],sec[1]); bad+=wrong; }
  { /* the list scan: run the original loop, up to its exit, on a made-up frame and list */
    extern unsigned find_shared(const char*,void*const*); static char ob[64][0x40]; static unsigned fr[64]; unsigned char*l=(unsigned char*)m+0x29d016,*x=(unsigned char*)m+0x29d0ae; void**head=(void**)((char*)m+0x58c650); DWORD o; int j;

    unsigned char keep[3]; VirtualProtect(x,3,PAGE_EXECUTE_READWRITE,&o); memcpy(keep,x,3); x[0]=0x5d; x[1]=0xc3; /* pop ebp; ret */
    for(i=k=0;math_hooks[k].rva;k++); for(j=0;j<200000;j++){ int c=rn()%64+1,w=rn()%c,g; void**pv=head; unsigned e; void*go=l;
      for(i=0;i<c;i++){ *(unsigned*)(ob[i]+0x38)=rn()%40; *(unsigned*)(ob[i]+0x3c)=rn()%40; *pv=ob[i]+0x30; pv=(void**)(ob[i]+0x30); } *pv=head;
      fr[60-9]=(unsigned)ob[w]; fr[60-3]=(unsigned)*head; ((char*)(fr+60))[-1]=((char*)(fr+60))[-2]=0;
      __asm__ volatile("pushl %%ebp\n pushl $1f\n pushl %%ebp\n movl %%ebx,%%ebp\n jmp *%%eax\n1: popl %%ebp":"+a"(go):"b"(fr+60):"ecx","edx","cc","memory");
      e=((unsigned char*)(fr+60))[-2]|((unsigned char*)(fr+60))[-1]<<1; g=find_shared(ob[w],head); bad+=g!=(int)e; }
    memcpy(x,keep,3);
    { /* the same answers while nodes come and go, in a long list */ static char o2[3000][0x40]; static int in[3000]; int live=0,turn; void*hd[2]={hd,hd},**p;
      for(turn=0;turn<60000;turn++){ int burst=rn()%500==0?600:rn()%4,q; for(q=0;q<burst;q++){ int w=rn()%3000; p=(void**)(o2[w]+0x30);
            if(in[w]&&(live>2500||rn()%8==0)){ ((void**)p[0])[1]=p[1]; *(void**)p[1]=p[0]; p[0]=p[1]=0; in[w]=0; live--; }
            else if(!in[w]){ p[0]=hd[0]; p[1]=hd; ((void**)hd[0])[1]=p; hd[0]=p; in[w]=1; live++; } }
        { int w=rn()%3000; unsigned e=0; for(q=0;q<3;q++){ int y=rn()%3000; *(unsigned*)(o2[y]+0x38)=rn()%4000; *(unsigned*)(o2[y]+0x3c)=rn()%4000; }
          for(p=hd[0];p!=hd;p=*p) if((char*)p-0x30!=o2[w]) e|=(p[2]==*(void**)(o2[w]+0x38))|(p[3]==*(void**)(o2[w]+0x3c))<<1;
          bad+=find_shared(o2[w],hd)!=e; } } printf("changing list, mismatches so far %d\n",bad); }
    for(i=0;i<4;i++){ static int f1[24],f2[24]; static float g1[81],g2[81]; float*k1=g1+1,*k2=g2+1; /* the original may read one before the first key */ int*p1=f1+12,*p2=f2+12,z,c,lo,hi; l=(unsigned char*)m+trim_loops[i].rva; x=(unsigned char*)m+trim_loops[i].end;
      VirtualProtect(x,3,PAGE_EXECUTE_READWRITE,&o); memcpy(keep,x,3); x[0]=0x5d; x[1]=0xc3;
      for(j=0;j<200000;j++){ void*go=l; float t=-5; c=rn()%40+2; for(z=0;z<80;z++) k1[z]=j%50?(t+=(rn()%4)/4.0f):rf(); g1[0]=-1000; /* so it stops there */ memcpy(g2,g1,sizeof g1); lo=rn()%c; hi=lo+rn()%(c-lo); if(i==0) hi=c-1;
        p1[-2]=(int)k1; p1[-3]=lo; p1[-5]=hi; p1[-4]=c; p1[-1]=(int)k1; p1[-9]=(int)(k1+rn()%30); t=(int)(rn()%140)/4.0f-6; memcpy(p1+2,&t,4); memcpy(p1+3,&t,4);
        memcpy(p2-12,p1-12,sizeof f1); p2[-2]=p2[-1]=(int)k2; p2[-9]=(int)k2+(p1[-9]-(int)k1);
        __asm__ volatile("pushl %%ebp\n pushl $1f\n pushl %%ebp\n movl %%ebx,%%ebp\n jmp *%%eax\n1: popl %%ebp":"+a"(go):"b"(p1):"ecx","edx","cc","memory");
        trim_loops[i].fn(p2); bad+=memcmp(g1,g2,sizeof g1)!=0||p1[-3]!=p2[-3]||p1[-5]!=p2[-5]; }
      memcpy(x,keep,3); printf("trim loop %d, mismatches so far %d\n",i,bad); }
    { float(*f0)(float,float)=(void*)((char*)m+0x2136e0); for(j=0;j<300000;j++){ float a=rf(),b=rf(),r0,r1; seq=j; r0=f0(a,b); seq=j; r1=rand_range(a,b); bad+=memcmp(&r0,&r1,4)!=0; } }
    printf("list scan done, mismatches so far %d\n",bad); }
  n=patch_math(m); printf("patch_math %d, total mismatches %d\n",n,bad); return bad||n!=k+5; }
