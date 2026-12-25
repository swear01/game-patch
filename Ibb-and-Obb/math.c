/* SSE2 versions of the vector and matrix helpers in ibbobb.exe, which was built without
   inlining and with x87 code, both very slow under Rosetta. Sums use double, like the
   original x87 code at 53-bit precision, so results stay bit-identical (online play).
   Compile with -msse2 -mfpmath=sse -mincoming-stack-boundary=2. */
#include <windows.h>
#include <emmintrin.h>
#include <string.h>
#include <stdlib.h>
#include "math_hooks.h"
#define T __attribute__((thiscall))
#define C __attribute__((cdecl))
typedef struct { float x,y,z; } V3;
static inline void put3(float*d,V3 v){ d[0]=v.x; d[1]=v.y; d[2]=v.z; }
static inline void copy4(float*d,const float*s){ _mm_storeu_ps(d,_mm_loadu_ps(s)); }
static inline V3 turn(const float*m,const float*v){ double x=v[0],y=v[1],z=v[2]; V3 r;
  r.x=(float)(m[0]*x+m[4]*y+m[8]*z); r.y=(float)(m[1]*x+m[5]*y+m[9]*z); r.z=(float)(m[2]*x+m[6]*y+m[10]*z); return r; }
static inline V3 move(const float*m,const float*v){ double x=v[0],y=v[1],z=v[2]; V3 r;
  r.x=(float)(m[0]*x+m[4]*y+m[8]*z+m[12]); r.y=(float)(m[1]*x+m[5]*y+m[9]*z+m[13]); r.z=(float)(m[2]*x+m[6]*y+m[10]*z+m[14]); return r; }

T float*v4_copy(float*d,const float*s){ copy4(d,s); return d; }
T float*v3_set(float*d,float x,float y,float z){ d[0]=x; d[1]=y; d[2]=z; return d; }
T float*v4_set(float*d,float x,float y,float z,float w){ d[0]=x; d[1]=y; d[2]=z; d[3]=w; return d; }
T float*v3_copy(float*d,const float*s){ d[0]=s[0]; d[1]=s[1]; d[2]=s[2]; return d; }
T float*v3_copy_to(const float*s,float*d){ V3 v={s[0],s[1],s[2]}; put3(d,v); return d; }
T float*v3_add(const float*a,float*d,const float*b){ V3 r={a[0]+b[0],a[1]+b[1],a[2]+b[2]}; put3(d,r); return d; }
T float*v3_sub(const float*a,float*d,const float*b){ V3 r={a[0]-b[0],a[1]-b[1],a[2]-b[2]}; put3(d,r); return d; }
T float*v3_scale(const float*a,float*d,float s){ V3 r={a[0]*s,a[1]*s,a[2]*s}; put3(d,r); return d; }
T float*v3_neg(const float*a,float*d){ V3 r={-a[0],-a[1],-a[2]}; put3(d,r); return d; }
T float*v4_scale(const float*a,float*d,float s){ _mm_storeu_ps(d,_mm_mul_ps(_mm_loadu_ps(a),_mm_set1_ps(s))); return d; }
T float*v4_add(const float*a,float*d,const float*b){ _mm_storeu_ps(d,_mm_add_ps(_mm_loadu_ps(a),_mm_loadu_ps(b))); return d; }
C float*v3_cross(float*d,const float*a,const float*b){ V3 r;
  r.x=(float)((double)a[1]*b[2]-(double)a[2]*b[1]); r.y=(float)((double)a[2]*b[0]-(double)a[0]*b[2]); r.z=(float)((double)a[0]*b[1]-(double)a[1]*b[0]); put3(d,r); return d; }
C float*v3_min(float*d,const float*a,const float*b){ V3 r={b[0]>a[0]?a[0]:b[0],b[1]>a[1]?a[1]:b[1],b[2]>a[2]?a[2]:b[2]}; put3(d,r); return d; }
C float*v3_max(float*d,const float*a,const float*b){ V3 r={b[0]<a[0]?a[0]:b[0],b[1]<a[1]?a[1]:b[1],b[2]<a[2]?a[2]:b[2]}; put3(d,r); return d; }
C unsigned clip_flags(const float*v){ float w=v[3],n=-w; return (w<v[0])|(w<v[1])<<1|(w<v[2])<<2|(n>v[0])<<3|(n>v[1])<<4|(n>v[2])<<5; }
T float*m_row(const float*m,float*d,int i){ copy4(d,m+4*i); return d; }
T float*m_copy(float*d,const float*s){ copy4(d,s); copy4(d+4,s+4); copy4(d+8,s+8); copy4(d+12,s+12); return d; }
T float*m_turn(const float*m,float*d,const float*v){ put3(d,turn(m,v)); return d; }
T float*m_move(const float*m,float*d,const float*v){ put3(d,move(m,v)); return d; }
T float*m_mul(const float*a,float*d,const float*b){ V3 r0=turn(a,b),r1=turn(a,b+4),r2=turn(a,b+8),r3=move(a,b+12);
  put3(d,r0); d[3]=0; put3(d+4,r1); d[7]=0; put3(d+8,r2); d[11]=0; put3(d+12,r3); d[15]=1; return d; }
T float*m_rows(float*d,const float*a,const float*b,const float*c,const float*e){ V3 r0={a[0],a[1],a[2]},r1={b[0],b[1],b[2]},r2={c[0],c[1],c[2]},r3={e[0],e[1],e[2]};
  put3(d,r0); d[3]=0; put3(d+4,r1); d[7]=0; put3(d+8,r2); d[11]=0; put3(d+12,r3); d[15]=1; return d; }
#define COL(i) (float)(m[i]*x+m[4+i]*y+m[8+i]*z)
#define COLT(i) (float)(m[i]*x+m[4+i]*y+m[8+i]*z+m[12+i])
T float*m_turn4(const float*m,float*d,const float*v){ double x=v[0],y=v[1],z=v[2]; float a=COL(0),b=COL(1),c=COL(2),e=COL(3); d[0]=a; d[1]=b; d[2]=c; d[3]=e; return d; }
T float*m_move4(const float*m,float*d,const float*v){ double x=v[0],y=v[1],z=v[2]; float a=COLT(0),b=COLT(1),c=COLT(2),e=COLT(3); d[0]=a; d[1]=b; d[2]=c; d[3]=e; return d; }

/* Random float in a range, called for every generated background shape. Uses the game's own rand and seed. */
static unsigned char*game;
C float rand_range(float a,float b){ double r; float t; if(a>b){ t=a; a=b; b=t; } if(!game[0x589ba8]) ((void(*)(void))(game+0x213690))();
  r=(*(int(__cdecl**)(void))(game+0x464474))()/ *(double*)(game+0x480218); return (float)(a+((double)b-a)*r); }

unsigned char**const game_base=&game;
const struct hook math_hooks[]={
  {0x2979d0,v4_copy},{0x1a5d0,v3_set},{0x297810,v4_set},{0x1a860,v3_copy},{0x2ee560,v3_copy},{0x1a120,v3_copy_to},
  {0x1ac00,v3_add},{0x2ee5a0,v3_sub},{0x1ac60,v3_scale},{0x19b90,v3_neg},{0x297ad0,v4_scale},{0x279e40,v4_add},
  {0x19cd0,v3_cross},{0x5e8c0,v3_min},{0x5e7f0,v3_max},{0x279f30,clip_flags},
  {0x1a3a0,m_row},{0x19f70,m_copy},{0x19f90,m_copy},{0x1a1e0,m_turn},{0x1a3d0,m_move},{0x1a040,m_mul},{0x19da0,m_rows},
  {0x279ad0,m_turn4},{0x278900,m_move4},{0x2136e0,rand_range},{0,0}};
/* Each spawned animation looks through the list of all of them, thousands of nodes spread over memory, to see
   whether another one shares its key times (+0x38) or values (+0x3c). Nodes are linked at +0x30, new ones go first.
   Following the links costs one cache miss after another. So remember the order of the last walk, last node first,
   and read the nodes from there, which the CPU can do in parallel. Every link is still checked against the
   remembered order, and a node is only read once its link has been confirmed, so changes are always seen.
   The result has bit 0 for the times and bit 1 for the values. The game holds the list's lock here. */
typedef void*const*NODE;
static NODE*seen; static unsigned seen_n,seen_max;
static int make_room(unsigned n){ if(n<=seen_max) return 1; NODE*p=realloc(seen,(n*2+1024)*sizeof*p); if(!p) return 0; seen=p; seen_max=n*2+1024; return 1; }
C unsigned find_shared(const char*self,void*const*head){ NODE n=*head,own=(NODE)(self+0x30),want; const void*t=*(void**)(self+0x38),*v=*(void**)(self+0x3c); unsigned r=0,i,k,rest;
#define LOOK(n) if((n)!=own) r|=((n)[2]==t)|((n)[3]==v)<<1
  /* nodes added since the last walk */
  NODE added[256]; for(k=0;k<256&&n!=head&&(!seen_n||n!=seen[seen_n-1]);n=*n){ LOOK(n); added[k++]=n; }
  if(n!=head&&k==256){ i=seen_n=0; goto walk; }
  if(n==head) seen_n=0;
  i=seen_n; if(!make_room(seen_n+k)){ seen_n=0; goto plain; }
  while(k) seen[seen_n++]=added[--k];
  if(r==3) return r;
  /* n is seen[i-1] here, or the end */
  while(i){ if(n!=seen[i-1]) break; want=*(NODE volatile*)&seen[i-1]; /* the remembered address, so the CPU need not wait for the link */
    if(i>16) _mm_prefetch((const char*)seen[i-16],_MM_HINT_T0);
    LOOK(want); n=*want; i--; if(r==3) return r; }
  if(!i&&n==head) return r;
  if(n==head){ memmove(seen,seen+i,(seen_n-i)*sizeof*seen); seen_n-=i; return r; }
walk: /* something was removed: follow the links for the rest and remember those instead */
  { static NODE*tail; static unsigned tail_max; rest=0;
    for(;n!=head;n=*n){ LOOK(n); if(rest==tail_max){ NODE*p=realloc(tail,(tail_max*2+1024)*sizeof*p); if(!p){ seen_n=0; goto plain; } tail=p; tail_max=tail_max*2+1024; } tail[rest++]=n; }
    if(k==256){ if(!make_room(rest+k)){ seen_n=0; return r; } for(i=0;i<k;i++) seen[rest+k-1-i]=added[i]; for(i=0;i<rest;i++) seen[rest-1-i]=tail[i]; seen_n=rest+k; return r; }
    if(!make_room(rest+seen_n-i)){ seen_n=0; return r; }
    memmove(seen+rest,seen+i,(seen_n-i)*sizeof*seen); seen_n+=rest-i; for(i=0;i<rest;i++) seen[rest-1-i]=tail[i]; return r; }
plain:
  for(;n!=head;n=*n) LOOK(n);
  return r; }
/* Replaces the loop at 69d016-69d0ae: this is at ebp-0x24, the flags at ebp-2 and ebp-1. */
void*list_head,*list_done;
void scan_list(void); __asm__(".globl _scan_list\n_scan_list:\n pushl _list_head\n pushl -0x24(%ebp)\n call _find_shared\n addl $8,%esp\n"
  " movb %al,%cl\n andb $1,%cl\n movb %cl,-2(%ebp)\n shrb $1,%al\n movb %al,-1(%ebp)\n jmp *_list_done\n");
/* The four loops of 69cb50, which cuts a spawned animation to a time range. They work on that function's frame f:
   f[2] start, f[3] end, f[-2] key times, f[-3] first key, f[-5] last key, f[-4] count, f[-1] destination, f[-9] source. */
#define F(i) (((float*)f)[i])
/* The indices are unsigned, as in the original: with one key left it also looks at the one before the first. */
C void trim_first(int*f){ const float*k=(float*)f[-2]; unsigned i=f[-3],n=f[-5]; float t=F(2); while(i+1<=n&&t>=k[i+1]) i++; f[-3]=i; }
C void trim_last(int*f){ const float*k=(float*)f[-2]; unsigned i=f[-3],n=f[-5]; float t=F(3); while(n-1>=i&&t<=k[n-1]) n--; f[-5]=n; }
C void trim_shift(int*f){ float*d=(float*)f[-1],t=F(2); const float*s=(float*)f[-9]; int i,n=f[-4]; for(i=0;i<n;i++) d[i]=s[i]-t; }
C void trim_copy(int*f){ memmove((void*)f[-1],(void*)f[-9],(unsigned)f[-4]*4); }
void*trim_done[4];
#define LOOP(name,i) void go_##name(void); __asm__(".globl _go_" #name "\n_go_" #name ":\n pushl %ebp\n call _" #name "\n addl $4,%esp\n jmp *_trim_done+4*" #i "\n");
LOOP(trim_first,0) LOOP(trim_last,1) LOOP(trim_shift,2) LOOP(trim_copy,3)
const struct loop trim_loops[4]={{0x29cc10,0x29cc3c,"\x8b\x4d\xf4\x83\xc1",go_trim_first,trim_first},{0x29ccc0,0x29ccec,"\x8b\x45\xec\x83\xe8",go_trim_last,trim_last},
  {0x29cd83,0x29cdb4,"\x8b\x45\xf0\x8b\x4d",go_trim_shift,trim_shift},{0x29cde2,0x29ce10,"\x8b\x55\xf0\x8b\x45",go_trim_copy,trim_copy}};
static int put_jump(unsigned char*p,const void*fn){ DWORD o,o2; int r=(const unsigned char*)fn-(p+5); if(!VirtualProtect(p,5,PAGE_EXECUTE_READWRITE,&o)) return 0;
  p[0]=0xe9; memcpy(p+1,&r,4); VirtualProtect(p,5,o,&o2); return 1; }
/* Returns the number of replaced functions, or a negative reason. Call before the game's code runs. */
int patch_math(HMODULE m){ unsigned char*b=(unsigned char*)m,*l=b+0x29d016; IMAGE_NT_HEADERS*nt=(IMAGE_NT_HEADERS*)(b+((IMAGE_DOS_HEADER*)b)->e_lfanew); int i;
  game=b;
  if(nt->FileHeader.TimeDateStamp!=EXE_STAMP||nt->OptionalHeader.SizeOfImage!=EXE_SIZE) return -2;
  for(i=0;math_hooks[i].rva;i++) if(memcmp(b+math_hooks[i].rva,"\x55\x8b\xec",3)) return -3;
  list_head=b+0x58c650; list_done=b+0x29d0ae; if(memcmp(l,"\x81\x7d\xf4",3)||memcmp(l+3,&list_head,4)) return -3;
  for(i=0;i<4;i++) if(memcmp(b+trim_loops[i].rva,trim_loops[i].bytes,5)) return -3;
  for(i=0;i<4;i++){ trim_done[i]=b+trim_loops[i].end; if(!put_jump(b+trim_loops[i].rva,(void*)trim_loops[i].go)) return -4; }
  for(i=0;math_hooks[i].rva;i++) if(!put_jump(b+math_hooks[i].rva,math_hooks[i].fn)) return -4;
  if(!put_jump(l,(void*)scan_list)) return -4;
  FlushInstructionCache(GetCurrentProcess(),0,0); return i+5; }
