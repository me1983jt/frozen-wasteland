import json, pathlib, struct, re, collections
root=pathlib.Path(__file__).resolve().parents[1]
p=root/'population/prototype-overlay'
rows=json.loads((p/'registry.json').read_text()); staging=json.loads((root/'population/placement-staging.json').read_text())['entries']
lst=(p/'proto/critters/critters.lst').read_text().splitlines()
msgs=re.findall(r'^\{(\d+)\}\{[^}]*\}\{([^}]*)\}',(p/'text/english/game/pro_crit.msg').read_text(encoding='latin1'),re.M)
assert len(msgs)==len(dict(msgs)); msgs=dict(msgs)
assert len(rows)==265 and len(lst)==753
assert len({r['prototype_id'] for r in rows})==265
assert len({r['name'] for r in rows})==265
for r,s in zip(rows,staging):
 assert (r['npc_id'],r['map_id'])==(s['npc_id'],s['map_id'])
 pid=r['prototype_id']; index=pid & 0xffffff
 assert pid>>24==1 and 489<=index<=753
 data=(p/'proto/critters'/lst[index-1]).read_bytes(); assert len(data)==416
 v=struct.unpack('>104i',data)
 assert v[0]==pid and v[1]==index*100 and v[2]>>24==1 and v[7]==-1 and v[10]==0
 assert msgs[str(v[1])]==r['name'] and msgs[str(v[1]+1)]
 assert r['tile'] is None and r['script_id'] is None
print('265/265 candidate prototype records, list indices, names and district bindings validated; not activated')
