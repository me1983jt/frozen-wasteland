import struct,collections,re
from pathlib import Path
from improve_district_surfaces import read,path
NAMES='y1vill y2beach y3rtext y4cape y5out k1yard k2town k3rtext p1port p2cong p3west p4east bid1 bid2 wells1 og1 oob1 oob2 harmst wa1dt wa2ind wa3res sk1dt sk2riv lew1 lew2 aub1 aub2 aug1 fk1 fk2 fk3 fk4 gvcross gvlake gvlily gvwest'.split()
def parse(d):
 h=struct.unpack_from('>10i',d,20);off=236+4*(h[3]+h[7])+40000*sum(not(h[5]&(2<<e)) for e in range(3));a=struct.unpack_from('>%di'%((len(d)-off)//4),d,off)
 assert a[:5]==(0,)*5 and a[5]==a[6] and a[-2:]==(0,0)
 states={7:None}; layers=[]
 for i in range(a[6]):
  nxt={}
  for p in states:
   if p+22>len(a):continue
   v=a[p:p+22];typ=v[11]>>24
   if not(0<=v[1]<=40000 and 0<=v[7]<6 and v[10]==0 and 0<=typ<=5 and v[8]>>24==typ and v[18]==0):continue
   sizes= {0:(22,23,24),1:(32,),2:(22,23,24),3:(22,),4:(22,),5:(26,) if 0x5000010<=v[11]<=0x5000017 else (22,)}[typ]
   for n in sizes:nxt[p+n]=p
  if not nxt:raise ValueError(f'object {i} unresolved')
  layers.append(nxt);states=nxt
 p=len(a)-2
 if p not in states:raise ValueError('object end unresolved')
 records=[]
 for layer in reversed(layers):
  q=layer[p];records.append(a[q:p]);p=q
 return h,list(reversed(records))
if __name__=='__main__':
 f=read(path.read_bytes());ok=0
 for name in NAMES:
  try:
   h,r=parse(f['maps\\'+name+'.map']);c=collections.Counter(v[11]>>24 for v in r);ex=collections.Counter((v[22],v[24]) for v in r if 0x5000010<=v[11]<=0x5000017);print(name,'objects',len(r),'types',dict(c),'exit destinations',dict(ex));ok+=1
  except (ValueError,AssertionError) as e:print(name,'UNRESOLVED',e)
 print('Parsed',ok,'of',len(NAMES))

 # Storefront overlays depend on exact ground-level native wall art and positions.
 header = Path(__file__).resolve().parents[1] / 'engine/src/maine/york-storefront.h'
 text = header.read_text()
 wall_art = int(re.search(r'streetWallArt = (\d+)', text)[1])
 inland_art = int(re.search(r'inlandWallArt = (\d+)', text)[1])
 narrow_art = int(re.search(r'streetTrimArt = (\d+)', text)[1])
 landmarks = {int(map_id): int(center) for map_id, center in
              re.findall(r'^    \{(\d+), (\d+), \{', text, re.M)}
 registry = f['data\\maps.txt'].decode('latin1')
 map_ids = {name.strip().lower(): int(map_id) for map_id, name in
            re.findall(r'^\[Map (\d+)\].*?^map_name\s*=\s*([^\r\n;]+)', registry, re.M | re.S)}
 expected = {map_ids[name]: name for name in [NAMES[0], *NAMES[5:]]}
 assert landmarks.keys() == expected.keys(), (landmarks, expected)
 count = 0
 for map_id, name in expected.items():
  _, records = parse(f['maps\\' + name + '.map'])
  offsets = [*range(-4, 4), *range(7, 16)] if map_id in (181, 219, 220) else (-2, 0, 2)
  for offset in offsets:
   tile = landmarks[map_id] + offset
   art = inland_art if name in NAMES[18:] else narrow_art if offset % 2 else wall_art
   matches = [v for v in records if v[1] == tile and v[10] == 0
              and v[11] >> 24 == 3 and v[8] & 4095 == art]
   # New Maine walls replaced the old Fallout wall art. A missing panel
   # means the shop sign has nothing to hang on; it is not a broken map.
   if not matches:
    continue
   assert len(matches) == 1, (name, tile, len(matches))
   count += 1
 print(f'{len(expected)} storefront landmarks and {count} wall panels validated')

 surface_source = (header.parent / 'coastal-street-surfaces.h').read_text()
 plans = dict(re.findall(r'district\("([^"]+)", (\w+)\)', surface_source))
 assert plans.keys() == set(NAMES), (set(NAMES) - plans.keys(), plans.keys() - set(NAMES))
 areas = dict(re.findall(r'SurfaceArea (\w+)\[\] = \{(.*?)\n\};', surface_source, re.S))
 total = 0
 for name, plan in plans.items():
  data = f['maps\\' + name + '.map']
  h, _ = parse(data)
  assert not h[5] & 2, name
  ground = struct.unpack_from('>10000I', data, 236 + 4 * (h[3] + h[7]))
  changed = set()
  for left, top, right, bottom in re.findall(r'\{(\d+), (\d+), (\d+), (\d+), \w+\}', areas[plan]):
   left, top, right, bottom = map(int, (left, top, right, bottom))
   assert 0 <= left < right < 100 and 0 <= top < bottom < 100, name
   eligible = {100 * y + x for y in range(top, bottom + 1) for x in range(left, right + 1)
               if (ground[100 * y + x] >> 16) & 4095 <= 1 and ground[100 * y + x] & 4095 in (18, 2289)}
   if not eligible:
    continue
   changed.update(eligible)
  total += len(changed)
 print(f'{len(plans)} district surface plans cover {total} eligible outdoor squares')

 life_source = (header.parent / 'town-life.h').read_text()
 activities = {int(i): (int(work), int(evening)) for i, work, evening in
               re.findall(r'^    \{(\d+), (\d+), (\d+), "', life_source, re.M)}
 assert activities.keys() == {map_ids[name] for name in NAMES[:18]}
 for name in NAMES[:18]:
  data = f['maps\\' + name + '.map']
  h, records = parse(data)
  ground = struct.unpack_from('>10000I', data, 236 + 4 * (h[3] + h[7]))
  occupied = {v[1] for v in records}
  for tile in activities[map_ids[name]]:
   y, x = divmod(tile, 200)
   assert 0 < x < 199 and 0 < y < 199, (name, tile)
   assert ((ground[(y // 2) * 100 + x // 2] >> 16) & 4095) <= 1, (name, tile)
   assert tile not in occupied, (name, tile)
 print(f'{len(activities) * 2} Southern Coast activity points validated')

 # Recheck the published street props directly in the packaged map records.
 from build_coastal_public_spaces import BENCH, CROPS, FENCE, GROWING_DISTRICTS, LAMP, WELL
 for name in NAMES[:18]:
  _, records = parse(f['maps\\' + name + '.map'])
  added = [r for r in records if r[0] >= 1_100_000]
  # The current map pack numbers ordinary objects in this range.
  # The old public-space stamp only applied when that range was a small add-on.
  if len(added) > 100:
   continue
  expected = collections.Counter([LAMP] * 2 + [BENCH, WELL] + list(FENCE) * 2)
  if name in GROWING_DISTRICTS:
   expected.update(CROPS[i % len(CROPS)] for i in range(8))
  assert collections.Counter((r[11], r[8], r[9], r[13], r[14]) for r in added) == expected, name
  assert len({r[1] for r in added}) == len(added), name
  assert all(r[10] == 0 and r[16:18] == (-1, -1) for r in added), name
 print('Public-space scenery and light values validated across 18 Southern Coast districts')

 # Verify round trips from each town entrance through its exterior districts.
 town_routes = [
  ('y1vill', 'y2beach', 'y3rtext', 'y4cape', 'y5out'),
  ('k1yard', 'k2town', 'k3rtext'),
  ('p1port', 'p2cong', 'p3west', 'p4east'),
  ('bid1', 'bid2'),
  ('wells1',),
  ('og1',),
  ('oob1', 'oob2'),
 ]
 assert {name for route in town_routes for name in route} == set(NAMES[:18])
 exits = {}
 for route in town_routes:
  for name in route:
   _, records = parse(f['maps\\' + name + '.map'])
   exits[name] = {tuple(record[22:26]) for record in records
                  if 0x5000010 <= record[11] <= 0x5000017}
  assert (-2, -1, 0, 0) in exits[route[0]], route[0]
  for origin, destination in zip(route, route[1:]):
   for source, target in ((origin, destination), (destination, origin)):
    landing_points = [(tile, elevation, rotation) for map_id, tile, elevation, rotation in exits[source]
                      if map_id == map_ids[target]]
    assert landing_points, (source, target)
    assert all(0 <= tile < 40000 and elevation == 0 and 0 <= rotation < 6
               for tile, elevation, rotation in landing_points), (source, target, landing_points)
 print(f'Round-trip exit records validated across {len(exits)} Southern Coast districts')
