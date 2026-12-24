import struct,collections,hashlib,re
from audit_district_objects import parse,NAMES
from improve_district_surfaces import read,pack,path,root
f=read(path.read_bytes());old=f.copy()
def info(n):
 d=f['maps\\'+n+'.map'];h,r=parse(d);off=236+4*(h[3]+h[7]);return d,h,r,off,struct.unpack_from('>10000I',d,off)
def signature(p,w,t):
 y,x=divmod(p,200)
 if not(5<=x<195 and 5<=y<195):return None
 s=(y//2)*100+x//2
 if (t[s]>>16)&4095==1:return None
 pattern=tuple((dy,dx) for dy in range(-4,5) for dx in range(-4,5) if p+dy*200+dx in w)
 if not pattern:return None
 return (y%2,x%2,t[s],pattern)
refs=collections.defaultdict(list)
for n in NAMES[:5]:
 d,h,r,off,t=info(n);w={v[1] for v in r if v[11]>>24==3}
 for v in r:
  if v[11]>>24==2 and len(v)==22 and v[16]==v[17]==-1:
   sig=signature(v[1],w,t)
   if sig:refs[sig].append(v)
for n in NAMES[5:16]:
 d,h,r,off,t=info(n);w={v[1] for v in r if v[11]>>24==3};occ={v[1] for v in r};ex={v[1] for v in r if len(v)==26};added=[];nid=max(v[0] for v in r)+1
 for p in range(40000):
  if p in occ or p==h[0] or any(abs(p//200-e//200)<=4 and abs(p%200-e%200)<=4 for e in ex):continue
  if any(abs(p//200-v[1]//200)<=2 and abs(p%200-v[1]%200)<=2 for v in added):continue
  sig=signature(p,w,t)
  if sig not in refs:continue
  v=list(refs[sig][0]);v[0]=nid;v[1]=p;nid+=1;added.append(tuple(v));occ.add(p)
  if len(added)>=24:break
 if not added:continue
 pos=off+40000;b=bytearray(d[:pos+28]);struct.pack_into('>2i',b,pos+20,len(r)+len(added),len(r)+len(added));b.extend(d[pos+28:-8]);b.extend(b''.join(struct.pack('>22i',*v) for v in added));b.extend(d[-8:]);assert parse(bytes(b))[1]==r+added;f['maps\\'+n+'.map']=bytes(b);print(n,len(added))
p=pack(f);assert read(p)==f;path.write_bytes(p)
j=root/'engine/os/android/app/src/main/java/com/alexbatalov/fallout2ce/MaineData.java';s=j.read_text();s,n=re.subn(r'(COASTAL_PATCH_SHA256 = ")[0-9a-f]{64}',lambda m:m[1]+hashlib.sha256(p).hexdigest(),s);assert n==1;j.write_text(s)
print('changed',sum(old[k]!=f[k] for k in f))
