# Blender-side library: scene, rig controls, Fallout camera, rendering
import bpy, math, json, os
from mathutils import Vector, Matrix, Quaternion, Euler
from bpy_extras.object_utils import world_to_camera_view
ELEV=25.4            # deg, derived from vanilla HMJMPSAB NE/E offset ratios (dy/dx)
DIR_ANG=[60,0,-60,-120,180,120]   # FO2 order NE,E,SE,SW,W,NW (obj_types.h ROTATION_*)
DIRN=['NE','E','SE','SW','W','NW']
def setup_scene(ppm=37, ss=8, w=56, h=88, samples=48):
    sc=bpy.context.scene
    sc.render.engine='CYCLES'; sc.cycles.device='CPU'; sc.cycles.samples=samples
    device=os.environ.get('MFW_RENDER_DEVICE','CPU').upper()
    if device not in ('CPU','CUDA','OPTIX'):
        raise SystemExit('MFW_RENDER_DEVICE must be CPU, CUDA or OPTIX')
    if device!='CPU':
        prefs=bpy.context.preferences.addons['cycles'].preferences
        prefs.compute_device_type=device
        prefs.get_devices()
        found=False
        for dev in prefs.devices:
            dev.use=(dev.type==device)
            found=found or dev.use
        if not found:
            raise SystemExit(f'No {device} device found; check the NVIDIA driver or use MFW_RENDER_DEVICE=CPU')
        sc.cycles.device='GPU'
    sc.cycles.use_denoising=True; sc.cycles.denoiser='OPENIMAGEDENOISE'
    sc.render.film_transparent=True
    sc.render.resolution_x=w*ss; sc.render.resolution_y=h*ss; sc.render.resolution_percentage=100
    sc.view_settings.view_transform='Standard'; sc.view_settings.look='None'
    sc.render.image_settings.file_format='PNG'; sc.render.image_settings.color_mode='RGBA'; sc.render.image_settings.color_depth='16'
    sc.cycles.max_bounces=4; sc.render.threads_mode='AUTO'
    cam=bpy.data.objects.get('FOCam')
    if not cam:
        cd=bpy.data.cameras.new('FOCam'); cam=bpy.data.objects.new('FOCam',cd); sc.collection.objects.link(cam)
    cam.data.type='ORTHO'; cam.data.sensor_fit='VERTICAL'; cam.data.ortho_scale=h/ppm
    e=math.radians(ELEV); D=20
    zc=0.80  # world height kept near image centre
    cam.rotation_euler=(math.pi/2-e,0,0)
    cam.location=Vector((0,-D*math.cos(e),D*math.sin(e)))+Vector((0,0,zc))-Vector((0,0,0))
    # shift so that ground origin sits low in the frame
    cam.data.shift_y=0.0; sc.camera=cam
    bpy.context.view_layer.update()
    # snap the ground anchor (world origin) to the centre of a sprite pixel
    ax,ay=anchor_px(cam)
    tx=(math.floor(ax/ss))*ss+ss/2; ty=(math.floor(ay/ss))*ss+ss/2
    right=cam.matrix_world.to_3x3()@Vector((1,0,0)); up=cam.matrix_world.to_3x3()@Vector((0,1,0))
    cam.location+= right*(-(tx-ax)/(ss*ppm)) + up*((ty-ay)/(ss*ppm))
    bpy.context.view_layer.update()
    # key light from upper-left (screen), soft fill from world
    sun=bpy.data.objects.get('Key')
    if not sun:
        ld=bpy.data.lights.new('Key','SUN'); sun=bpy.data.objects.new('Key',ld); sc.collection.objects.link(sun)
    sun.data.energy=3.8; sun.data.angle=math.radians(8)
    d=Vector((0.5,0.3,-0.81)).normalized()   # light travel direction: from left, slightly front, above
    sun.rotation_euler=d.to_track_quat('-Z','Y').to_euler()
    fill=bpy.data.objects.get('Fill')
    if not fill:
        ld=bpy.data.lights.new('Fill','SUN'); fill=bpy.data.objects.new('Fill',ld); sc.collection.objects.link(fill)
    fill.data.energy=1.1; fill.data.angle=math.radians(40)
    fill.rotation_euler=Vector((-0.5,0.75,-0.35)).normalized().to_track_quat('-Z','Y').to_euler()
    w_=sc.world or bpy.data.worlds.new('W'); sc.world=w_; w_.use_nodes=True
    bg=w_.node_tree.nodes['Background']; bg.inputs[0].default_value=(0.42,0.42,0.40,1); bg.inputs[1].default_value=0.55
    ss_=bpy.data.objects.get('ShadowSun')
    if not ss_:
        ld=bpy.data.lights.new('ShadowSun','SUN'); ss_=bpy.data.objects.new('ShadowSun',ld); sc.collection.objects.link(ss_)
    ss_.data.energy=4; ss_.data.angle=math.radians(4)
    ss_.rotation_euler=Vector((0.22,0.10,-0.97)).normalized().to_track_quat('-Z','Y').to_euler(); ss_.hide_render=True
    # shadow catcher ground
    g=bpy.data.objects.get('Ground')
    if not g:
        bpy.ops.mesh.primitive_plane_add(size=6); g=bpy.context.object; g.name='Ground'
    g.is_shadow_catcher=True; g.hide_render=True
    return cam
def anchor_px(cam):
    sc=bpy.context.scene
    co=world_to_camera_view(sc,cam,Vector((0,0,0)))
    return (co.x*sc.render.resolution_x, (1-co.y)*sc.render.resolution_y)
# ---------- rig control ----------
class Ctl:
    def __init__(s):
        s.rig=bpy.data.objects['CivRig']; s.arm=s.rig.data
        s.rest={b.name:b.matrix_local.copy() for b in s.arm.bones}
        s.leg=(s.rest['thigh_l'].translation-s.rest['calf_l'].translation).length+(s.rest['calf_l'].translation-s.rest['foot_l'].translation).length
        for side in 'lr': s._ik(side)
    def _ik(s,side):
        name='IK_'+side
        e=bpy.data.objects.get(name)
        if not e:
            e=bpy.data.objects.new(name,None); bpy.context.scene.collection.objects.link(e)
            p=bpy.data.objects.new('Pole_'+side,None); bpy.context.scene.collection.objects.link(p)
            e.parent=s.rig; p.parent=s.rig
            pb=s.rig.pose.bones['calf_'+side]
            c=pb.constraints.new('IK'); c.target=e; c.pole_target=p; c.chain_count=2; c.pole_angle=math.radians(-90)
            fb=s.rig.pose.bones['foot_'+side]
            c2=fb.constraints.new('COPY_ROTATION'); c2.target=e
        s.__dict__['ik_'+side]=bpy.data.objects[name]; s.__dict__['pole_'+side]=bpy.data.objects['Pole_'+side]
    def reset(s):
        for pb in s.rig.pose.bones:
            pb.rotation_mode='QUATERNION'; pb.rotation_quaternion=(1,0,0,0); pb.location=(0,0,0); pb.scale=(1,1,1)
        bpy.context.view_layer.update()
    def upd(s): bpy.context.view_layer.update()
    def rotate(s,bname,axis,deg):
        """rotate bone by deg about an armature-space axis, on top of current pose (applied in bone-local via conjugation)"""
        pb=s.rig.pose.bones[bname]; s.upd()
        M=pb.matrix.to_3x3().normalized()
        q=Quaternion(Vector(axis).normalized(),math.radians(deg))
        newM=(q.to_matrix()@M)
        mat=newM.to_4x4(); mat.translation=pb.matrix.translation
        pb.matrix=mat; s.upd()
    def aim(s,bname,direction,twist_axis=None):
        pb=s.rig.pose.bones[bname]; s.upd()
        cur=(pb.tail-pb.head).normalized(); d=Vector(direction).normalized()
        q=cur.rotation_difference(d)
        mat=(q.to_matrix()@pb.matrix.to_3x3()).to_4x4(); mat.translation=pb.matrix.translation
        pb.matrix=mat; s.upd()
    def pelvis(s,dx=0,dy=0,dz=0):
        pb=s.rig.pose.bones['pelvis']; s.upd()
        m=pb.matrix.copy(); m.translation=s.rest['pelvis'].translation+Vector((dx,dy,dz)); pb.matrix=m; s.upd()
    def foot(s,side,pos,pitch=0,yaw=0):
        """pos: armature-space ankle position; pitch deg (+ = toe up) about lateral X axis"""
        e=s.__dict__['ik_'+side]
        R=s.rest['foot_'+side]
        rot=(Matrix.Rotation(math.radians(yaw),3,'Z')@Matrix.Rotation(math.radians(-pitch),3,'X')@R.to_3x3()).to_4x4()
        rot.translation=Vector(pos); e.matrix_parent_inverse=Matrix(); e.matrix_basis=rot
        knee=s.rest['calf_'+side].translation
        s.__dict__['pole_'+side].matrix_basis=Matrix.Translation(Vector((knee.x*1.1, knee.y-0.8+(pos[1]-R.translation.y)*0.5, knee.z)))
        s.upd()
    def ankle_rest(s,side): return s.rest['foot_'+side].translation.copy()
    def ball_rest(s,side): return s.rest['ball_'+side].translation.copy()
def render_dirs(path_fmt, dirs=range(6), shadow=True, shadow_samples=8):
    sc=bpy.context.scene; rig=bpy.data.objects['CivRig']
    chars=[o for o in bpy.data.objects if o.type=='MESH' and o.name!='Ground']
    for d in dirs:
        rig.rotation_euler=(0,0,math.radians(DIR_ANG[d]+90)); bpy.context.view_layer.update()
        g=bpy.data.objects['Ground']; g.hide_render=True
        for o in chars: o.visible_camera=True
        sc.render.filepath=path_fmt.format(d=d,kind='c'); bpy.ops.render.render(write_still=True)
        if shadow:
            s0=sc.cycles.samples; sc.cycles.samples=shadow_samples; dn=sc.cycles.use_denoising; sc.cycles.use_denoising=False
            g.hide_render=False
            for n in ('Key','Fill'): bpy.data.objects[n].hide_render=True
            bpy.data.objects['ShadowSun'].hide_render=False
            for o in chars: o.visible_camera=False
            sc.render.filepath=path_fmt.format(d=d,kind='s'); bpy.ops.render.render(write_still=True)
            sc.cycles.samples=s0; sc.cycles.use_denoising=dn; g.hide_render=True
            for n in ('Key','Fill'): bpy.data.objects[n].hide_render=False
            bpy.data.objects['ShadowSun'].hide_render=True
            for o in chars: o.visible_camera=True
