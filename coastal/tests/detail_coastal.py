import hashlib,re,struct,collections
from audit_district_objects import parse,NAMES
from improve_district_surfaces import read,pack,path,root
f=read(path.read_bytes());old=f.copy()
def info(n):
 d=f['maps\\'+n+'.map'];h,r=parse(d);off=236+4*(h[3]+h[7]);return d,h,r,off,struct.unpack_from('>10000I',d,off)
# Reuse only unscripted scenery records from matching York building footprints.
refs=[info(n) for n in NAMES[:5]]
for n in NAMES[5:16]:
 d,h,r,off,t=info(n); occupied={v[1] for v in r}; walls={v[1] for v in r if v[11]>>24==3}; exits={v[1] for v in r if 0x5000010<=v[11]<=0x5000017}; nextid=max(v[0] for v in r)+1; added=[]
 def near(a,b,k):return abs(a//200-b//200)<=k and abs(a%200-b%200)<=k
 def square(p):return (p//200//2)*100+(p%200//2)
 for _,_,rr,_,tt in refs:
  rw={v[1] for v in rr if v[11]>>24==3}
  for v in rr:
   p=v[1];s=square(p)
   if v[11]>>24!=2 or len(v)!=22 or v[16]!=-1 or v[17]!=-1 or p in occupied or p==h[0] or any(near(p,e,3) for e in exits):continue
   if not any(near(p,w,3) for w in walls):continue
   if (t[s]>>16)&4095==1 or (t[s]>>16)&4095!=(tt[s]>>16)&4095 or t[s]&4095!=tt[s]&4095:continue
   if {w for w in walls if near(p,w,4)}!={w for w in rw if near(p,w,4)}:continue
   a=list(v);a[0]=nextid;nextid+=1;added.append(tuple(a));occupied.add(p)
 if not added:print(n,'no safe matches');continue
 pos=off+40000; b=bytearray(d[:pos+28]);struct.pack_into('>2i',b,pos+20,len(r)+len(added),len(r)+len(added));b.extend(d[pos+28:-8]);b.extend(b''.join(struct.pack('>22i',*v) for v in added));b.extend(d[-8:]);_,check=parse(bytes(b));assert check==r+added;f['maps\\'+n+'.map']=bytes(b);print(n,len(added),'scenery added')
p=pack(f);assert read(p)==f;path.write_bytes(p)
j=root/'engine/os/android/app/src/main/java/com/alexbatalov/fallout2ce/MaineData.java';s=j.read_text();s,n=re.subn(r'(COASTAL_PATCH_SHA256 = ")[0-9a-f]{64}',lambda m:m[1]+hashlib.sha256(p).hexdigest(),s);assert n==1;j.write_text(s)
print('Changed maps:',sum(old[k]!=f[k] for k in f))
