import numpy as np, zipfile, io, csv, struct, argparse
from PIL import Image, ImageDraw
from scipy.ndimage import map_coordinates
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('source');p.add_argument('output');p.add_argument('--palette');a=p.parse_args()
out=Path(a.output);out.mkdir(exist_ok=True,parents=True)
y,x=np.mgrid[:36,:80]; x=x+.5;y=y+.5
# Engine basis (48,-12), (32,24); bounding origin shifted down 12.
u=(24*x-32*(y-12))/1536;v=(12*x+48*(y-12))/1536
mask=(u>=0)&(u<1)&(v>=0)&(v<1)
assert mask.sum()==1536
pal=None
if a.palette:
 raw=np.fromfile(a.palette,dtype=np.uint8)[:768].reshape(256,3);assert raw.max()<=63;pal=raw.astype(np.int32)*255//63
rows=[]; previews={}
with zipfile.ZipFile(a.source) as z:
 for name in sorted(z.namelist()):
  if not name.startswith('textures/') or not name.endswith('.png'):continue
  stem=Path(name).stem; src=np.asarray(Image.open(io.BytesIO(z.read(name))).convert('RGB'),dtype=float); h,w=src.shape[:2]
  rgb=np.stack([map_coordinates(src[:,:,c],[v*h-.5,u*w-.5],order=1,mode='grid-wrap') for c in range(3)],axis=-1).clip(0,255).astype('uint8')
  rgba=np.dstack((rgb,mask.astype('uint8')*255));rgba[~mask]=0
  im=Image.fromarray(rgba);im.save(out/(stem+'.png')); family=stem.rsplit('_',1)[0];previews.setdefault(family,[]).append(im)
  if pal is not None:
   pix=np.zeros((36,80),np.uint8); pix[mask]=1+((rgb[mask,None,:].astype(np.int32)-pal[None,1:228,:])**2).sum(axis=2).argmin(axis=1)
   frame=struct.pack('>HHIhh',80,36,2880,0,0)+pix.tobytes(); header=struct.pack('>IHHH12h6II',4,0,0,1,*([0]*18),len(frame)); assert len(header)==62
   (out/(stem+'.frm')).write_bytes(header+frame)
  rows.append((stem,family,int(mask.sum())))
assert len(rows)==600
# Test exact pixel coverage under engine lattice translations.
coverage=np.zeros((360,800),int)
for i in range(-5,6):
 for j in range(-5,6):
  xx=360+48*i+32*j; yy=160-12*i+24*j
  if 0<=xx<=720 and 0<=yy<=324:coverage[yy:yy+36,xx:xx+80]+=mask
assert np.all(coverage[120:220,310:490]==1)
sheet=Image.new('RGB',(800,len(previews)*105),(34,35,36));d=ImageDraw.Draw(sheet)
for k,(family,ims) in enumerate(previews.items()):
 d.text((8,k*105+4),family,fill='white')
 for j,im in enumerate(ims[:5]):sheet.paste(im.resize((160,72),Image.Resampling.NEAREST),(j*160,k*105+23),im.resize((160,72),Image.Resampling.NEAREST))
sheet.save(out/'preview.png')
with open(out/'manifest.csv','w') as f:wr=csv.writer(f);wr.writerow(['name','family','opaque_pixels']);wr.writerows(rows)
print('600 projected tiles; lattice coverage verified; FRM export:',pal is not None)
