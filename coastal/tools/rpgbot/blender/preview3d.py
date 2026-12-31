"""All previews are decoded from the FRM file itself."""
import sys,os,numpy as np
from PIL import Image, ImageDraw
sys.path.insert(0,os.path.dirname(__file__)); import frm_codec as frm
PAL=frm.configured_palette()
BG=(96,90,80,255)
def rgba(px): return frm.to_rgba(px,PAL)
def strip(path, scale=4, bg=BG, label=True):
    f=frm.read_frm(path); n=f['fpd']
    cw=max(fr['w'] for d in f['dirs'] for fr in d)+4; ch=max(fr['h'] for d in f['dirs'] for fr in d)+4
    im=Image.new('RGBA',(cw*n,ch*6),bg)
    for d in range(6):
        for i,fr in enumerate(f['dirs'][d]):
            im.alpha_composite(rgba(fr['px']),(i*cw+(cw-fr['w'])//2, d*ch+ch-2-fr['h']))
    return im.resize((im.width*scale,im.height*scale),Image.NEAREST)
def engine_frames(path, d, loops=2, canvas=(140,110), hex_origin=(40,90), bg=BG):
    """place frames like fallout2-ce does: bottom-centre at tile + dir shift + cumulative frame offsets"""
    f=frm.read_frm(path); fr=f['dirs'][d]; out=[]; x,y=0,0
    for L in range(loops):
        for i,fm in enumerate(fr):
            x+=fm['ox']; y+=fm['oy']
            c=Image.new('RGBA',canvas,bg); dr=ImageDraw.Draw(c)
            bx=hex_origin[0]+f['sx'][d]+x; by=hex_origin[1]+f['sy'][d]+y
            c.alpha_composite(rgba(fm['px']),(bx-fm['w']//2, by-fm['h']+1))
            out.append(c)
    return out
def gif6(path, out, scale=3, inplace=True):
    f=frm.read_frm(path); n=f['fpd']; dur=int(1000/max(f['fps'],1))
    cw=max(fr['w'] for d in f['dirs'] for fr in d)+6; ch=max(fr['h'] for d in f['dirs'] for fr in d)+6
    frames=[]
    for i in range(n):
        im=Image.new('RGBA',(cw*6,ch),BG)
        for d in range(6):
            fr=f['dirs'][d][i]
            # in-place: anchor (bottom-centre + dir shift) fixed
            ax=d*cw+cw//2; ay=ch-6
            im.alpha_composite(rgba(fr['px']),(ax-fr['w']//2+f['sx'][d], ay-fr['h']+1+f['sy'][d]))
        frames.append(im.resize((im.width*scale,im.height*scale),Image.NEAREST).convert('RGB'))
    frames[0].save(out,save_all=True,append_images=frames[1:],duration=dur,loop=0)
def gif_engine(path,d,out,scale=3):
    f=frm.read_frm(path); dur=int(1000/max(f['fps'],1))
    fr=engine_frames(path,d)
    fr=[x.resize((x.width*scale,x.height*scale),Image.NEAREST).convert('RGB') for x in fr]
    fr[0].save(out,save_all=True,append_images=fr[1:],duration=dur,loop=0)
if __name__=='__main__':
    p=sys.argv[1]; o=sys.argv[2]; os.makedirs(o,exist_ok=True); b=os.path.splitext(os.path.basename(p))[0]
    s=strip(p); s.convert('RGB').save(f'{o}/{b}_contact_4x.jpg',quality=92); strip(p,1,(0,0,0,0)).save(f'{o}/{b}_sheet.png')
    gif6(p,f'{o}/{b}_6dir.gif')
    for d in range(6): gif_engine(p,d,f'{o}/{b}_dir{d}_engine.gif')
    print('ok',o)
