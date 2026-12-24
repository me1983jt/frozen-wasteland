import pathlib,struct,zlib,hashlib
root=pathlib.Path(__file__).resolve().parents[1]; path=root/'Game-Data/patch001.dat'
def read(p):
 t,s=struct.unpack_from('<II',p,len(p)-8); pos=len(p)-8-t; n,=struct.unpack_from('<I',p,pos);pos+=4; out={}
 for _ in range(n):
  k,=struct.unpack_from('<I',p,pos);pos+=4; name=p[pos:pos+k].decode();pos+=k;c,u,s,o=struct.unpack_from('<BIII',p,pos);pos+=13; d=p[o:o+s];out[name.lower()]=zlib.decompress(d) if c else d;assert len(out[name.lower()])==u
 return out
old=read(path.read_bytes()); assert len(old)==702; new=old.copy(); overlay=root/'population/prototype-overlay'
for f in overlay.rglob('*'):
 if f.is_file() and f.suffix in ('.pro','.lst','.msg'):new[str(f.relative_to(overlay)).replace('/','\\')]=f.read_bytes()
body=bytearray(); tree=bytearray(struct.pack('<I',len(new)))
for name,d in sorted(new.items()):
 k=name.encode(); c=zlib.compress(d); flag=int(len(c)<len(d)); b=c if flag else d;tree+=struct.pack('<I',len(k))+k+struct.pack('<BIII',flag,len(d),len(b),len(body));body+=b
p=bytes(body+tree+struct.pack('<II',len(tree),len(body)+len(tree)+8)); assert read(p)==new; assert all(new[k]==v for k,v in old.items() if k not in ('proto\\critters\\critters.lst','text\\english\\game\\pro_crit.msg'));path.write_bytes(p);print(len(new),hashlib.sha256(p).hexdigest())
