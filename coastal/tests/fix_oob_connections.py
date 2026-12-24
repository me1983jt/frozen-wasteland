import hashlib,re,struct
from audit_district_objects import parse
from improve_district_surfaces import read,pack,path,root
f=read(path.read_bytes());old=f.copy()
for name in ('oob1','oob2'):
 k='maps\\'+name+'.map';d=f[k];h,records=parse(d);p=236+4*(h[3]+h[7])+40000+28;b=bytearray(d);changes=0
 for v in records:
  if 0x5000010<=v[11]<=0x5000017 and v[22]>0:
   target=(347,20100,0,0) if name=='oob1' and v[22]==183 else (346,20100,0,0) if name=='oob2' else (-2,-1,0,0)
   struct.pack_into('>4i',b,p+88,*target);changes+=1
  p+=len(v)*4
 assert p==len(d)-8
 _,r=parse(bytes(b));assert all(v[22] in (-2,346,347) for v in r if 0x5000010<=v[11]<=0x5000017);f[k]=bytes(b);print(name,changes,'exit grids corrected')
assert sum(f[k]!=old[k] for k in f)==2
p=pack(f);assert read(p)==f;path.write_bytes(p)
java=root/'engine/os/android/app/src/main/java/com/alexbatalov/fallout2ce/MaineData.java';s=java.read_text();s,n=re.subn(r'(COASTAL_PATCH_SHA256 = ")[0-9a-f]{64}',lambda m:m[1]+hashlib.sha256(p).hexdigest(),s);assert n==1;java.write_text(s)
