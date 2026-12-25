/* SSE2 versions of the vector and matrix helpers in ibbobb.exe, which was built without
   inlining and with x87 code, both very slow under Rosetta. Sums use double, like the
   original x87 code at 53-bit precision, so results stay bit-identical (online play).
   Compile with -msse2 -mfpmath=sse -mincoming-stack-boundary=2. */
#include <windows.h>
#include <emmintrin.h>
#include <string.h>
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

const struct hook math_hooks[]={
  {0x2979d0,v4_copy},{0x1a5d0,v3_set},{0x297810,v4_set},{0x1a860,v3_copy},{0x2ee560,v3_copy},{0x1a120,v3_copy_to},
  {0x1ac00,v3_add},{0x2ee5a0,v3_sub},{0x1ac60,v3_scale},{0x19b90,v3_neg},{0x297ad0,v4_scale},{0x279e40,v4_add},
  {0x19cd0,v3_cross},{0x5e8c0,v3_min},{0x5e7f0,v3_max},{0x279f30,clip_flags},
  {0x1a3a0,m_row},{0x19f70,m_copy},{0x19f90,m_copy},{0x1a1e0,m_turn},{0x1a3d0,m_move},{0x1a040,m_mul},{0x19da0,m_rows},
  {0x279ad0,m_turn4},{0x278900,m_move4},{0,0}};
/* Returns the number of replaced functions, or a negative reason. Call before the game's code runs. */
int patch_math(HMODULE m){ unsigned char*b=(unsigned char*)m; IMAGE_NT_HEADERS*nt=(IMAGE_NT_HEADERS*)(b+((IMAGE_DOS_HEADER*)b)->e_lfanew); int i; DWORD o,o2;
  if(nt->FileHeader.TimeDateStamp!=EXE_STAMP||nt->OptionalHeader.SizeOfImage!=EXE_SIZE) return -2;
  for(i=0;math_hooks[i].rva;i++) if(memcmp(b+math_hooks[i].rva,"\x55\x8b\xec",3)) return -3;
  for(i=0;math_hooks[i].rva;i++){ unsigned char*p=b+math_hooks[i].rva; int r=(unsigned char*)math_hooks[i].fn-(p+5);
    if(!VirtualProtect(p,5,PAGE_EXECUTE_READWRITE,&o)) return -4; p[0]=0xe9; memcpy(p+1,&r,4); VirtualProtect(p,5,o,&o2); }
  FlushInstructionCache(GetCurrentProcess(),0,0); return i; }
