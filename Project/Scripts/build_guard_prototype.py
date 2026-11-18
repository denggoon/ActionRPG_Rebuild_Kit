"""경비병 참고 시트를 바탕으로 부품을 나눈 Blender 시험 모델을 만든다."""
import bpy
import bmesh
import math
import json
from pathlib import Path
from mathutils import Vector

OUTPUT = Path('D:/Portfolio/UnrealProjects/MMO/SourceArt/Characters/NPC/Models/VillageGuard')
OUTPUT.mkdir(parents=True, exist_ok=True)
SCENE_NAME = 'VillageGuard_Prototype'
if SCENE_NAME in bpy.data.scenes:
    raise RuntimeError('기존 시험 장면이 있습니다. 덮어쓰지 않고 먼저 확인해야 합니다.')
scene = bpy.data.scenes.new(SCENE_NAME)
bpy.context.window.scene = scene
scene.unit_settings.system = 'METRIC'
scene.unit_settings.scale_length = 1.0
character = bpy.data.collections.new('Guard_Character')
props = bpy.data.collections.new('Guard_Props')
studio = bpy.data.collections.new('Guard_Studio')
references = bpy.data.collections.new('Guard_References')
for collection in [character, props, studio, references]:
    scene.collection.children.link(collection)
active_collection = character
bindings = {}

def material(name, color, metallic=0.0, roughness=.55):
    result = bpy.data.materials.new(name)
    result.use_nodes = True
    shader = next((n for n in result.node_tree.nodes if n.type == 'BSDF_PRINCIPLED'), None)
    if shader is None:
        shader = result.node_tree.nodes.new('ShaderNodeBsdfPrincipled')
        output = next((n for n in result.node_tree.nodes if n.type == 'OUTPUT_MATERIAL'), None)
        if output is None:
            output = result.node_tree.nodes.new('ShaderNodeOutputMaterial')
        result.node_tree.links.new(shader.outputs['BSDF'], output.inputs['Surface'])
    shader.inputs['Base Color'].default_value = (*color, 1)
    shader.inputs['Metallic'].default_value = metallic
    shader.inputs['Roughness'].default_value = roughness
    result.diffuse_color = (*color, 1)
    return result

steel = material('Guard_Silver', (.36,.40,.45), .72, .32)
edge = material('Guard_Polished_Edge', (.62,.65,.67), .7, .26)
darksteel = material('Guard_Dark_Steel', (.13,.16,.19), .6, .4)
cloth = material('Guard_Navy_Cloth', (.037,.065,.107), 0, .88)
clothlight = material('Guard_Navy_Seams', (.08,.115,.17), 0, .84)
trim = material('Guard_Linen_Trim', (.49,.42,.31), .04, .7)
leather = material('Guard_Brown_Leather', (.12,.06,.032), 0, .68)
leatherlight = material('Guard_Leather_Edges', (.24,.13,.066), 0, .62)
pantsmat = material('Guard_Charcoal_Trousers', (.055,.048,.043), 0, .9)
solemat = material('Guard_Boot_Soles', (.025,.02,.017), 0, .82)
gold = material('Guard_Brass', (.43,.29,.13), .67, .36)
skin = material('Guard_Skin', (.63,.37,.22), 0, .72)
hair = material('Guard_Hair', (.025,.021,.025), 0, .78)
shadow = material('Guard_Deep_Shadow', (.012,.009,.012), 0, 1)
lipmat = material('Guard_Face_Lines', (.18,.076,.047), 0, .85)
wood = material('Guard_Wood', (.19,.085,.037), 0, .7)

def mesh_object(name, vertices, faces, mat, bone=None, bevel=0, smooth=True):
    data = bpy.data.meshes.new(name)
    data.from_pydata(vertices, [], faces)
    data.update()
    bm = bmesh.new()
    bm.from_mesh(data)
    bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
    bm.to_mesh(data)
    bm.free()
    obj = bpy.data.objects.new(name, data)
    active_collection.objects.link(obj)
    if mat:
        data.materials.append(mat)
    for polygon in data.polygons:
        polygon.use_smooth = smooth
    if bevel:
        modifier = obj.modifiers.new('Edge_Bevel', 'BEVEL')
        modifier.width = bevel
        modifier.segments = 2
    if bone:
        bindings[obj.name] = bone
    return obj

def rings(name, sections, mat, bone=None, count=16, bevel=0):
    # 각 단면은 중심 위치와 가로·깊이 반지름이다.
    vertices = []
    for index, (x,y,z,rx,ry) in enumerate(sections):
        for i in range(count):
            theta = 2*math.pi*i/count
            vertices.append((x+rx*math.cos(theta), y+ry*math.sin(theta), z))
    faces = [tuple(range(count-1,-1,-1))]
    for j in range(len(sections)-1):
        for i in range(count):
            a = j*count+i
            b = j*count+(i+1)%count
            faces.append((a,b,b+count,a+count))
    faces.append(tuple((len(sections)-1)*count+i for i in range(count)))
    return mesh_object(name,vertices,faces,mat,bone,bevel)

def tube(name, points, radius, mat, bone=None, sides=8):
    vertices=[]
    for j, raw in enumerate(points):
        point=Vector(raw)
        tangent=Vector(points[min(j+1,len(points)-1)])-Vector(points[max(0,j-1)])
        tangent.normalize()
        axis=tangent.cross(Vector((0,0,1)))
        if axis.length < .01:
            axis=tangent.cross(Vector((0,1,0)))
        axis.normalize()
        other=tangent.cross(axis).normalized()
        for i in range(sides):
            angle=2*math.pi*i/sides
            vertices.append(point+radius*(axis*math.cos(angle)+other*math.sin(angle)))
    faces=[tuple(range(sides-1,-1,-1))]
    for j in range(len(points)-1):
        for i in range(sides):
            a=j*sides+i
            b=j*sides+(i+1)%sides
            faces.append((a,b,b+sides,a+sides))
    faces.append(tuple((len(points)-1)*sides+i for i in range(sides)))
    return mesh_object(name,vertices,faces,mat,bone)

def ellipsoid(name, center, scale, mat, bone=None, segments=24, rows=12):
    vertices=[]
    for j in range(rows+1):
        phi=math.pi*(j+.02)/(rows+.04)
        for i in range(segments):
            theta=2*math.pi*i/segments
            vertices.append((center[0]+scale[0]*math.sin(phi)*math.cos(theta), center[1]+scale[1]*math.sin(phi)*math.sin(theta), center[2]+scale[2]*math.cos(phi)))
    faces=[]
    for j in range(rows):
        for i in range(segments):
            a=j*segments+i
            b=j*segments+(i+1)%segments
            faces.append((a,b,b+segments,a+segments))
    faces += [tuple(range(segments-1,-1,-1)),tuple(rows*segments+i for i in range(segments))]
    return mesh_object(name,vertices,faces,mat,bone)

def box(name, center, size, mat, bone=None, bevel=.005):
    x,y,z=center
    a,b,c=[s/2 for s in size]
    vertices=[(x+sx*a,y+sy*b,z+sz*c) for sz in [-1,1] for sy in [-1,1] for sx in [-1,1]]
    return mesh_object(name,vertices,[(0,1,3,2),(4,6,7,5),(0,4,5,1),(2,3,7,6),(0,2,6,4),(1,5,7,3)],mat,bone,bevel,False)

def rivet(name, point, mat=edge, bone=None, radius=.005):
    return ellipsoid(name,point,(radius,radius*.48,radius),mat,bone,12,6)

def buckle(name, center, width, height, bone, mat=gold):
    x,y,z=center
    coords=[(x-width/2,y,z-height/2),(x+width/2,y,z-height/2),(x+width/2,y,z+height/2),(x-width/2,y,z+height/2),(x-width/2,y,z-height/2)]
    tube(name,coords,.004,mat,bone)
    tube(name+'_Pin',[(x,y-.003,z-height/2),(x,y-.003,z+height/2)],.0025,mat,bone)

def limb(name,start,end,profiles,mat,bone):
    start,end=Vector(start),Vector(end)
    direction=(end-start).normalized()
    u=Vector((0,1,0))
    v=direction.cross(u).normalized()
    n=16
    vertices=[]
    for t,depth,width in profiles:
        center=start.lerp(end,t)
        for i in range(n):
            angle=2*math.pi*i/n
            vertices.append(center+u*depth*math.cos(angle)+v*width*math.sin(angle))
    faces=[tuple(range(n-1,-1,-1))]
    for j in range(len(profiles)-1):
        for i in range(n):
            a=j*n+i;b=j*n+(i+1)%n
            faces.append((a,b,b+n,a+n))
    faces.append(tuple((len(profiles)-1)*n+i for i in range(n)))
    return mesh_object(name,vertices,faces,mat,bone)

# 체형의 주요 높이를 원화의 약 5등신 실루엣에 맞춘다.
rings('Torso_Undershirt',[(0,0,.97,.145,.094),(0,0,1.09,.155,.104),(0,0,1.25,.19,.106),(0,0,1.34,.177,.093),(0,0,1.385,.075,.065)],cloth,'spine',24)
rings('Neck',[(0,0,1.36,.057,.053),(0,0,1.46,.058,.05)],skin,'head',20)
rings('Head',[(0,-.023,1.425,.039,.036),(0,-.015,1.445,.068,.053),(0,0,1.485,.099,.075),(0,.006,1.545,.119,.096),(0,.012,1.61,.122,.108),(0,.016,1.67,.113,.107),(0,.014,1.717,.089,.087),(0,.013,1.741,.034,.039)],skin,'head',32)
for side in [-1,1]:
    ellipsoid('Ear_'+str(side),(side*.118,.008,1.545),(.023,.02,.037),skin,'head',16,8)
    ellipsoid('Ear_Inner_'+str(side),(side*.132,-.006,1.547),(.009,.01,.019),lipmat,'head',12,6)
# 눈은 챙 아래 어두운 띠 속에 작게 둔다.
ellipsoid('Brow_Shadow',(0,-.092,1.579),(.113,.021,.03),shadow,'head',32,8)
mesh_object('Nose',[(-.014,-.093,1.57),(.014,-.093,1.57),(-.013,-.095,1.521),(.013,-.095,1.521),(0,-.126,1.532)],[(0,1,4),(1,3,4),(3,2,4),(2,0,4),(0,2,3,1)],skin,'head',.003)
tube('Mouth',[(-.022,-.075,1.485),(0,-.082,1.488),(.022,-.075,1.485)],.0019,lipmat,'head',6)
for side in [-1,1]:
    tube('Eye_'+str(side),[(side*.027,-.112,1.565),(side*.061,-.109,1.565)],.0015,lipmat,'head',6)

# 두피와 뒷목의 짧은 머리카락을 투구 밑에 배치한다.
rings('Hair_Cap',[(0,.019,1.548,.11,.103),(0,.019,1.61,.13,.118),(0,.019,1.71,.10,.1),(0,.019,1.748,.03,.035)],hair,'head',24)
for i in range(11):
    theta=math.pi*i/10
    x=.117*math.cos(theta);y=.025+.103*math.sin(theta)
    mesh_object('Hair_Lock_%02d'%i,[(x-.016,y,1.6),(x+.016,y,1.6),(x+.012,y+.009,1.54),(x-.007,y+.013,1.515),(x-.021,y+.006,1.55),(x,y-.015,1.565)],[(0,1,2,3,4),(0,5,1),(1,5,2),(2,5,3),(3,5,4),(4,5,0)],hair,'head')

# 챙이 눈높이 아래로 내려오는 닫힌 투구와 중앙 보강 띠.
rings('Helmet_Dome',[(0,.012,1.589,.138,.127),(0,.013,1.633,.144,.132),(0,.014,1.691,.136,.13),(0,.014,1.744,.104,.102),(0,.014,1.779,.059,.06),(0,.014,1.792,.014,.022)],steel,'head',32)
brim=[];faces=[];n=48
for layer in [0,1]:
    for ring in [0,1]:
        for i in range(n):
            t=2*math.pi*i/n
            front=max(0,-math.sin(t))
            rx=.14+ring*.018
            ry=.129+ring*(.017+.028*front)
            z=1.608-ring*(.023+.007*front)-layer*.009
            brim.append((rx*math.cos(t),.01+ry*math.sin(t),z))
for i in range(n):
    j=(i+1)%n
    faces += [(i,j,n+j,n+i),(2*n+i,3*n+i,3*n+j,2*n+j),(i,2*n+i,2*n+j,j),(n+i,n+j,3*n+j,3*n+i)]
mesh_object('Helmet_Brim',brim,faces,steel,'head',.002)
for height,rxx,ryy in [(1.593,.153,.151),(1.618,.143,.132)]:
    pts=[]
    for i in range(49):
        t=2*math.pi*i/48
        pts.append((rxx*math.cos(t),.011+ryy*math.sin(t),height-(.006*max(0,-math.sin(t)))))
    tube('Helmet_Rim',pts,.0025,edge,'head')
ridge=[(0,-.124,1.62),(0,-.116,1.68),(0,-.08,1.743),(0,-.025,1.785),(0,.021,1.797),(0,.074,1.771),(0,.113,1.725),(0,.144,1.642)]
tube('Helmet_Crest',ridge,.008,edge,'head',10)
for side in [-1,1]:
    rivet('Helmet_Rivet', (side*.104,-.101,1.63),edge,'head',.007)

# 흉갑의 중앙 능선과 옆면 곡률은 단면으로 직접 만든다.
for front in [-1,1]:
    rows=[(1.067,.141,.107),(1.11,.156,.111),(1.205,.162,.128),(1.29,.193,.13),(1.346,.162,.098)]
    vertices=[]
    for z,width,depth in rows:
        for j in range(9):
            u=-1+j/4
            y=front*(depth*(.61+.39*math.cos(u*math.pi/2))+.004*(1-abs(u)))
            zz=z+(.016*abs(u) if z==1.346 else 0)
            vertices.append((width*u,y,zz))
    faces=[]
    for k in range(len(rows)-1):
        for j in range(8):
            a=k*9+j;faces.append((a,a+1,a+10,a+9))
    obj=mesh_object('Breastplate' if front==-1 else 'Backplate',vertices,faces,steel,'spine',.003)
    solid=obj.modifiers.new('Plate_Thickness','SOLIDIFY');solid.thickness=.009
    boundary=vertices[:9]+[vertices[i*9+8] for i in range(1,5)]+list(reversed(vertices[36:44]))+[vertices[i*9] for i in range(3,0,-1)]+[vertices[0]]
    tube('Cuirass_Border',boundary,.0035,edge,'spine')
    for side in [-1,1]:
        for z,x,depth in [(1.12,.137,.096),(1.24,.157,.096),(1.32,.14,.094)]:
            rivet('Cuirass_Rivet',(side*x,front*depth,z),gold,'spine',.004)
    if front==-1:
        tube('Chest_Ridge',[(0,-.144,1.09),(0,-.149,1.2),(0,-.148,1.29),(0,-.113,1.34)],.003,edge,'spine')
        for side in [-1,1]:
            tube('Chest_Engraving',[(side*.105,-.113,1.327),(side*.037,-.143,1.294),(side*.052,-.144,1.25),(side*.018,-.15,1.23)],.0018,darksteel,'spine',6)

rings('Gorget',[(0,0,1.342,.103,.078),(0,0,1.368,.073,.061),(0,0,1.4,.066,.058)],darksteel,'spine',24)
for side in [-1,1]:
    x=side*.131
    tube('Shoulder_Leather_Strap',[(x,-.119,1.29),(x,-.09,1.35),(x,-.039,1.379),(x,.06,1.37),(x,.102,1.3)],.016,leather,'spine',6)
    buckle('Shoulder_Buckle',(x,-.121,1.319),.024,.036,'spine')

# 허리띠와 자락은 겹침이 읽히도록 작은 틈을 두고 분리한다.
rings('Waist_Belt',[(0,0,1.018,.167,.116),(0,0,1.059,.164,.115)],leather,'pelvis',40, .002)
buckle('Belt_Buckle',(0,-.123,1.039),.065,.037,'pelvis')
for x in [-.125,-.08,.08,.125]:
    box('Belt_Loop',(x,-.094,1.039),(.014,.023,.052),leatherlight,'pelvis',.002)
    rivet('Belt_Rivet',(x,-.11,1.053),gold,'pelvis',.0028)

for panel in range(8):
    start=2*math.pi*panel/8+.025
    finish=2*math.pi*(panel+1)/8-.025
    vertices=[]
    for row in range(5):
        t=row/4
        for j in range(7):
            a=start+(finish-start)*j/6
            fold=1+.025*math.cos(j*math.pi/3)
            vertices.append(((.155+.081*t)*math.cos(a)*fold,(.106+.043*t)*math.sin(a)*fold,1.019-.262*t+.012*math.cos(a*2)*t))
    faces=[]
    for row in range(4):
        for j in range(6):
            a=row*7+j;faces.append((a,a+1,a+8,a+7))
    obj=mesh_object('Tunic_Panel_%02d'%panel,vertices,faces,cloth,'pelvis')
    solid=obj.modifiers.new('Cloth_Thickness','SOLIDIFY');solid.thickness=.005
    bottom=[vertices[28+j] for j in range(7)]
    tube('Tunic_Hem',bottom,.0035,trim,'pelvis')
    for j in [0,6]:
        tube('Tunic_Edge',[vertices[row*7+j] for row in range(5)],.0025,trim,'pelvis')
    # 각 자락 앞면의 작은 세로 장식.
    if panel in [4,5,6,7]:
        a=(start+finish)*.5
        pts=[]
        for t in [.74,.82,.90]:
            pts.append(((.157+.082*t)*math.cos(a),(.109+.044*t)*math.sin(a),1.019-.262*t+.012*math.cos(a*2)*t))
        tube('Tunic_Emblem',pts,.002,trim,'pelvis',6)

# 주머니는 몸과 따로 수정하고 뒷면에도 벨트 고리가 남게 한다.
for side in [-1,1]:
    x=side*.192;y=-.046;z=.969
    box('Belt_Pouch',(x,y,z),(.09,.072,.114),leather,'pelvis',.01)
    box('Pouch_Flap',(x,y-.039,z+.019),(.091,.012,.061),leatherlight,'pelvis',.006)
    box('Pouch_Fastener',(x,y-.049,z+.005),(.018,.006,.039),leather,'pelvis',.002)
    buckle('Pouch_Buckle',(x,y-.054,z+.007),.023,.023,'pelvis')

arm_points={}
for side,label in [(-1,'R'),(1,'L')]:
    shoulder=Vector((side*.216,0,1.324))
    elbow=Vector((side*.437,0,1.229))
    wrist=Vector((side*.627,-.006,1.141))
    handend=Vector((side*.759,-.004,1.08))
    arm_points[label]=(shoulder,elbow,wrist,handend)
    upper='upper_arm.'+label;lower='forearm.'+label;hand='hand.'+label
    limb('Upper_Sleeve.'+label,shoulder,elbow,[(0,.075,.076),(.22,.081,.079),(.56,.069,.065),(.9,.055,.056),(1,.052,.053)],cloth,upper)
    limb('Elbow_Fabric.'+label,elbow,wrist,[(0,.055,.055),(.22,.064,.06),(.64,.052,.05),(1,.039,.039)],cloth,lower)
    ellipsoid('Pauldron_Base.'+label,(side*.238,0,1.321),(.123,.105,.088),darksteel,upper)
    for i in range(3):
        center=shoulder.lerp(elbow,.03+i*.155)
        center.z+=.026-i*.003
        obj=ellipsoid('Pauldron_Layer_%d.%s'%(i,label),center,(.098-i*.012,.104-i*.007,.055-i*.008),steel,upper,20,8)
        obj.rotation_euler.y=side*.32
        curve=[]
        for j in range(17):
            angle=math.pi*j/16
            curve.append((center.x+side*(.082-i*.01)*math.cos(angle),-(.096-i*.007)*math.sin(angle),center.z+.008))
        tube('Pauldron_Trim',curve,.003,edge,upper)
    rivet('Shoulder_Stud',(side*.25,-.099,1.33),gold,upper,.006)
    # 팔 보호대는 앞쪽과 바깥쪽을 덮고 안쪽은 천과 끈이 보이게 한다.
    direction=(wrist-elbow).normalized();basis=direction.cross(Vector((0,1,0))).normalized()
    vertices=[]
    for t,rad in [(.15,.065),(.5,.061),(.88,.047)]:
        center=elbow.lerp(wrist,t)
        for j in range(9):
            theta=-math.pi*.75+math.pi*1.5*j/8
            vertices.append(center+Vector((0,-1,0))*rad*math.cos(theta)+basis*rad*math.sin(theta))
    faces=[(i,i+1,i+10,i+9) for r in range(2) for i in range(r*9,r*9+8)]
    obj=mesh_object('Vambrace.'+label,vertices,faces,steel,lower,.002)
    mod=obj.modifiers.new('Armor_Thickness','SOLIDIFY');mod.thickness=.008
    for row in [0,2]:
        tube('Vambrace_Trim',[vertices[row*9+j] for j in range(9)],.003,edge,lower)
    for t,rad in [(.09,.063),(.92,.047)]:
        center=elbow.lerp(wrist,t)
        circle=[center+Vector((0,1,0))*rad*math.cos(i*2*math.pi/24)+basis*rad*math.sin(i*2*math.pi/24) for i in range(25)]
        tube('Arm_Strap',circle,.008,leather,lower,6)
    limb('Glove_Cuff.'+label,wrist,wrist.lerp(handend,.28),[(0,.045,.04),(1,.042,.037)],leatherlight,hand)
    palmend=wrist.lerp(handend,.57)
    limb('Glove_Palm.'+label,wrist,palmend,[(0,.036,.037),(.55,.038,.041),(1,.029,.036)],leather,hand)
    forward=(handend-wrist).normalized()
    up=Vector((0,1,0))
    for finger,(offset,length) in enumerate([(-.026,.060),(-.009,.066),(.010,.061),(.027,.050)]):
        start=palmend+up*offset
        end=start+forward*length+Vector((0,0,-.008))
        limb('Glove_Finger_%d.%s'%(finger,label),start,end,[(0,.011,.013),(.45,.010,.012),(.8,.009,.010),(1,.003,.006)],leather,hand)
    thumbbase=wrist.lerp(palmend,.45)+Vector((0,-.034,0))
    thumbend=thumbbase+forward*.038+Vector((0,-.032,-.013))
    limb('Glove_Thumb.'+label,thumbbase,thumbend,[(0,.016,.016),(.55,.014,.015),(1,.005,.008)],leather,hand)
    for finger in range(4):
        p=palmend+Vector((0,-.026+finger*.017,.02))
        tube('Glove_Seam',[p-forward*.034,p],.0012,leatherlight,hand,5)

for side,label in [(-1,'R'),(1,'L')]:
    x=side*.106
    thigh='thigh.'+label;calf='shin.'+label;foot='foot.'+label
    rings('Trouser_Thigh.'+label,[(x,.008,.526,.072,.078),(x,.008,.58,.079,.083),(x,.012,.65,.087,.092),(x,.004,.73,.097,.096),(x,.005,.83,.102,.099),(x,.005,.93,.088,.083)],pantsmat,thigh,20)
    rings('Trouser_Calf.'+label,[(x,.015,.20,.05,.05),(x,.018,.32,.067,.066),(x,.012,.43,.079,.075),(x,.008,.53,.072,.078)],pantsmat,calf,20)
    for z in [.59,.64,.7]:
        tube('Trouser_Fold',[(x-.053,-.052,z+.02),(x,-.087,z),(x+.052,-.055,z+.009)],.003,pantsmat,thigh,6)
    # 정강이 보호대의 앞 능선과 무릎판을 분리한다.
    vertices=[]
    for z,width,depth in [(.208,.058,.064),(.27,.065,.071),(.4,.081,.085),(.491,.073,.081)]:
        for j in range(9):
            u=-1+j/4
            vertices.append((x+width*u,-depth*(.56+.44*math.cos(u*math.pi/2))-.009*(1-abs(u)),z))
    obj=mesh_object('Greave.'+label,vertices,[(r*9+j,r*9+j+1,r*9+j+10,r*9+j+9) for r in range(3) for j in range(8)],steel,calf,.002)
    mod=obj.modifiers.new('Plate_Thickness','SOLIDIFY');mod.thickness=.008
    for indices in [[r*9 for r in range(4)],[r*9+8 for r in range(4)],list(range(27,36))]:
        tube('Greave_Border',[vertices[i] for i in indices],.003,edge,calf)
    tube('Greave_Ridge',[(x,-.082,.23),(x,-.103,.4),(x,-.092,.477)],.003,edge,calf)
    kneeoutline=[(x-.061,-.08,.557),(x-.032,-.092,.593),(x+.031,-.092,.593),(x+.062,-.08,.557),(x+.045,-.085,.508),(x,-.105,.489),(x-.045,-.085,.508)]
    kneeverts=kneeoutline+[(x,-.127,.545)]
    obj=mesh_object('Kneecap.'+label,kneeverts,[(i,(i+1)%7,7) for i in range(7)],steel,calf,.002)
    mod=obj.modifiers.new('Plate_Thickness','SOLIDIFY');mod.thickness=.01
    tube('Kneecap_Trim',kneeoutline+[kneeoutline[0]],.0035,edge,calf)
    for z,rxx,ryy in [(.473,.077,.082),(.287,.067,.074),(.55,.076,.09)]:
        bone=calf
        rings('Leg_Strap',[(x,.014,z-.011,rxx,ryy),(x,.014,z+.011,rxx,ryy)],leather,bone,24)
        buckle('Leg_Buckle',(x+side*(rxx-.012),-.043,z),.021,.027,bone)
    # 발끝이 넓고 발목은 좁은 부츠 단면.
    rings('Boot_Sole.'+label,[(x,-.044,.018,.082,.148),(x,-.044,.038,.086,.148),(x,-.044,.047,.082,.142)],solemat,foot,24,.002)
    rings('Boot_Upper.'+label,[(x,-.043,.047,.081,.14),(x,-.044,.073,.083,.138),(x,-.045,.106,.08,.128),(x,-.02,.145,.069,.102),(x,.015,.181,.058,.067),(x,.017,.252,.061,.067)],leather,foot,24)
    rings('Boot_Cuff.'+label,[(x,.017,.224,.068,.074),(x,.017,.271,.076,.083)],leatherlight,calf,24,.002)
    for z,y in [(.102,-.073),(.183,-.052)]:
        box('Boot_Strap',(x,y,z),(.142,.025,.022),leatherlight,foot,.004)
        buckle('Boot_Buckle',(x+side*.038,y-.016,z),.024,.024,foot)
    toe=[(x+.073*math.cos(a),-.068+.09*math.sin(a),.086+.01*math.cos(a*2)) for a in [math.pi+i*math.pi/16 for i in range(17)]]
    tube('Boot_Toecap_Seam',toe,.0022,leatherlight,foot,6)

# 부품 배치를 확인하는 기본 골격이며 관절 가중치는 후속 작업에서 조정한다.
armature=bpy.data.armatures.new('Guard_Skeleton')
rig=bpy.data.objects.new('Guard_Rig',armature)
character.objects.link(rig)
bpy.context.view_layer.objects.active=rig
rig.select_set(True)
bpy.ops.object.mode_set(mode='EDIT')
def bone(name,head,tail,parent=None):
    item=armature.edit_bones.new(name)
    item.head=head;item.tail=tail
    if parent:
        item.parent=armature.edit_bones[parent]
    return item
bone('root',(0,0,0),(0,0,.16))
bone('pelvis',(0,0,.86),(0,0,1.07),'root')
bone('spine',(0,0,1.07),(0,0,1.37),'pelvis')
bone('head',(0,0,1.37),(0,0,1.76),'spine')
for label,(shoulder,elbow,wrist,handend) in arm_points.items():
    bone('upper_arm.'+label,shoulder,elbow,'spine')
    bone('forearm.'+label,elbow,wrist,'upper_arm.'+label)
    bone('hand.'+label,wrist,handend,'forearm.'+label)
    side=-1 if label=='R' else 1
    bone('thigh.'+label,(side*.106,0,.94),(side*.106,0,.54),'pelvis')
    bone('shin.'+label,(side*.106,0,.54),(side*.106,.012,.17),'thigh.'+label)
    bone('foot.'+label,(side*.106,.012,.17),(side*.106,-.16,.06),'shin.'+label)
bpy.ops.object.mode_set(mode='OBJECT')
rig.show_in_front=True
for name,bone_name in bindings.items():
    obj=bpy.data.objects[name]
    group=obj.vertex_groups.new(name=bone_name)
    group.add(list(range(len(obj.data.vertices))),1.0,'REPLACE')
    modifier=obj.modifiers.new('Guard_Armature','ARMATURE')
    modifier.object=rig
    obj.parent=rig
rig['status']='시험용 부품 연결. 관절 가중치·손가락 본·게임 리타게팅은 후속 작업 필요.'

active_collection=props
# 둥근 방패는 나무 바탕, 금속 테두리, 손잡이를 별도 부품으로 구성한다.
sx,sy,sz=.97,.07,.55
vertices=[]
for j,(radius,depth) in enumerate([(.0,-.079),(.17,-.056),(.262,-.018)]):
    for i in range(48):
        t=2*math.pi*i/48
        vertices.append((sx+radius*math.cos(t),sy+depth,sz+radius*math.sin(t)))
faces=[]
for j in range(2):
    for i in range(48):
        a=j*48+i;b=j*48+(i+1)%48
        faces.append((a,b,b+48,a+48))
shield=mesh_object('Shield_Wood',vertices,faces,cloth)
mod=shield.modifiers.new('Shield_Thickness','SOLIDIFY');mod.thickness=.024
ring=[(sx+.261*math.cos(t),sy-.019,sz+.261*math.sin(t)) for t in [2*math.pi*i/64 for i in range(65)]]
tube('Shield_Rim',ring,.014,steel,sides=10)
for i in range(12):
    t=2*math.pi*i/12
    rivet('Shield_Rivet',(sx+.239*math.cos(t),sy-.034,sz+.239*math.sin(t)),edge,radius=.007)
for x in [-.13,-.065,0,.065,.13]:
    h=math.sqrt(.23**2-x*x)
    tube('Shield_Plank_Seam',[(sx+x,sy-.071,sz-h),(sx+x,sy-.081,sz),(sx+x,sy-.071,sz+h)],.0015,darksteel,sides=5)
emblem=[(0,.19),(-.043,.105),(-.026,.024),(-.103,.109),(-.14,.055),(-.09,.055),(-.027,-.011),(-.091,-.03),(-.088,-.056),(-.014,-.041),(-.023,-.135),(0,-.181),(.023,-.135),(.014,-.041),(.088,-.056),(.091,-.03),(.027,-.011),(.09,.055),(.14,.055),(.103,.109),(.026,.024),(.043,.105)]
obj=mesh_object('Shield_Emblem',[(sx+x,sy-.087,sz+z) for x,z in emblem],[tuple(range(len(emblem)))],trim,bevel=.001,smooth=False)
mod=obj.modifiers.new('Emblem_Thickness','SOLIDIFY');mod.thickness=.003
tube('Shield_Grip',[(sx-.06,sy+.04,sz-.06),(sx-.06,sy+.075,sz+.06),(sx+.06,sy+.075,sz+.06),(sx+.06,sy+.04,sz-.06)],.014,leather)

tube('Spear_Shaft',[(1.32,.12,.07),(1.32,.12,1.31)],.013,wood,sides=12)
for z in [.09,.16,1.15,1.26]:
    rings('Spear_Ferrule',[(1.32,.12,z-.014,.018,.018),(1.32,.12,z+.014,.018,.018)],steel,count=16)
verts=[(1.32,.12,1.61),(1.265,.12,1.37),(1.294,.12,1.32),(1.346,.12,1.32),(1.375,.12,1.37),(1.32,.083,1.386),(1.32,.157,1.386)]
mesh_object('Spear_Head',verts,[(0,1,5),(1,2,5),(2,3,5),(3,4,5),(4,0,5),(0,6,1),(1,6,2),(2,6,3),(3,6,4),(4,6,0)],steel,bevel=.001,smooth=False)

active_collection=references
reference=bpy.data.objects.new('Reference_Guard_Approved',None)
references.objects.link(reference)
reference.empty_display_type='IMAGE'
reference.data=bpy.data.images.load('D:/Portfolio/UnrealProjects/MMO/SourceArt/Characters/NPC/Turnarounds/village_guard_v2.png',check_existing=True)
reference.data.pack()
reference.empty_display_size=3
reference.location=(0,1,1)
reference.rotation_euler=(math.pi/2,0,0)
reference.hide_render=True
references.hide_viewport=True
references.hide_render=True

active_collection=studio
groundmat=material('Studio_Ground',(.16,.19,.23),0,.86)
box('Studio_Ground',(0,0,-.018),(200,200,.03),groundmat,bevel=0)
world=bpy.data.worlds.new('Guard_Studio_World')
world.use_nodes=True
background=next(n for n in world.node_tree.nodes if n.type=='BACKGROUND')
background.inputs['Color'].default_value=(.36,.42,.52,1)
background.inputs['Strength'].default_value=.35
scene.world=world
def area(name,position,energy,color,size):
    data=bpy.data.lights.new(name,'AREA');data.energy=energy;data.color=color;data.shape='DISK';data.size=size
    obj=bpy.data.objects.new(name,data);studio.objects.link(obj);obj.location=position
    obj.rotation_euler=(Vector((0,0,.95))-obj.location).to_track_quat('-Z','Y').to_euler()
area('Key',(-3,-4,5),500,(1,.88,.75),3)
area('Fill',(3,-2,3),240,(.73,.84,1),2.5)
area('Rim',(1,3,4),600,(.83,.9,1),2)
data=bpy.data.cameras.new('Guard_Camera')
camera=bpy.data.objects.new('Guard_Camera',data)
studio.objects.link(camera)
camera.location=(3,-6,2.65)
target=Vector((.28,0,.89))
camera.rotation_euler=(target-camera.location).to_track_quat('-Z','Y').to_euler()
data.type='ORTHO';data.ortho_scale=2.52
scene.camera=camera
scene.render.resolution_x=1600;scene.render.resolution_y=1400;scene.render.resolution_percentage=100
scene.render.image_settings.file_format='PNG'
scene.render.filepath=str(OUTPUT/'guard_preview.png')
scene.view_settings.view_transform='AgX'
scene.render.film_transparent=False
for area_ui in bpy.context.screen.areas:
    if area_ui.type=='VIEW_3D':
        area_ui.spaces.active.region_3d.view_perspective='CAMERA'
        area_ui.spaces.active.shading.type='MATERIAL'
for obj in bpy.context.selected_objects:
    obj.select_set(False)
rig.select_set(True)
bpy.context.view_layer.objects.active=rig

# 기본 UV를 보관하되 원화의 채색을 베이크한 텍스처라고 표시하지 않는다.
for obj in list(character.objects)+list(props.objects):
    if obj.type=='MESH' and not obj.data.uv_layers:
        layer=obj.data.uv_layers.new(name='UVMap')
        for polygon in obj.data.polygons:
            axis=max((abs(polygon.normal[index]),index) for index in range(3))[1]
            axes=[index for index in range(3) if index!=axis]
            for loop_index in polygon.loop_indices:
                point=obj.data.vertices[obj.data.loops[loop_index].vertex_index].co
                layer.data[loop_index].uv=(point[axes[0]],point[axes[1]])

report={'status':'모델링 시험작','height_m':1.801,'mesh_objects':len([o for o in character.objects if o.type=='MESH']),'base_triangles':sum(sum(len(p.vertices)-2 for p in o.data.polygons) for o in character.objects if o.type=='MESH'),'bones':len(armature.bones),'notes':['부품별 재질과 수정 가능한 메시','시험용 부품 연결 본; 애니메이션용 가중치는 후속 작업 필요','기본 투영 UV; 텍스처 아틀라스와 리토폴로지는 후속 작업 필요']}
(OUTPUT/'MODEL_REPORT.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
bpy.ops.wm.save_as_mainfile(filepath=str(OUTPUT/'VillageGuard_Prototype_v1.blend'))
print(json.dumps(report,ensure_ascii=False))
