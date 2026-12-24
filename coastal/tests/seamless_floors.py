from pathlib import Path
import io,zipfile,sys
import numpy as np
from PIL import Image
families={'wood','roads','sidewalk','interior','industrial'}
count=0; before=[];after=[]
def seam(a):return float(np.mean(abs(a[0]-a[-1]))+np.mean(abs(a[:,0]-a[:,-1])))
with zipfile.ZipFile(sys.argv[1]) as src,zipfile.ZipFile(sys.argv[2],'w',zipfile.ZIP_DEFLATED) as dst:
 for n in src.namelist():
  b=src.read(n)
  if n.startswith('textures/') and n.endswith('.png') and Path(n).stem.rsplit('_',1)[0] in families:
   a=np.array(Image.open(io.BytesIO(b)).convert('RGB'),dtype=float);before.append(seam(a))
   for axis in (0,1):
    t=np.moveaxis(a,axis,0); k=max(2,len(t)//8); delta=(t[-1]-t[0])/2
    for i in range(k):
     w=(1+np.cos(np.pi*i/(k-1)))/2;t[i]+=delta*w;t[-1-i]-=delta*w
   a=np.rint(a.clip(0,255)).astype('uint8');after.append(seam(a.astype(float)));assert np.array_equal(a[0],a[-1]) and np.array_equal(a[:,0],a[:,-1]); buf=io.BytesIO();Image.fromarray(a).save(buf,format='PNG');b=buf.getvalue();count+=1
  dst.writestr(n,b)
assert count==240
print(f'{count} manufactured textures: mean opposing edge mismatch {np.mean(before):.3f} -> {np.mean(after):.3f}; exact RGB edge equality passed')
