"""Load `objdump -d -M intel -w` output of fmodex.dll and walk its functions."""
import os,re
ins=[]; idx={}; raw={}
with open(os.environ['FMOD_DISASM']) as listing:
  for l in listing:
    m=re.match(r'\s*([0-9a-f]{8}):\t((?:[0-9a-f]{2} )+)\s*(?:\t(\S+)\s*(.*?))?\s*$',l)
    if m and m[3]:
      a=int(m[1],16); raw[a]=bytes.fromhex(m[2]); idx[a]=len(ins); ins.append((a,m[3],m[4]))
def func(a):
  """instructions reachable from entry a (follows jumps, not calls)"""
  todo=[a]; seen=set(); ext=[]
  while todo:
    x=todo.pop()
    while x in idx and x not in seen:
      seen.add(x); ad,op,ar=ins[idx[x]]
      if op.startswith('j'):
        if re.fullmatch(r'0x[0-9a-f]+',ar): todo.append(int(ar,16))
        else: ext.append((hex(ad),op,ar))
        if op=='jmp': break
      if op.startswith('ret'): break
      x=ins[idx[x]+1][0]
  return sorted(seen),ext
