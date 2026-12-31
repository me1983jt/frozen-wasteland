NFRAMES=1
def pose(c,f,ppm,d=1):
    for s,sg in (('l',1),('r',-1)):
        a=c.ankle_rest(s); a.x*=0.97; c.foot(s,a,0,yaw=sg*-7)
    c.pelvis(0,0,-0.008)
    for s,sg in (('l',1),('r',-1)):
        c.aim('upperarm_'+s,(sg*0.17,0.03,-1)); c.aim('lowerarm_'+s,(sg*0.10,-0.20,-1))
        c.rotate('hand_'+s,(0,0,1),sg*-10)
        for fn in ('index','middle','ring','pinky'):
            for i in (1,2,3): c.rotate(f'{fn}_0{i}_{s}',(sg*1,0,0),-28)
