import runpy, json, collections, hashlib, re, pathlib
ctx=runpy.run_path('tests/check_registry.py'); files=ctx['files']; maps=ctx['maps']; registry={m[2].strip().lower()+'.map':int(m[1]) for m in re.finditer(r'^\[Map (\d+)\][^\[]*?^map_name\s*=\s*([^\r\n;]+)',maps,re.M)}
base=json.loads(pathlib.Path('population/original-manifest.json').read_text())['entries']; targets={'York':(50,['y1vill','y2beach','y3rtext','y4cape','y5out'],['resident','baker','shopkeeper','farmer']), 'Kittery':(35,['k1yard','k2town','k3rtext'],['mechanic','resident','salvager','trader']), 'Portland':(70,['p1port','p2cong','p3west','p4east'],['dockworker','resident','merchant','tailor']), 'Biddeford':(35,['bid1','bid2'],['craftsman','resident','factory worker']), 'Wells':(20,['wells1'],['farmer','resident','gardener']), 'Ogunquit':(20,['og1'],['fisherman','resident','net maker']), 'Old Orchard Beach':(35,['oob1','oob2'],['entertainer','resident','shopkeeper'])}
rows=[]
for town,(target,districts,roles) in targets.items():
 existing=[dict(e) for e in base if e['town']==town]; assert len(existing)<=target
 counts=collections.Counter(e['map_file'] for e in existing)
 for i in range(target-len(existing)):
  m=min((d+'.map' for d in districts),key=lambda m:counts[m]);counts[m]+=1
  existing.append(dict(npc_id=f'{town.lower().replace(" ","-")}-expansion-{i+1:03}',town=town,district=m[:-4],role=roles[i%len(roles)],map_file=m))
 for e in existing:
  m=e['map_file']; assert m in registry and 'maps\\'+m in files
  e.update(map_id=registry[m],map_sha256=hashlib.sha256(files['maps\\'+m]).hexdigest(),map_binding_verified=True,native_header_verified=True,tile=None,elevation=None,prototype_id=None,script_id=None,state='staged only; reconcile existing native objects and validate walkable tile before placement')
  rows.append(e)
 print(town,len(existing),dict(counts))
assert len(rows)==265 and len({e['npc_id'] for e in rows})==265
pathlib.Path('population/placement-staging.json').write_text(json.dumps({'status':'NOT SPAWNABLE','entries':rows},indent=2)+'\n')
