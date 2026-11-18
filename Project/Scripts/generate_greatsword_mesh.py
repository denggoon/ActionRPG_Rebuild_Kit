"""날의 모서리와 금색 장식, 긴 손잡이가 있는 대검 메시를 생성한다."""
from pathlib import Path
import math

root = Path(__file__).resolve().parents[1]
folder = root / 'Import/Combat'
folder.mkdir(parents=True, exist_ok=True)
vertices, faces = [], []

def ring_mesh(rings, material):
    start = len(vertices)
    for ring in rings:
        vertices.extend(ring)
    count = len(rings[0])
    faces.append((material, [start + i + 1 for i in reversed(range(count))]))
    for k in range(len(rings) - 1):
        for i in range(count):
            a = start + k * count + i + 1
            b = start + k * count + (i + 1) % count + 1
            faces.append((material, [a, b, b + count, a + count]))
    faces.append((material, [start + (len(rings) - 1) * count + i + 1 for i in range(count)]))

def tube(zs, radii, material, sides=12):
    ring_mesh([[(math.cos(i * math.tau / sides) * radius, math.sin(i * math.tau / sides) * radius, z)
                for i in range(sides)] for z, radius in zip(zs, radii)], material)

# 검날 중앙에 능선을 만들고 가장자리는 얇게 만든다.
ring_mesh([[(width, 0, z), (width * .68, depth * .62, z), (0, depth, z),
            (-width * .68, depth * .62, z), (-width, 0, z), (-width * .68, -depth * .62, z),
            (0, -depth, z), (width * .68, -depth * .62, z)]
           for z, width, depth in [(12, 5.5, 1.05), (24, 6.0, 1.0), (109, 4.6, .85), (130, 3.1, .65), (145, .03, .03)]], 'Steel')
# 뒤로 휘어진 황금 가드.
ring_mesh([[(x, -depth, z-height), (x, depth, z-height), (x, depth, z+height), (x, -depth, z+height)]
           for x,z,height,depth in [(-17, 4, .3, .4), (-12, 8, 1.5, 1.4), (-5, 12, 1.8, 1.8),
                                   (0, 11, 2.0, 2), (5, 12, 1.8, 1.8), (12, 8, 1.5, 1.4), (17, 4, .3, .4)]], 'Gold')
tube([-29, -27, 3, 5], [1.6, 1.9, 1.9, 1.6], 'Grip')
for z in range(-26, 4, 4):
    tube([z, z+.55], [2.0, 2.0], 'Gold')
tube([-34,-32,-29,-27], [.4,2.6,2.6,1.6], 'Gold')
tube([4,6,8], [2.8,2.8,2.0], 'Gold')
# 중앙 보석은 양면으로 배치한다.
for sign in [-1, 1]:
    ring_mesh([[(-2.5, sign*2.1, 10), (0, sign*2.1, 6), (2.5, sign*2.1, 10), (0, sign*2.1, 14)],
               [(-.3, sign*3.1, 10), (0, sign*3.1, 9.6), (.3, sign*3.1, 10), (0, sign*3.1, 10.4)]], 'Gem')
lines = ['mtllib Greatsword.mtl', 'o SummonedGreatsword']
lines += [f'v {x:.6f} {y:.6f} {z:.6f}' for x,y,z in vertices]
for material in ['Steel', 'Gold', 'Grip', 'Gem']:
    lines.append('usemtl ' + material)
    lines.append('s off')
    lines.extend('f ' + ' '.join(map(str, face)) for name, face in faces if name == material)
(folder / 'Greatsword.obj').write_text('\n'.join(lines)+'\n', encoding='utf-8')
(folder / 'Greatsword.mtl').write_text('\n'.join(f'newmtl {name}\nKd {color}\n' for name,color in
    [('Steel','.7 .76 .85'),('Gold','.75 .45 .12'),('Grip','.08 .035 .1'),('Gem','.35 .07 .6')]), encoding='utf-8')
print('대검 메시 생성:',len(vertices),'정점',len(faces),'면')
