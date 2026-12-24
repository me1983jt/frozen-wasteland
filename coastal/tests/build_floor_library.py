from PIL import Image
import numpy as np,zipfile,io,sys
from scipy.ndimage import distance_transform_edt
from pathlib import Path
z=zipfile.ZipFile(sys.argv[1]); out=Path(__file__).resolve().parents[1]/'engine/src/maine/floor-library-data.h'
families=['grass_snow','snow_ice','dirt_mud_gravel','forest','roads','sidewalk','beach','wood','interior','industrial','transitions']
files=[n for n in z.namelist() if n.startswith('tiles/') and n.endswith('.png')]; ordered=[];ranges=[]
for family in families:
 a=sorted(n for n in files if Path(n).stem.rsplit('_',1)[0]==family);ranges.append((len(ordered),len(a)));ordered+=a
assert len(ordered)==600 and all(n for _,n in ranges),ranges
with out.open('w') as f:
 f.write('#pragma once\n#include <cstdint>\nnamespace maine::floor_library {\ninline constexpr int ranges[][2]={'+','.join('{%d,%d}'%r for r in ranges)+'};\ninline constexpr uint16_t rgb[600][2880]={\n')
 for n in ordered:
  a=np.array(Image.open(io.BytesIO(z.read(n))).convert('RGBA'));assert a.shape==(36,80,4)
  mask=a[:,:,3]>0;assert mask.sum()==1536
  ix=distance_transform_edt(~mask,return_distances=False,return_indices=True);a=a[ix[0],ix[1],:3].astype('uint16')>>3
  v=(a[:,:,0]<<10)|(a[:,:,1]<<5)|a[:,:,2];f.write('{'+','.join(map(str,v.ravel()))+'},\n')
 f.write('};\n}\n')
print(ranges)
