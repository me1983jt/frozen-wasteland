"""Generate isolated native prototype overlay; do not install until placement reconciliation."""
import json, pathlib, struct, zlib, re, hashlib
root=pathlib.Path(__file__).resolve().parents[1]
p=(root/'Game-Data/patch001.dat').read_bytes(); tree,size=struct.unpack_from('<II',p,len(p)-8); pos=len(p)-8-tree; count,=struct.unpack_from('<I',p,pos);pos+=4; files={}
for _ in range(count):
 n,=struct.unpack_from('<I',p,pos);pos+=4; name=p[pos:pos+n].decode().lower();pos+=n;c,u,s,o=struct.unpack_from('<BIII',p,pos);pos+=13;d=p[len(p)-size+o:len(p)-size+o+s];files[name]=zlib.decompress(d) if c else d;assert len(files[name])==u
prefix='proto\\critters\\'; lst=files[prefix+'critters.lst'].decode('ascii').splitlines(); msg=files['text\\english\\game\\pro_crit.msg'].decode('latin1'); rows=json.loads((root/'population/placement-staging.json').read_text())['entries']; out=root/'population/prototype-overlay'; out.mkdir(exist_ok=True)
assert len(lst)==488 and len(rows)==265
first=['Avery','Morgan','Casey','Robin','Taylor','Jordan','Riley','Quinn','Jamie','Cameron','Drew','Reese','Parker','Alex','Rowan','Ellis','Blair']
last=['Ames','Bennett','Clarke','Dyer','Ellsworth','Frost','Gray','Hale','Irving','Jones','Knight','Lane','Marsh','Norton','Oakes','Page']
registry=[]
for i,r in enumerate(rows):
 num=len(lst)+1; name=f'{first[i%len(first)]} {last[i//len(first)]}'; filename=f'{num:08d}.pro'; template=files[prefix+f'{[484,485,486,487,488][i%5]:08d}.pro']; data=bytearray(template);assert len(data)==416;pid=0x01000000|num;struct.pack_into('>ii',data,0,pid,num*100);struct.pack_into('>i',data,28,-1);struct.pack_into('>i',data,40,0)
 path=out/'proto/critters'/filename;path.parent.mkdir(parents=True,exist_ok=True);path.write_bytes(data);lst.append(filename);msg+=f'\n{{{num*100}}}{{}}{{{name}}}\n{{{num*100+1}}}{{}}{{A {r["role"]} from {r["town"]}.}}\n';registry.append(dict(npc_id=r['npc_id'],name=name,prototype_id=pid,map_id=r['map_id'],role=r['role'],tile=None,script_id=None))
(out/'proto/critters/critters.lst').write_bytes(('\r\n'.join(lst)+'\r\n').encode());path=out/'text/english/game/pro_crit.msg';path.parent.mkdir(parents=True,exist_ok=True);path.write_bytes(msg.encode('latin1'));(out/'registry.json').write_text(json.dumps(registry,indent=2));assert len({r['name'] for r in registry})==265;assert len({r['prototype_id'] for r in registry})==265;assert len(lst)==753
print('265 candidate native prototypes generated; original DAT unchanged; no placements activated')
