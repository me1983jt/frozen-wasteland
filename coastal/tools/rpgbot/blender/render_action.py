import bpy,sys,math,json,os,importlib
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); import civlib as C
args=json.loads(sys.argv[sys.argv.index('--')+1])
out=args['out']; os.makedirs(out,exist_ok=True)
SS=args.get('ss',8); PPM=args.get('ppm',37)
cam=C.setup_scene(ppm=PPM,ss=SS,w=args.get('w',56),h=args.get('h',88),samples=args.get('samples',40))
ctl=C.Ctl()
act=importlib.import_module(args['action'])   # module with nframes and pose(ctl, frame, ppm)
frames=args.get('frames') or list(range(act.NFRAMES))
dirs=args.get('dirs',[0,1,2,3,4,5])
json.dump(dict(ss=SS,ppm=PPM,anchor=C.anchor_px(cam),elev=C.ELEV,action=args['action']),open(out+'/meta.json','w'))
for d in dirs:
    for f in frames:
        ctl.reset(); act.pose(ctl,f,PPM,d)
        C.render_dirs(out+'/{kind}_'+str(f)+'_{d}.png',dirs=[d],shadow=args.get('shadow',True))
print('DONE',out)
