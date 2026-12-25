"""Translate x87 functions of fmodex.dll into SSE2 (GNU as, Intel syntax).

Usage: FMOD_DISASM=listing x87_to_sse2.py OUTPUT ADDRESS...

The x87 register stack depth is tracked statically: every stack slot becomes an
xmm register (0-5) or a spill slot, holding a double. Anything the translator
does not understand stops the build instead of producing a guess.
"""
import re,sys
from disasm import ins,idx,func,raw
outfile,fnargs=sys.argv[1],sys.argv[2:]
LO,HI=0x10000000,0x10160000
calls=set(); out=[]; E=out.append
class Bad(Exception): pass
def ab(s):
  s=re.sub(r'\bds:0x([0-9a-f]+)',lambda m:'[0x%s]'%m[1],s)
  def r(m):
    v=int(m[0],16); return '_fmimg+0x%x'%(v-LO) if LO<=v<HI else m[0]
  return re.sub(r'0x[0-9a-f]+',r,s)
def gen(a):
  seen,ext=func(a)
  if ext: raise Bad('indirect %s'%ext[:2])
  I=[ins[idx[x]] for x in seen]
  if I[0][1:]!=('push','ebp') or I[1][1:]!=('mov','ebp,esp'): raise Bad('frame')
  N=0; subat=seen[1]
  if I[2][1]=='sub' and I[2][2].startswith('esp,'): N=int(I[2][2][4:],16); subat=seen[2]
  if any('xmm' in r for _,_,r in I): raise Bad('has sse')
  base=N+104; mem=lambda s:'QWORD PTR [ebp-%d]'%(base-8*s); SW='BYTE PTR [ebp-%d]'%(base-64)
  loc=lambda s:'xmm%d'%s if s<6 else mem(s)
  S=set(seen); lab=lambda x:'L%x'%x
  # depth dataflow
  dep={a:0}; todo=[a]; 
  def eff(ad,op):
    if op[0]!='f': return 0
    if op in('fld','fild','fld1','fldz'): return 1
    if op in('fucompp','fcompp'): return -2
    if op in('fstp','fistp','fcomp','fucomp','faddp','fmulp','fsubp','fsubrp','fdivp','fdivrp'): return -1
    if op in('fadd','fmul','fsub','fsubr','fdiv','fdivr','fst','fxch','fabs','fchs','fnstsw'): return 0
    raise Bad('op '+op)
  while todo:
    x=todo.pop(); ad,op,ar=ins[idx[x]]; d=dep[x]+eff(ad,op)
    if d<0 or d>8: raise Bad('depth %d at %x'%(d,x))
    if op.startswith('ret'):
      if d: raise Bad('ret depth %d'%d)
      continue
    nx=[]
    if op.startswith('j'): nx.append(int(ar,16))
    if op!='jmp': nx.append(ins[idx[x]+1][0])
    for y in nx:
      if y in dep:
        if dep[y]!=d: raise Bad('merge %x %d/%d'%(y,dep[y],d))
      else: dep[y]=d; todo.append(y)
  E('.globl _sse_%x\n_sse_%x:'%(a,a)); prev=None
  for x in seen:
    ad,op,ar=ins[idx[x]]; d=dep[x]; st=lambda k:loc(d-1-k)
    if prev is not None and ins[idx[prev]+1][0]!=x and not (ins[idx[prev]][1]=='jmp' or ins[idx[prev]][1].startswith('ret')): raise Bad('gap')
    prev=x; E('L%x:'%x); A=ab(ar)
    if op[0]!='f':
      if op=='call':
        t=int(ar,16); calls.add(t)
        for s in range(min(d,6)): E(' movsd %s,xmm%d'%(mem(s),s))
        E(' call DWORD PTR [_fx_%x]'%t)
        for s in range(min(d,6)): E(' movsd xmm%d,%s'%(s,mem(s)))
      elif op.startswith('j'): E(' %s %s'%(op,lab(int(ar,16))))
      elif (op,ar)==('pop','ebp'): E(' lea esp,[ebp]\n pop ebp')
      else: E(' %s %s'%(op,A))
      if x==subat: E(' lea esp,[esp-112]')
      continue
    b=raw[ad]; b0,b1=b[0],b[1]; r=b1&7; ismem=b1<0xc0; reg=(b1>>3)&7
    def src(t='xmm7'):  # memory operand -> t as double
      if 'QWORD' in ar: E(' movsd %s,%s'%(t,A))
      elif 'DWORD' in ar: E(' cvtss2sd %s,%s'%(t,A))
      else: raise Bad('mem '+ar)
      return t
    def put(s,v):
      if loc(s)!=v: E(' movsd %s,%s'%(loc(s),v) if 'PTR' in loc(s) or 'PTR' in v else ' movapd %s,%s'%(loc(s),v))
    def arith(kind,dst,other,rev):   # dst = dst op other, rev: other op dst
      o={'add':'addsd','mul':'mulsd','sub':'subsd','div':'divsd'}[kind]
      if not rev and dst.startswith('xmm'): E(' %s %s,%s'%(o,dst,other)); return
      first,second=(other,dst) if rev else (dst,other)
      t='xmm6'; E(' %s %s,%s'%('movsd' if 'PTR' in first else 'movapd',t,first)); E(' %s %s,%s'%(o,t,second))
      E(' %s %s,%s'%('movsd' if 'PTR' in dst else 'movapd',dst,t))
    K={0:('add',0),1:('mul',0),4:('sub',0),5:('sub',1),6:('div',0),7:('div',1)}
    if op=='fld':
      if ismem:
        t=loc(d); 
        if t.startswith('xmm'): src(t)
        else: src(); E(' movsd %s,xmm7'%t)
      else:
        s=st(r)
        if 'PTR' in s: E(' movsd xmm7,'+s); s='xmm7'
        put(d,s)
    elif op=='fild':
      if 'DWORD' not in ar: raise Bad('fild '+ar)
      E(' cvtsi2sd xmm7,%s'%A); put(d,'xmm7')
    elif op in('fld1','fldz'): E(' movsd xmm7,QWORD PTR [_c_%s]'%op); put(d,'xmm7')
    elif op in('fst','fstp'):
      if ismem:
        if 'QWORD' in ar:
          s=st(0)
          if 'PTR' in s: E(' movsd xmm7,'+s); s='xmm7'
          E(' movsd %s,%s'%(A,s))
        elif 'DWORD' in ar: E(' cvtsd2ss xmm7,%s\n movss %s,xmm7'%(st(0),A))
        else: raise Bad('fst '+ar)
      elif r:
        s=st(0)
        if 'PTR' in s: E(' movsd xmm7,'+s); s='xmm7'
        put(d-1-r,s)
    elif op=='fistp':
      if 'DWORD' not in ar: raise Bad('fistp')
      s=st(0); 
      if 'PTR' in s: E(' movsd xmm7,'+s); s='xmm7'
      E(' cvtpd2dq xmm7,%s\n movd %s,xmm7'%(s,A))
    elif op=='fxch':
      E(' %s xmm7,%s'%('movsd' if 'PTR' in st(0) else 'movapd',st(0))); E(' %s xmm6,%s'%('movsd' if 'PTR' in st(r) else 'movapd',st(r)))
      put(d-1,'xmm6'); put(d-1-r,'xmm7')
    elif op in('fabs','fchs'):
      E(' %s xmm7,%s\n movsd xmm6,QWORD PTR [_c_%s]\n %s xmm7,xmm6'%('movsd' if 'PTR' in st(0) else 'movapd',st(0),op,'andpd' if op=='fabs' else 'xorpd')); put(d-1,'xmm7')
    elif op=='fnstsw':
      if ar!='ax': raise Bad('fnstsw')
      E(' mov al,0\n mov ah,%s'%SW)
    elif 'com' in op:
      if ismem: src(); o='xmm7'
      else: o=st(1) if op.endswith('pp') else st(r)
      s=st(0)
      if 'PTR' in s: E(' movsd xmm6,'+s); s='xmm6'
      E(' pushfd\n push eax\n ucomisd %s,%s\n lahf\n mov %s,ah\n pop eax\n popfd'%(s,o,SW))
    else:
      if ismem:
        if reg in(2,3) or b0 not in(0xd8,0xdc): raise Bad('arith %x'%ad)
        k,rev=K[reg]; src(); arith(k,st(0),'xmm7',rev)
      elif b0==0xd8: k,rev=K[reg]; arith(k,st(0),st(r),rev)
      elif b0 in(0xdc,0xde): # /4 = FSUBR(P): sti=st0-sti ; /5 = FSUB(P): sti=sti-st0
        k,rev=K[reg]; rev=(reg in(4,6)); arith(k,st(r),st(0),rev)
      else: raise Bad('enc %x'%ad)
  return a
done=[]
for f in fnargs:
  try: done.append(gen(int(f,16)))
  except Bad as e: sys.exit('cannot translate %s: %s'%(f,e))
with open(outfile,'w') as f:
  f.write('.intel_syntax noprefix\n.section .sse,"xw"\n.globl _sse_begin\n_sse_begin:\n'+'\n'.join(out)+'\n.data\n.balign 16\n_c_fld1: .double 1.0\n_c_fldz: .double 0.0\n_c_fabs: .quad 0x7fffffffffffffff\n_c_fchs: .quad 0x8000000000000000\n')
  C=sorted(calls)
  f.write(''.join('_fx_%x: .long 0\n'%c for c in C))
  f.write('.globl _fxoff\n.globl _fxptr\n_fxoff: '+''.join('.long 0x%x\n'%(c-LO) for c in C)+'.long 0\n_fxptr: '+''.join('.long _fx_%x\n'%c for c in C)+'.long 0\n')
  f.write('.globl _hkoff\n.globl _hkptr\n_hkoff: '+''.join('.long 0x%x\n'%(c-LO) for c in done)+'.long 0\n_hkptr: '+''.join('.long _sse_%x\n'%c for c in done)+'.long 0\n')
