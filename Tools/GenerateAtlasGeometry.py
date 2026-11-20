"""남성와 주민 파츠를 Blender 원본, 게임용 기준 자세 메시, 대기 자세 렌더로 출력한다."""
import json
import math
import struct
import sys
from pathlib import Path

import bmesh
import bpy
from mathutils import Matrix, Quaternion, Vector

ROOT = Path(__file__).resolve().parents[2]
ART = ROOT / 'SourceArt/Characters/MannequinAtlas'
DATA = ROOT / 'Scripts/Characters/MannequinParts'
geometry_only = '--' in sys.argv
joint_frames = ART / 'JointFrames.json'
if geometry_only:
    joint_frames, DATA = map(Path, sys.argv[sys.argv.index('--') + 1:])
DATA.mkdir(parents=True, exist_ok=True)
UP = Vector((0, 0, 1))
SIDE = Vector((1, 0, 0))
FRONT = Vector((0, -1, 0))
MIRROR = Matrix.Diagonal(Vector((1, -1, 1, 1)))
COLORS = {
    'Male': (.66,.244,.073), 'Blacksmith': (.14,.126,.147), 'Guard': (.155,.23,.355),
    'Market': (.67,.345,.092), 'Innkeeper': (.205,.265,.158), 'Child': (.72,.344,.21),
    '관절': (.033,.032,.039), '테두리': (.072,.07,.083), '상아': (.86,.76,.63),
    '가죽': (.32,.16,.087), '가죽 안쪽': (.19,.088,.046), '황동': (.65,.42,.17),
    '반바지': (.43,.146,.066), '크림': (.78,.66,.49), '조끼': (.275,.164,.102),
}

def matrix(frame):
    xyz, (x,y,z,w), scale = frame
    return MIRROR @ Matrix.LocRotScale(Vector(xyz)*.01, Quaternion((w,x,y,z)), Vector(scale)) @ MIRROR

def paint(name, rgb):
    mat = bpy.data.materials.new(name)
    mat.diffuse_color = (*rgb,1)
    mat.use_nodes = True
    shader = mat.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value = (*rgb,1)
    shader.inputs["Roughness"].default_value = .46 if name != '황동' else .32
    shader.inputs["Metallic"].default_value = .35 if name == '황동' else .04
    return mat

def create(name, frames):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    scene = bpy.context.scene
    role = name.split('_')[1]
    mats = {key:paint(key,color) for key,color in COLORS.items()}
    originals = {k.lower():k for k in frames['rest']}
    rest = {k.lower():matrix(v) for k,v in frames['rest'].items()}
    posed = {k.lower():matrix(v) for k,v in frames['posed'].items()}
    def joint(bone):
        return rest[bone].translation * 100
    groups = {}
    pieces = []
    def surface(label,bone,rows,material,closed=True):
        size = len(rows[0])
        points = [v*.01 for row in rows for v in row]
        faces = []
        for row in range(len(rows)-1):
            for i in range(size if closed else size-1):
                j = (i+1)%size
                faces.append((row*size+i,row*size+j,(row+1)*size+j,(row+1)*size+i))
        if closed:
            faces += [tuple(reversed(range(size))),tuple(range(len(points)-size,len(points)))]
        mesh = bpy.data.meshes.new(label)
        mesh.from_pydata(points,[],faces)
        mesh.update()
        bm = bmesh.new()
        bm.from_mesh(mesh)
        bmesh.ops.recalc_face_normals(bm,faces=bm.faces[:])
        bm.to_mesh(mesh)
        bm.free()
        ob = bpy.data.objects.new(label,mesh)
        if bone not in groups:
            groups[bone] = bpy.data.collections.new(originals[bone])
            scene.collection.children.link(groups[bone])
        groups[bone].objects.link(ob)
        mesh.materials.append(mats[material])
        for f in mesh.polygons:
            f.use_smooth = True
        mod = ob.modifiers.new("곡면", 'SUBSURF')
        mod.levels = mod.render_levels = 1
        if not closed:
            mod = ob.modifiers.new("안감", 'SOLIDIFY')
            mod.thickness = .009
        pieces.append((ob,bone))
        return ob

    def loft(label,bone,profile,material,axis1=SIDE,axis2=FRONT,curve=1):
        def power(x):
            return math.copysign(abs(x)**curve,x)
        rows = []
        for center,w,d in profile:
            rows.append([center+axis1*(w*power(math.sin(i*math.tau/24)))+
                         axis2*(d*power(math.cos(i*math.tau/24))) for i in range(24)])
        return surface(label,bone,rows,material)
    def globe(label,bone,center,w,d,h,mat):
        seq = []
        for i in range(15):
            a = math.pi*(i/14-.5)
            seq.append((center+UP*h*math.sin(a),max(.025,w*math.cos(a)),max(.025,d*math.cos(a))))
        return loft(label,bone,seq,mat)
    def short_block(label,bone,c,w,d,h,mat,curve=.36):
        return loft(label,bone,[(c+UP*h*z,w*r,d*r) for z,r in
                               [(-1,.89),(-.98,.97),(-.85,1),(.82,1),(.98,.97),(1,.89)]],mat,curve=curve)
    hip = joint('hips')
    neck = joint('neck')
    H = neck.z-hip.z
    shoulder = abs(joint('leftarm').x-joint('rightarm').x)*.5
    chest = 'spine' if role=='Male' else 'spine2'
    spine = 'spine02' if role=='Male' else 'spine'
    width = shoulder * {'Blacksmith':1.14,'Innkeeper':1.22,'Child':1.03}.get(role,1.0)
    depth = width * {'Innkeeper':.90,'Blacksmith':.74,'Child':.76}.get(role,.69)
    def center(t):
        return hip.lerp(neck,t)
    def profile(label,bone,seq,color):
        return loft(label,bone,[(center(t)+FRONT*(offset*depth),w*width,d*depth) for t,w,d,offset in seq],color)
    profile("골반 외장",'hips',[(-.26,.26,.43,0),(-.20,.50,.68,0),(-.10,.82,.87,0),
            (.07,.94,.94,0),(.15,.85,.81,0),(.17,.78,.75,0)],'반바지' if role=='Child' else role)
    belly = role=='Innkeeper'
    profile("복부",spine,[(.10,.68,.72,0),(.18,.74,.81,.02),(.28,1.11 if belly else .72,1.24 if belly else .79,.14 if belly else .02),
            (.43,1.18 if belly else .79,1.26 if belly else .83,.17 if belly else .01),
            (.59,.91 if belly else .85,.91,.05),(.64,.76,.8,0)],role)
    profile("가슴 판",chest,[(.42,.73,.78,.02),(.48,.89,.94,.015),(.56,.95,1,.02),(.72,1.02,1.0,.02),
            (.83,1.03,.89,0),(.91,.85,.71,0),(.98,.38,.35,0)],'크림' if role=='Child' else role)
    if role=='Guard':
        profile("겹가슴받이",chest,[(.50,.80,.87,.05),(.54,.96,1,.035),(.67,1.035,1.05,.025),
                (.80,1.03,.96,0),(.89,.87,.79,0),(.94,.56,.56,0)],role)
        profile("목가리개",chest,[(.86,.74,.66,0),(.88,.80,.69,0),(.96,.57,.51,0),(1.04,.39,.36,0),(1.05,.38,.35,0)],role)
    strapmat = '가죽 안쪽' if role in ('Blacksmith','Innkeeper','Market') else '테두리'
    profile("허리 고리",'hips',[(.104,.86,.87,.01),(.115,.91,.94,.01),(.194,.87,.91,.01),(.202,.84,.87,.01)],
            '가죽' if belly else strapmat)
    base = joint('head')
    ratio = float('.'.join(name.split('_')[-2:])) if role=='Male' else {'Blacksmith':6.6,'Guard':7.0,'Market':6.4,'Innkeeper':5.8,'Child':4.15}[role]
    chin = base.z - H*.045
    hh = chin/(ratio-1)
    face_width = (.51-(ratio-3.5)*.09) if role=='Male' else (.48 if role=='Child' else .41)
    loft("목 연결부",'neck',[(neck-UP*.08*H,width*.32,depth*.35),(neck,width*.34,depth*.40),
         (Vector((base.x,base.y,chin+1)),width*.31,depth*.35)],'관절')
    loft("얼굴",'head',[(Vector((base.x,base.y,chin+t*hh))+FRONT*(hh*.036*(1-t)),
          max(.05,hh*face_width*r),max(.05,hh*.432*r)) for t,r in
          [(0,.08),(.025,.34),(.12,.65),(.30,.90),(.52,1),(.7,.97),(.84,.80),(.94,.56),(.99,.26),(1,.035)]],role)
    for side,sign in [('left',1),('right',-1)]:
        prefix = '왼쪽 ' if sign==1 else '오른쪽 '
        for segment,end,label,scale in [('arm','forearm','위팔',.20),('forearm','hand','아래팔',.18),
                                         ('upleg','leg','허벅지',.255),('leg','foot','정강이',.193)]:
            bone = side+segment
            a,b = joint(bone),joint(side+end)
            v = b-a
            axis = v.normalized()
            lateral = axis.cross(FRONT).normalized()
            radial = axis.cross(lateral).normalized()
            minimum = shoulder * (.29 if segment=='arm' else .25 if segment=='forearm' else .36)
            radius = max(minimum,min(v.length*scale,shoulder*(.65 if segment=='upleg' else .55)))
            radius *= {'Blacksmith':1.23,'Innkeeper':1.18,'Child':.88}.get(role,1.0)
            low = segment in ('forearm','leg')
            globe(prefix+label+" 관절",bone,a,radius*.74,radius*.76,radius*.79,'관절')
            section = [(.09,.64),(.12,.86),(.24,1.06),(.38,1),(.63,.83),(.82,.66 if low else .79),(.93,.57 if low else .7),(.94,.53 if low else .65)]
            loft(prefix+label,bone,[(a+v*t,radius*w,radius*w*.92) for t,w in section],role,lateral,radial)
            if segment=='arm':
                loft(prefix+"어깨 덮개",bone,[(a+v*t,radius*w,radius*w*1.06) for t,w in
                     [(-.18,.22),(-.13,.76),(-.015,1.06),(.15,1.15),(.28,1.08),(.31,1.01)]],role,lateral,radial)
            if segment=='upleg' and role=='Child':
                loft(prefix+"반바지 단",bone,[(a+v*t,radius*w,radius*w) for t,w in
                     [(.005,.92),(.06,1.08),(.20,1.17),(.29,1.14),(.30,1.11)]],'반바지',lateral,radial)
        wrist = joint(side+'hand')
        elbow = joint(side+'forearm')
        aim = (wrist-elbow).normalized()
        lateral = aim.cross(FRONT).normalized()
        radial = aim.cross(lateral).normalized()
        hand = side+'hand'
        size = max((wrist-elbow).length*.23,shoulder*.29)
        loft(prefix+'손바닥',hand,[(wrist+aim*t*size,size*r,size*r*.74) for t,r in
             [(-.22,.50),(.06,.66),(.55,.95),(1.02,.95),(1.25,.74)]],'상아',lateral,radial)
        for i in range(4):
            c = wrist + lateral*((i-1.5)*size*.41)
            loft(prefix+str(i+2)+'번 손가락',hand,[(c+aim*t*size+radial*(curl*size),size*w,size*w*.95)
                 for t,w,curl in [(1,.25,0),(1.26,.26,.01),(1.60,.22,.13),(1.76-.09*abs(i-1),.15,.26),(1.8-.09*abs(i-1),.04,.29)]],
                 '상아',lateral,radial)
        globe(prefix+"엄지",hand,wrist+aim*size*.75+radial*size*.70,size*.40,size*.43,size*.64,'상아')
        foot = joint(side+'foot')
        toe = joint(side+'toebase')
        dist = max(foot.z,(toe-foot).length*.65)
        loft(prefix+"부츠",side+'foot',[(Vector((foot.x,foot.y,z))+FRONT*dist*shift,w*dist,d*dist)
             for z,w,d,shift in [(0,.40,.77,.31),(.05*dist,.48,.88,.37),(.15*dist,.49,.9,.37),
             (.29*dist,.47,.82,.31),(.45*dist,.43,.69,.24),(.69*dist,.33,.42,.05),
             (foot.z,.29,.32,0),(foot.z+.12*dist,.30,.31,0)]],'상아',curve=.84)

    def band(label,bone,seq,mat):
        # 가죽끈 단면의 네 모서리를 둥글게 이어 두께를 준다.
        return loft(label,bone,[(center(t)+SIDE*width*x+FRONT*depth*y,w*width,d*depth) for t,x,y,w,d in seq],mat,curve=.30)
    brass='황동'
    if role=='Blacksmith':
        band("앞치마 가슴판",chest,[(.17,0,.86,.62,.08),(.20,0,.85,.66,.10),(.43,0,.88,.73,.14),
             (.65,0,.90,.74,.19),(.73,0,.93,.69,.13),(.75,0,.95,.66,.10)],'가죽')
        for s in [-1,1]:
            band("앞치마 어깨끈 "+str(s),chest,[(.71,s*.55,.98,.12,.08),(.78,s*.55,.90,.12,.08),
                 (.91,s*.58,.58,.12,.07),(.948,s*.60,.05,.13,.10),(.90,s*.6,-.54,.12,.06),
                 (.54,s*.40,-.98,.12,.08),(.19,s*.32,-.86,.12,.07)],'가죽')
            globe("어깨끈 징 "+str(s),chest,center(.735)+SIDE*s*.55*width+FRONT*depth*1.08,width*.053,depth*.035,width*.053,brass)
            rows=[]
            for t in [0,.012,.16,.58,.96,1]:
                z=.15-.60*t
                rows.append([center(z)+SIDE*s*(width*(.025+(.92+.22*t)*u))+
                             FRONT*(depth*(1+.26*t)*math.sqrt(max(.18,1-.76*u*u))) for u in [0,.02,.15,.35,.65,.88,.98,1]])
            surface("앞치마 자락 "+str(s),'hips',rows,'가죽',False)
    if role in ('Guard','Blacksmith'):
        c=center(.15)+FRONT*depth*.97
        short_block("허리띠 버클",'hips',c,width*.22,depth*.065,H*.047,brass if role=='Blacksmith' else '상아')
        short_block("버클 안쪽",'hips',c+FRONT*depth*.058,width*.135,depth*.025,H*.026,strapmat)
    if role=='Market':
        for sign in (-1,1):
            band("가방 어깨끈 "+str(sign),chest,[(t,x,sign*y,.115,.074) for t,x,y in
                 [(0,-.83,.67),(.2,-.53,.86),(.39,-.22,.98),(.57,.10,1.03),(.75,.42,.95),(.89,.59,.62),(.945,.62,.13)]],'가죽 안쪽')
        c=hip-SIDE*width*.81+FRONT*depth*.79
        short_block("상인 가방", 'hips',c,width*.56,depth*.32,H*.178,'가죽 안쪽')
        short_block("가방 덮개",'hips',c+FRONT*depth*.29+UP*H*.043,width*.55,depth*.085,H*.126,'가죽')
        globe("가방 단추",'hips',c+FRONT*depth*.38,width*.085,depth*.035,width*.085,brass)
    if belly:
        for sign in (-1,1):
            rows=[]
            for t,w,d,edge in [(.51,1.14,1.12,.77),(.52,1.15,1.13,.76),(.70,1.07,1.08,.48),
                               (.86,1.04,.97,.45),(.93,.90,.73,.57),(.94,.84,.68,.63)]:
                rows.append([center(t)+SIDE*sign*width*w*math.sin(edge+(math.pi-edge)*u)+
                             FRONT*depth*d*math.cos(edge+(math.pi-edge)*u) for u in [0,.01,.1,.25,.5,.75,.95,.99,1]])
            surface("조끼 "+str(sign),chest,rows,'조끼',False)
        c=center(.11)-SIDE*.38*width+FRONT*.96*depth
        short_block("접은 수건",'hips',c,width*.25,depth*.09,H*.16,'크림')
        short_block("수건 겹",'hips',c+FRONT*.08*depth+UP*.026*H,width*.225,depth*.04,H*.115,'상아')

    # 게임용 좌표는 기존 골격의 센티미터 기준으로 내보낸다.
    graph=bpy.context.evaluated_depsgraph_get()
    with (DATA/(name+'.meshbin')).open('wb') as stream:
        stream.write(struct.pack('<II',0x314c5441,len(pieces)))
        for ob,bone in pieces:
            mesh=ob.evaluated_get(graph).data
            mesh.calc_loop_triangles()
            raw=originals[bone].encode('ascii')+b'\0'
            stream.write(struct.pack('<i',len(raw))+raw)
            stream.write(struct.pack('<3fII',*mesh.materials[0].diffuse_color[:3],len(mesh.vertices),len(mesh.loop_triangles)))
            for v in mesh.vertices:
                x,y,z=v.co*100
                nx,ny,nz=v.normal
                stream.write(struct.pack('<6f',x,-y,z,nx,-ny,nz))
            for tri in mesh.loop_triangles:
                stream.write(struct.pack('<3I',*tri.vertices))
    if geometry_only:
        print(f'{name} 파츠 {len(pieces)}개 생성', flush=True)
        return

    # 편집 원본에는 파츠별 뼈와 실제 대기·착석 자세를 보관한다.
    bones=bpy.data.armatures.new(name)
    rig=bpy.data.objects.new("골격",bones)
    scene.collection.objects.link(rig)
    bpy.context.view_layer.objects.active=rig
    rig.select_set(True)
    bpy.ops.object.mode_set(mode='EDIT')
    parents={'hips':None,spine:'hips',chest:spine,'neck':chest,'head':'neck'}
    for side in ('left','right'):
        for bone,parent in [('arm',chest),('forearm',side+'arm'),('hand',side+'forearm'),
                            ('upleg','hips'),('leg',side+'upleg'),('foot',side+'leg')]:
            parents[side+bone]=parent
    for bone,parent in parents.items():
        eb=bones.edit_bones.new(originals[bone])
        eb.head=rest[bone].translation
        eb.tail=eb.head+Vector((0,.06,0))
        eb.matrix=rest[bone].normalized()
        if parent:
            eb.parent=bones.edit_bones[originals[parent]]
    bpy.ops.object.mode_set(mode='OBJECT')
    for ob,bone in pieces:
        ob.parent=rig
        group=ob.vertex_groups.new(name=originals[bone])
        group.add(list(range(len(ob.data.vertices))),1,'REPLACE')
        mod=ob.modifiers.new("기존 골격",'ARMATURE')
        mod.object=rig
    rig.display_type='WIRE'
    for bone in parents:
        pb=rig.pose.bones[originals[bone]]
        pb.matrix=posed[bone] @ rest[bone].inverted() @ bones.bones[originals[bone]].matrix_local
        bpy.context.view_layer.update()
    evaluated=[ob.evaluated_get(graph) for ob,_ in pieces]
    corners=[ob.matrix_world@Vector(p) for ob in evaluated for p in ob.bound_box]
    lo=Vector([min(v[i] for v in corners) for i in range(3)])
    hi=Vector([max(v[i] for v in corners) for i in range(3)])
    target=(hi+lo)*.5
    height=hi.z-lo.z
    def aim(ob):
        ob.rotation_euler=(target-ob.location).to_track_quat('-Z','Y').to_euler()
    def studio(label,data):
        obj=bpy.data.objects.new(label,data)
        scene.collection.objects.link(obj)
        return obj
    scene.world=bpy.data.worlds.new("스튜디오")
    scene.world.use_nodes=True
    scene.world.node_tree.nodes.get("Background").inputs[0].default_value=(.38,.42,.54,1)
    scene.world.node_tree.nodes.get("Background").inputs[1].default_value=.42
    for label,pos,power in [('주 조명',(-2,-3,4),280),('채움 조명',(2,-2,2),130),('윤곽 조명',(1,2,3),310)]:
        light=bpy.data.lights.new(label,'AREA')
        light.energy=power
        light.shape='DISK'
        light.size=2.6
        ob=studio(label,light)
        ob.location=target+Vector(pos)
        aim(ob)
    bpy.ops.mesh.primitive_plane_add(size=200,location=(0,0,lo.z-.006))
    floor=bpy.context.object
    floor.name="촬영 바닥"
    floor.data.materials.append(paint('배경',(.107,.136,.196)))
    cam=studio("카메라",bpy.data.cameras.new("정투영"))
    scene.camera=cam
    cam.data.type='ORTHO'
    cam.data.ortho_scale=max(height*1.13,(hi.x-lo.x)*1.12)
    cam.location=target+Vector((-.95 if role=='Child' else -.37,-1,.13))*4
    aim(cam)
    scene.render.engine='CYCLES'
    scene.cycles.samples=16
    scene.cycles.use_denoising=True
    scene.render.resolution_x=480
    scene.render.resolution_y=620
    scene.render.resolution_percentage=100
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            area.spaces.active.region_3d.view_perspective='CAMERA'
            area.spaces.active.shading.color_type='MATERIAL'
    bpy.ops.object.select_all(action='DESELECT')
    bpy.ops.wm.save_as_mainfile(filepath=str(ART/(name+'.blend')))
    scene.render.filepath=str(ART/(name+'.png'))
    bpy.ops.render.render(write_still=True)
    print(name,len(pieces),flush=True)

for key,frames in json.loads(joint_frames.read_text(encoding='utf-8')).items():
    create(key,frames)
