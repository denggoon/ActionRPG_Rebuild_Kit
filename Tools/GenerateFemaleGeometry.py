"""여성 시안의 파츠 치수와 표면을 Blender에서 생성한다."""

import json
from math import sin, cos, pi, exp
import math
from pathlib import Path
import sys

import bpy
from mathutils import Vector

bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
def group(name):
    global collection
    collection = bpy.data.collections.new(name)
    scene.collection.children.link(collection)
def material(name, rgb, rough=.45, metal=.0):
    m=bpy.data.materials.new(name)
    m.diffuse_color=(*rgb,1)
    m.use_nodes=True
    shader=m.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value=(*rgb,1)
    shader.inputs["Roughness"].default_value=rough
    shader.inputs["Metallic"].default_value=metal
    return m
body=material("가지색 외장",(.095,.066,.096),.49)
core=material("몸통 안쪽",(.071,.052,.070),.46)
hinge=material("흑연색 관절",(.025,.024,.032),.33,.23)
ring=material("관절 테두리",(.049,.046,.055),.36,.25)
ivory=material("상아색",(.83,.69,.57),.51)
hair=material("자두색 머리",(.068,.039,.068),.54)
cloth=material("말린 장미색 로브",(.19,.095,.151),.63)
belt=material("허리띠",(.115,.073,.103),.45)

def surface(name,rows,mat,closed=True,sub=2,thickness=0):
    n=len(rows[0])
    verts=[tuple(v*.01 for v in p) for row in rows for p in row]
    faces=[]
    for i in range(len(rows)-1):
        for j in range(n if closed else n-1):
            k=(j+1)%n
            faces.append((i*n+j,i*n+k,(i+1)*n+k,(i+1)*n+j))
    if closed:
        faces.extend([tuple(reversed(range(n))),tuple(range(len(verts)-n,len(verts)))])
    mesh=bpy.data.meshes.new(name)
    mesh.from_pydata(verts,[],faces)
    mesh.update()
    obj=bpy.data.objects.new(name,mesh)
    collection.objects.link(obj)
    mesh.materials.append(mat)
    for f in mesh.polygons: f.use_smooth=True
    if sub:
        mod=obj.modifiers.new("곡면", "SUBSURF")
        mod.levels=sub
        mod.render_levels=sub
    if thickness:
        mod=obj.modifiers.new("옷감 두께","SOLIDIFY")
        mod.thickness=thickness*.01
    return obj

def loft(name,sections,mat,side=1,shape=None,n=24):
    rows=[]
    for z,x,y,w,d in sorted(sections):
        row=[]
        for i in range(n):
            a=2*pi*i/n
            px=side*x+w*sin(a)
            py=y-d*cos(a)
            if shape: py+=shape(z,sin(a),cos(a))
            row.append((px,py,z))
        rows.append(row)
    return surface(name,rows,mat)
def oval(name,x,y,z,w,d,h,mat):
    return loft(name,[(z+h*sin(a),x,y,max(.01,w*cos(a)),max(.01,d*cos(a))) for a in [i*pi/16 for i in range(-8,9)]],mat)
def disk(name,x,y,z,r,width,mat):
    rows=[]
    for t,rad in [(-1,.84),(-.95,.96),(-.8,1),(.8,1),(.95,.96),(1,.84)]:
        rows.append([(x+t*width,y+r*rad*cos(i*pi/16),z+r*rad*sin(i*pi/16)) for i in range(32)])
    return surface(name,rows,mat)
group("01 · 얼굴과 머리")
loft("얼굴",[(147.7,0,-2,.8,1),(149,0,-2.1,3.2,3.2),(151.5,0,-1,5.4,5.2),(155.5,0,-.3,7.8,7.4),(160.5,0,.3,8.6,8.2),(165.5,0,.6,8,7.6),(170,0,.7,5,5),(171.6,0,.7,.2,.2)],ivory,shape=lambda z,s,c:-1.05*exp(-((z-155.5)/2.2)**2-(s/.18)**2)*max(0,c)**6,n=48)
# 가르마를 따라 헤어라인을 비스듬히 내리고 뒤통수는 목덜미까지 감싼다.
rows=[]
for i in range(23):
    t=1-i/22
    row=[]
    for j in range(80):
        a=(j/80*2*pi+pi)%(2*pi)-pi
        edge=1.93-.96*exp(-((a-.52)/.56)**2)+.32*(1-cos(a))+.21*exp(-((a+.92)/.36)**2)
        phi=.015+t*edge
        yaw=a+.58*(1-t)
        span=sin(min(phi,1.54))*(1-.13*max(phi-1.54,0))
        drape=t**3.1*((1-cos(a))/2)**2
        row.append((9.25*span*sin(yaw)-3.2*drape,.55-9.15*span*cos(yaw)+7.8*drape,160+12.65*cos(phi)-32*drape))
    rows.append(row)
surface("옆가르마 헤어 캡",rows,hair)
for s,label in [(-1,"좌"),(1,"우")]:
    loft(label+" · 옆머리",[(140,8.3,2.6,.18,.18),(144,8.6,1.8,1.35,1.5),(149,8.4,-.2,1.65,2.4),(154,8.1,-1.1,1.5,2.9),(159,7.6,-1.4,1.75,3.1),(164,7,0,1,2.5),(168,5.1,.9,.6,1.5)],hair,s)
    loft(label+" · 뒤쪽 머리 다발",[(116+(s+1)*1.2,8.2,9.2,.12,.12),(120,8.5,9,2,1.9),(126,8.8,8.8,4.4,2.9),(133.5,7.7,8.1,5.5,3.6),(141,6.2,6.9,5.6,4.4),(151,4.8,6.3,4.7,4.6),(158,4.4,5.9,4.7,3.7),(163,3.6,5.2,3.1,2.5),(166.8,2,4.5,.6,.7)],hair,s)
loft("중앙 뒤쪽 머리 다발",[(113.5,-1.8,11,.1,.1),(117,-.8,11,1.8,1.3),(125,.5,11.5,4.7,2.7),(134,1.2,10.8,6,3.3),(145,.7,8.4,6.5,4.3),(155,0,7,7,4.3),(164,0,5.5,5,3),(168,0,4.3,2,1.8)],hair)
group("02 · 몸통 코어")
loft("목과 옷깃",[(138,0,0,6.6,4.8),(141,0,.2,5.1,4),(145.7,0,.2,3.8,3.8),(148.5,0,.2,3.7,3.5),(149,0,.2,3.6,3.4)],body)
loft("허리 코어",[(104,0,.5,10.5,7.1),(108,0,.3,10,7),(114,0,.4,9,6.3),(121,0,.5,10,6.8),(128.5,0,.6,12.4,7.8),(131,0,.6,12,7.7)],core)
loft("흉부 외장",[(120.4,0,.3,9.8,6.45),(121.8,0,.3,10.5,6.9),(125,0,.1,12.3,7.7),(129.5,0,.2,13.8,8.9),(134,0,.4,13.7,8),(137.5,0,.5,14,6.7),(139.4,0,.3,12.7,6.3),(141.4,0,0,7.3,4.7),(142,0,0,5.1,4.4)],body,shape=lambda z,s,c:-2.3*exp(-((z-130)/5.5)**2-((abs(s)-.43)/.35)**2)*max(c,0)**2)
loft("골반 외장",[(87,0,.5,3.6,4),(89,0,.8,7,6.6),(94,0,1,12,8.7),(99,0,.8,13,8.9),(104,0,.5,11.7,7.6),(107,0,.5,10.6,7)],body)
for s,label in [(-1,"좌"),(1,"우")]:
    group("03 · "+label+"팔과 손")
    oval(label+" 어깨 관절",s*14,.5,136,4.7,4.7,4.9,hinge)
    loft(label+" 어깨 덮개",[(130.2,16.6,.4,4.5,4.6),(131.2,16.5,.4,4.9,4.9),(134.5,16.2,.4,5.3,5.4),(138.4,15.1,.4,4.8,5),(140.7,14.5,.5,3.2,3.5),(141.4,14,.4,.9,.9)],body,s)
    loft(label+" 위팔",[(115.7,20,0,3.5,3.6),(116.8,20,.1,3.8,3.8),(122,18.8,.2,4,4.2),(130,17,.4,4.1,4.4),(132.7,16.5,.5,3.7,3.8)],body,s)
    oval(label+" 팔꿈치",s*20.6,0,114,3.6,3.5,3.6,hinge)
    disk(label+" 팔꿈치 축",s*23,0,114,2.55,1.05,ring)
    loft(label+" 아래팔",[(92.7,24.7,-1.9,2.35,2.25),(94.2,24.5,-1.8,2.6,2.5),(101,23.1,-1,3.3,3.35),(108,21.9,-.4,4.15,4.15),(111.8,21.3,-.1,3.7,3.8),(112.5,21.1,-.1,3.2,3.25)],body,s)
    oval(label+" 손목",s*24.7,-1.9,92.3,2.32,2.12,2.3,hinge)
    loft(label+" 손바닥",[(83.6,26.1,-2,1.45,2.7),(84.7,26,-2.1,1.8,3.4),(87.5,25.7,-2.3,1.9,3.1),(90,25.1,-2,1.8,2.4),(92.2,24.8,-1.95,2.1,2)],ivory,s)
    for i,length in enumerate([5.2,6.1,5.6,4.2]):
        fy=-4.45+i*1.52
        top=85.5-.35*abs(i-1)
        loft(label+" 손가락 "+str(i+2),[(top-length,25.45,fy-.57,.43,.45),(top-length+.52,25.55,fy-.55,.65,.63),(top-length*.55,26.25,fy-.25,.77,.66),(top-1.5,26.5,fy,.85,.7),(top,26.1,fy,.85,.70)],ivory,s)
    loft(label+" 엄지",[(82.6,23.75,-5.7,.48,.5),(83.4,23.7,-5.8,.78,.74),(86,23.9,-5.5,.95,.96),(88.1,24.4,-4.5,1.1,1.1),(89,25,-3.5,1,1)],ivory,s)
    group("04 · "+label+"다리와 부츠")
    loft(label+" 허벅지",[(58.2,10.7,-.8,4.55,4.9),(60,10.7,-.7,5.15,5.45),(68,10.35,0,6.2,6.7),(77,9.45,.4,7.55,7.9),(85,8.05,.75,7.9,8.2),(91,7.5,.85,7.1,7.3),(94,7.2,.8,5.1,5.3)],body,s)
    oval(label+" 무릎",s*10.7,-.8,55.8,4.6,4.65,5.05,hinge)
    disk(label+" 무릎 축",s*14.4,-.8,55.8,3.15,1,ring)
    loft(label+" 정강이",[(14.9,13.3,.6,2.9,3.2),(16.5,13.3,.5,3,3.25),(23.5,13,.9,3.55,4),(33.2,12.7,1.5,4.85,5.55),(42,12,1.55,6.1,6.5),(48,11.4,.6,5.9,5.85),(52.5,11,-.45,4.6,4.7),(53.1,10.9,-.5,4.2,4.45)],body,s)
    loft(label+" 낮은 굽 부츠",[(1.4,13.45,-2.9,4.05,8.75),(2,13.45,-3.3,4.15,9.25),(3,13.45,-3.25,4.2,9.25),(4.7,13.45,-2.8,4.05,8.65),(6.3,13.4,-1.6,3.9,7.2),(8.7,13.4,.15,3.15,4.85),(12,13.35,.5,2.96,3.43),(15.1,13.3,.5,3.04,3.28),(15.4,13.3,.5,2.96,3.2)],ivory,s)
    loft(label+" 부츠 굽",[(.15,13.45,2.9,3.22,2.8),(.4,13.45,2.9,3.4,2.95),(2.25,13.45,2.75,3.6,3.15),(3,13.45,2.5,3.55,3.2)],ivory,s)
    loft(label+" 부츠 앞창",[(.22,13.45,-7.2,3.3,4.1),(.55,13.45,-7.1,3.62,4.8),(1.55,13.45,-7,3.82,5.15),(2.6,13.45,-6.9,3.85,5)],ivory,s)
group("05 · 허리띠와 로브")
loft("허리띠",[(104.5,0,0,11.85,8.45),(104.8,0,0,12.05,8.65),(108.5,0,0,11.15,7.94),(109.2,0,0,10.92,7.8)],belt)
for s,label in [(-1,"좌"),(1,"우")]:
    for back in [False,True]:
        rows=[]
        for t in [1,.995,.92,.75,.5,.25,.06,0]:
            row=[]
            for u in [0,.009,.07,.16,.28,.4,.52,.64,.76,.88,.97,.992,1]:
                angle=(.24+1.39*u) if not back else (1.50+1.62*u)
                angle+=t*((.10 if not back else -.04)+.035*sin(pi*u))
                hem=(71+6*u+2*sin(pi*u)) if not back else (34-3*sin(pi*u)+2*u)
                z=106+(hem-106)*t
                growth=t**.77
                w=11.55+(8.8 if not back else 12.3)*growth
                d=8.45+(5.1 if not back else 8)*growth
                fold=1+.035*t*sin(2*pi*u+.2)
                row.append((s*(w+(.8*t if not back else 0))*sin(angle)*fold, -d*cos(angle)*fold+(.6 if back else -.55)*t,z))
            rows.append(row if s==1 else row[::-1])
        surface(label+(" 긴 뒤 로브" if back else " 짧은 앞 로브"),rows,cloth,False,2,.28)

parts=list(scene.objects)
for obj in parts:
    if obj.name=="흉부 외장":
        for v in obj.data.vertices:
            x,y,z=v.co
            front=max(0,min(1,-y/.055))
            arch=math.cos(min(1,abs(x)/.11)*pi*1.25)
            v.co.z+=.014*front*arch*math.exp(-((z-1.21)/.032)**2)
            v.co.y-=.014*front*math.exp(-((z-1.30)/.052)**2-((abs(x)-.048)/.041)**2)
    if "머리" in obj.name or "헤어 캡" in obj.name or "로브" in obj.name:
        obj.shape_key_add(name="기본")
        key=obj.shape_key_add(name="회전 시 흩날림")
        key.value=0
        obj.show_only_shape_key=False
        robe="로브" in obj.name
        pivot=1.06 if robe else 1.55
        span=(.38 if "짧은" in obj.name else .75) if robe else .43
        for point in key.data:
            x,y,z=point.co
            factor=max(0,min(1,(pivot-z)/span))
            short="짧은" in obj.name
            theta=(.14 if short else 1.04)*factor**.8
            axis=.02 if robe else .06
            point.co.y=axis+(y-axis)*cos(theta)+(pivot-z)*sin(theta)
            point.co.z=pivot+(y-axis)*sin(theta)+(z-pivot)*cos(theta)
            point.co.x+=(.065*(1 if x>0 else -1) if short else .035)*factor**1.5

def write_parts(destination):
    graph = bpy.context.evaluated_depsgraph_get()
    result = []
    for collection in bpy.context.scene.collection.children:
        if not collection.name.startswith(('01', '02', '03', '04', '05')):
            continue
        for part in collection.objects:
            for modifier in part.modifiers:
                if modifier.type == 'SUBSURF':
                    modifier.levels = min(modifier.levels, 1)
            bpy.context.view_layer.update()
            mesh = part.evaluated_get(graph).data
            mesh.calc_loop_triangles()
            result.append({
                'name': part.name,
                'color': list(mesh.materials[0].diffuse_color)[:3],
                'vertices': [
                    [round(float(value), 5) for value in (*[coordinate * 100 for coordinate in vertex.co], *vertex.normal)]
                    for vertex in mesh.vertices
                ],
                'triangles': [list(triangle.vertices) for triangle in mesh.loop_triangles],
            })

    if len(result) != 56:
        raise RuntimeError(f'여성 파츠 56개 필요, 생성 {len(result)}개')
    destination.parent.mkdir(parents=True, exist_ok=True)
    destination.write_text(json.dumps(result, ensure_ascii=False, separators=(',', ':')), encoding='utf-8')
    print(f'여성 파츠 {len(result)}개 생성')


if __name__ == '__main__':
    write_parts(Path(sys.argv[sys.argv.index('--') + 1]).resolve())
