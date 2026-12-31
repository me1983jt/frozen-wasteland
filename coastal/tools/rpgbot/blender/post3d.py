"""Hi-res Blender renders -> Fallout 2 palettised frames -> native FRM.
render dir layout: {kind}_{frame}_{dir}.png with kind c (character) and s (shadow catcher), plus meta.json {ss, anchor:[x,y]}"""
import numpy as np, json, os, sys
from PIL import Image, ImageFilter
from scipy import ndimage as ndi
sys.path.insert(0,os.path.dirname(__file__)); import frm_codec as frm
PAL=frm.configured_palette()
USABLE=np.arange(1,228)   # 0 = transparent, 228-255 = colour-cycling (never used)
def srgb2lab(rgb):
    c=rgb/255.0; c=np.where(c>0.04045,((c+0.055)/1.055)**2.4,c/12.92)
    M=np.array([[0.4124,0.3576,0.1805],[0.2126,0.7152,0.0722],[0.0193,0.1192,0.9505]])
    xyz=c@M.T/np.array([0.9505,1,1.089])
    f=np.where(xyz>0.008856,np.cbrt(xyz),7.787*xyz+16/116)
    return np.stack([116*f[...,1]-16,500*(f[...,0]-f[...,1]),200*(f[...,1]-f[...,2])],-1)
PLAB=srgb2lab(PAL[USABLE].astype(np.float64))
def quant(rgb):
    lab=srgb2lab(rgb.reshape(-1,3).astype(np.float64))
    # weight lightness a bit less than chroma so muted colours keep their hue
    d=((lab[:,None,:]-PLAB[None])**2*np.array([0.8,1.15,1.15])).sum(-1)
    return USABLE[d.argmin(1)].reshape(rgb.shape[:2]).astype(np.uint8)
SHADOW_IDX=int(quant(np.array([[[26,23,20]]]))[0,0])
def load16(p):
    a=np.asarray(Image.open(p)).astype(np.float64)
    return a/(65535.0 if a.max()>255 else 255.0)
def downscale(img, ss):
    h,w=img.shape[:2]; return img.reshape(h//ss,ss,w//ss,ss,-1).mean((1,3))
def frame_px(cpath, spath, ss, sharpen=0.8, athr=0.5, shadow_thr=0.42):
    c=load16(cpath); a=c[...,3:4]
    pm=c[...,:3]*a                                  # premultiply (Blender PNG is straight alpha)
    A=downscale(a,ss)[...,0]; P=downscale(pm,ss)
    rgb=np.where(A[...,None]>1e-4,P/np.maximum(A[...,None],1e-4),0)
    rgb=np.clip(rgb,0,1)**(1/1.0)*255
    if sharpen>0:
        blur=ndi.gaussian_filter(rgb,(0.7,0.7,0)); rgb=np.clip(rgb+sharpen*(rgb-blur),0,255)
    mask=A>=athr
    mask=ndi.binary_opening(mask,structure=np.ones((1,1)))  # no-op placeholder, keeps thin parts
    idx=np.zeros(A.shape,np.uint8)
    if mask.any(): idx[mask]=quant(rgb[mask][None])[0]
    # fill 1-2 px transparent pinholes fully enclosed by the body (threshold artefacts, never real gaps)
    filled=ndi.binary_fill_holes(mask); hl,hn=ndi.label(filled&~mask)
    for k in range(1,hn+1):
        hm=hl==k
        if hm.sum()<=2:
            ring=ndi.binary_dilation(hm)&mask
            rgb[hm]=np.median(rgb[ring],0); mask=mask|hm
    if hn: idx[mask]=quant(rgb[mask][None])[0]
    # canvas clipping guard
    hi=c[...,3]
    if hi[0].max()>0.01 or hi[:,0].max()>0.01 or hi[:,-1].max()>0.01 or hi[-1].max()>0.01:
        raise SystemExit('render touches canvas edge: '+cpath)
    if spath and os.path.exists(spath):
        s=downscale(load16(spath)[...,3:4],ss)[...,0]
        sh=(s>=shadow_thr)&~mask
        idx[sh]=SHADOW_IDX
    return idx
def build(render_dir, frames, out_frm, fps, action=0, offsets=None, single_dir=False):
    meta=json.load(open(os.path.join(render_dir,'meta.json'))); ss=meta['ss']; ax,ay=meta['anchor']
    axs=int(ax//ss); ays=int(ay//ss)   # anchor pixel (column, row) in downscaled image
    dirs=[];shifts_x=[];shifts_y=[];report={}
    for d in range(6):
        ims=[frame_px(os.path.join(render_dir,f'c_{f}_{d}.png'),os.path.join(render_dir,f's_{f}_{d}.png'),ss) for f in frames]
        ys,xs=np.nonzero(np.any(np.stack(ims)>0,0))
        m=max(axs-xs.min(), xs.max()-axs); top=ys.min(); bot=ys.max()
        w=2*m+1; below=max(0,bot-ays)
        fr=[]
        for i,im in enumerate(ims):
            crop=np.zeros((bot-top+1,w),np.uint8)
            crop[:, :]=im[top:bot+1, axs-m:axs+m+1]
            ox,oy=(offsets[d][i] if offsets else (0,0))
            fr.append(dict(px=crop,ox=ox,oy=oy))
        dirs.append(fr); shifts_x.append(0); shifts_y.append(int(below))
        report[d]=dict(w=w,h=bot-top+1,below_anchor=int(below))
    frm.write_frm(out_frm,fps,action,dirs,sx=tuple(shifts_x),sy=tuple(shifts_y))
    return report
def _check_new_output(path):
    from pathlib import Path
    p=Path(path).expanduser()
    if p.exists() or p.is_symlink():
        raise SystemExit(f'output already exists; choose a new path: {path}')
    game=os.environ.get('FO2_DIR')
    if game:
        g=Path(game).expanduser().resolve()
        if p.resolve()==g or g in p.resolve().parents:
            raise SystemExit('refusing to write inside the original Fallout 2 folder')

if __name__=='__main__':
    import argparse; ap=argparse.ArgumentParser()
    ap.add_argument('render_dir'); ap.add_argument('out'); ap.add_argument('--frames',type=int,default=1)
    ap.add_argument('--fps',type=int,default=10); ap.add_argument('--offsets_from',default=None)
    a=ap.parse_args()
    offs=None
    if a.offsets_from:
        v=frm.read_frm(a.offsets_from); offs=[[(f['ox'],f['oy']) for f in v['dirs'][d]] for d in range(6)]
    _check_new_output(a.out)
    print(build(a.render_dir,list(range(a.frames)),a.out,a.fps,offsets=offs))
