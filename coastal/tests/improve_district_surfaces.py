import pathlib,struct,zlib,hashlib,re
root=pathlib.Path(__file__).resolve().parents[1]
path=root/'Game-Data/patch001.dat'
def read(p):
 t,s=struct.unpack_from('<II',p,len(p)-8); pos=len(p)-8-t; n,=struct.unpack_from('<I',p,pos);pos+=4; out={}
 for _ in range(n):
  k,=struct.unpack_from('<I',p,pos);pos+=4; name=p[pos:pos+k].decode();pos+=k;c,u,s,o=struct.unpack_from('<BIII',p,pos);pos+=13; d=p[o:o+s];out[name]=zlib.decompress(d) if c else d;assert len(out[name])==u
 assert pos==len(p)-8
 return out
def pack(files):
 body=bytearray();tree=bytearray(struct.pack('<I',len(files)))
 for name,d in sorted(files.items()):
  k=name.encode(); c=zlib.compress(d); flag=int(len(c)<len(d)); b=c if flag else d;tree+=struct.pack('<I',len(k))+k+struct.pack('<BIII',flag,len(d),len(b),len(body));body+=b
 return bytes(body+tree+struct.pack('<II',len(tree),len(body)+len(tree)+8))
if __name__=='__main__':
 old=read(path.read_bytes());new=old.copy(); names=['k1yard','k2town','k3rtext','p1port','p2cong','p3west','p4east','bid1','bid2','wells1','og1','oob1','oob2','harmst','wa1dt','wa2ind','wa3res','sk1dt','sk2riv','lew1','lew2','aub1','aub2','aug1','fk1','fk2','fk3','fk4','gvcross','gvlake','gvlily','gvwest']; report=[]
 for name in names:
  key='maps\\'+name+'.map';d=old[key];h=struct.unpack_from('>10i',d,20);off=236+4*(h[3]+h[7]);assert h[5]&2==0
  a=list(struct.unpack_from('>10000I',d,off)); b=a.copy(); changes=0
  for y in range(2,98):
   for x in range(2,98):
    i=y*100+x
    if a[i]&4095!=2289 or (a[i]>>16)&4095!=1:continue
    # Fill narrow concave road-edge gaps only; preserve broad open spaces.
    neighbors=[a[i+j]&4095 for j in (-100,-1,1,100)]
    if neighbors.count(18)>=2:
     b[i]=(a[i]&~4095)|18;changes+=1
  if not changes: continue
  result=d[:off]+struct.pack('>10000I',*b)+d[off+40000:];assert len(result)==len(d);assert all((v&~4095)==(w&~4095) for v,w in zip(a,b));new[key]=result;report.append(f'{name}: {changes} ground tiles adjusted')
 assert sum(old[k]!=new[k] for k in old)==len(report)
 p=pack(new);assert read(p)==new;path.write_bytes(p)
 java=root/'engine/os/android/app/src/main/java/com/alexbatalov/fallout2ce/MaineData.java';s=java.read_text();s=re.sub(r'(COASTAL_PATCH_SHA256 = ")[0-9a-f]{64}',lambda m:m[1]+hashlib.sha256(p).hexdigest(),s);java.write_text(s)
 print('\n'.join(report));print('All non-map entries, map headers, roofs and object/script sections preserved.');print(hashlib.sha256(p).hexdigest())
