"""FBX의 객체 ID와 저장 시각을 제외하고 실제 모션 곡선을 비교한다."""
import hashlib
import json
import struct
import zlib
from pathlib import Path


def read_fbx(path):
    data = path.read_bytes()
    version = struct.unpack_from('<I', data, 23)[0]
    wide = version >= 7500
    header = '<QQQB' if wide else '<IIIB'
    size = struct.calcsize(header)

    def node(offset):
        end, count, length, name_size = struct.unpack_from(header, data, offset)
        if not end:
            return None, offset + size
        start = offset + size
        name = data[start:start + name_size].decode('utf-8')
        cursor = start + name_size
        properties = []
        for _ in range(count):
            kind = chr(data[cursor])
            cursor += 1
            if kind in 'YCLFDI':
                fmt = {'Y': 'h', 'C': '?', 'L': 'q', 'F': 'f', 'D': 'd', 'I': 'i'}[kind]
                properties.append(struct.unpack_from('<' + fmt, data, cursor)[0])
                cursor += struct.calcsize(fmt)
            elif kind in 'SR':
                length = struct.unpack_from('<I', data, cursor)[0]
                cursor += 4
                value = data[cursor:cursor + length]
                properties.append(value.decode('utf-8', errors='replace') if kind == 'S' else value)
                cursor += length
            else:
                count_array, encoding, packed = struct.unpack_from('<III', data, cursor)
                cursor += 12
                value = data[cursor:cursor + packed]
                cursor += packed
                value = zlib.decompress(value) if encoding else value
                properties.append((kind, count_array, value))
        children = []
        while cursor < end - size:
            child, cursor = node(cursor)
            if child:
                children.append(child)
        return {'name': name, 'properties': properties, 'children': children}, end

    nodes = []
    cursor = 27
    while cursor + size < len(data):
        entry, cursor = node(cursor)
        if not entry:
            break
        nodes.append(entry)
    return nodes


def motion(path):
    roots = read_fbx(path)
    objects = next(x for x in roots if x['name'] == 'Objects')['children']
    connections = next(x for x in roots if x['name'] == 'Connections')['children']
    lookup = {x['properties'][0]: x for x in objects}
    links = {x['properties'][1]: x['properties'][2:] for x in connections
             if x['properties'][0] == 'OP'}
    curves = {}
    duration = 0.0
    for entry in objects:
        if entry['name'] != 'AnimationCurve':
            continue
        ident = entry['properties'][0]
        if ident not in links:
            continue
        parent, axis = links[ident]
        if parent not in links:
            continue
        bone, channel = links[parent]
        name = lookup[bone]['properties'][1].split('\x00')[0]
        arrays = {x['name']: x['properties'][0] for x in entry['children']
                  if x['name'] in ['KeyTime', 'KeyValueFloat']}
        times = arrays['KeyTime'][2]
        if times:
            duration = max(duration, struct.unpack_from('<q', times, len(times) - 8)[0] / 46186158000)
        curves[name + '/' + channel + '/' + axis] = hashlib.sha256(times + arrays['KeyValueFloat'][2]).hexdigest()
    digest = hashlib.sha256(json.dumps(curves, sort_keys=True).encode()).hexdigest()
    return {'curves': len(curves), 'duration': duration, 'digest': digest,
            'bone_names': [x['properties'][1].split('\x00')[0] for x in objects if x['name'] == 'Model']}


root = Path(r'D:\Portfolio\UnrealProjects')
report = {}
for name in ['idle', 'walking', 'running', 'jump', 'left turn', 'right turn']:
    basic = motion(root / 'Female Basic Locomotion Pack' / (name + '.fbx'))
    female = motion(root / 'Female Locomotion Pack' / (name + '.fbx'))
    report[name] = {'basic': basic, 'female': female, 'identical_motion_curves': basic['digest'] == female['digest']}
    print(name, '동일 곡선:', report[name]['identical_motion_curves'], '길이:', basic['duration'], female['duration'])
output = Path(__file__).resolve().parents[1] / 'Docs/Porting/SeoyoonLocomotion/fbx-comparison.json'
output.parent.mkdir(parents=True, exist_ok=True)
output.write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
