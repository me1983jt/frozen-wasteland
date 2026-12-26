import collections, pathlib, re, struct, zlib
p=pathlib.Path('Game-Data/patch001.dat').read_bytes()
total, size=struct.unpack_from('<II',p,len(p)-8); pos=len(p)-8-total
count,=struct.unpack_from('<I',p,pos);pos+=4; files={}
for _ in range(count):
 n,=struct.unpack_from('<I',p,pos);pos+=4; name=p[pos:pos+n].decode().lower();pos+=n
 c,u,s,o=struct.unpack_from('<BIII',p,pos);pos+=13
 d=p[len(p)-size+o:len(p)-size+o+s];d=zlib.decompress(d) if c else d
 assert len(d)==u and name not in files;files[name]=d
assert pos==len(p)-8 and count==14064
maps=files['data\\maps.txt'].decode('latin1');city=files['data\\city.txt'].decode('latin1');lookup=collections.defaultdict(list)
for m in re.finditer(r'^\[Map (\d+)\].*?^lookup_name\s*=\s*([^\r\n;]+)',maps,re.M|re.S):lookup[m[2].strip().lower()].append(int(m[1]))
parts=re.split(r'^\[Area (\d+)\]',city,flags=re.M);assert len(parts)//2==74
n=0
for i in range(1,len(parts),2):
 entries=re.findall(r'^entrance_(\d+)\s*=\s*([^;\r\n]+)',parts[i+1],re.M);n+=len(entries)
 assert [int(j) for j,v in entries]==list(range(len(entries))) and len(entries)<=10
 for j,v in entries:
  f=[a.strip() for a in v.split(',')];assert len(f)>=7 and len(lookup[f[3].lower()])==1,(parts[i],j,v)
print(f'{count} DAT entries, 74 areas, {n} entrance references validated')

# Coastal custom NPC script/dialogue pairs; base-game scripts may reside in master.dat.
script_names=[line.split(';')[0].strip().lower() for line in files['scripts\\scripts.lst'].decode('latin1').splitlines()]
expected={f'{prefix}{i:02d}.int' for prefix,n in [('yn',32),('kt',6),('wl',6),('og',6),('bd',6),('pt',6),('ob',6)] for i in range(1,n+1)}
for name in sorted(expected):
 assert script_names.count(name)==1,name
 assert files.get('scripts\\'+name),name
 dialog=files['text\\english\\dialog\\'+name[:-4]+'.msg'].decode('latin1')
 ids=re.findall(r'^\{(\d+)\}\{[^}]*\}\{[^}]*\}',dialog,re.M)
 assert ids and len(ids)==len(set(ids)),name
 assert {'100','101','102','103'}<=set(ids),name
print(f'{len(expected)} coastal NPC script/dialogue pairs validated')
