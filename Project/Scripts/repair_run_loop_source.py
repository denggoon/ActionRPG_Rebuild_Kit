"""Unity 이동 클립 전체를 보간해 포팅용 GLB의 잘린 반복 구간을 복원한다."""
import json
import math
import re
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = Path('D:/Portfolio/UnityProjects/MMO_Unity6000_4_8_f1/Assets/_Arts/Character/Seoyoon/Animation/Seoyoon_Run_Stabilized.anim')

def curves(text, section):
    block = re.search(r'^  ' + section + r':\n(.*?)(?=^  m_)', text, re.M | re.S).group(1)
    result = {}
    for track in block.split('  - curve:')[1:]:
        path = re.search(r'^    path: (.*)$', track, re.M).group(1)
        keys = []
        for match in re.finditer(r'time: ([^\n]+)\n        value: (\{[^\n]+)\n        inSlope: (\{[^\n]+)\n        outSlope: (\{[^\n]+)', track):
            values = [tuple(float(v) for v in re.findall(r'[xyzw]: ([^,}]+)', item)) for item in match.groups()[1:]]
            keys.append((float(match.group(1)), *values))
        assert keys, path
        result[path.split('/')[-1]] = keys
    return result

def sample(keys, time):
    if time <= keys[0][0]:
        return keys[0][1]
    if time >= keys[-1][0]:
        return keys[-1][1]
    for left, right in zip(keys, keys[1:]):
        if left[0] <= time <= right[0]:
            span = right[0] - left[0]
            t = (time-left[0])/span
            if not all(math.isfinite(value) for value in left[3] + right[2]):
                return tuple(a + (b-a)*t for a, b in zip(left[1], right[1]))
            return tuple((2*t**3-3*t*t+1)*a+(t**3-2*t*t+t)*span*da+(-2*t**3+3*t*t)*b+(t**3-t*t)*span*db for a, da, b, db in zip(left[1], left[3], right[1], right[2]))
    raise AssertionError(time)

def main():
    source = (ROOT/'Import/UnityTestLevel/Seoyoon_Normalized.glb').read_bytes()
    size = struct.unpack_from('<I', source, 12)[0]
    document = json.loads(source[20:20+size])
    binary = bytearray(source[28+size:])
    text = SOURCE.read_text(encoding='utf-8')
    duration = float(re.search(r'm_StopTime: ([^\n]+)', text).group(1))
    tracks = {kind: curves(text, section) for kind, section in [('rotation','m_RotationCurves'),('translation','m_PositionCurves'),('scale','m_ScaleCurves')]}
    animation = next(a for a in document['animations'] if 'Run_Stabilized' in a['name'])
    # 원본 Animator의 재생 속도 1.2를 시간축에 반영한다.
    frames = round(duration*60)
    times = [i*duration/frames for i in range(frames+1)]
    def accessor(rows, kind):
        binary.extend(b'\0'*(-len(binary)%4))
        offset = len(binary)
        for row in rows:
            binary.extend(struct.pack('<'+'f'*len(row), *row))
        view = len(document['bufferViews'])
        document['bufferViews'].append({'buffer':0,'byteOffset':offset,'byteLength':len(binary)-offset})
        result = len(document['accessors'])
        document['accessors'].append({'bufferView':view,'componentType':5126,'count':len(rows),'type':kind,'min':[min(r[i] for r in rows) for i in range(len(rows[0]))],'max':[max(r[i] for r in rows) for i in range(len(rows[0]))]})
        return result
    time_accessor = accessor([(t/1.2,) for t in times], 'SCALAR')
    seams = {}
    for channel in animation['channels']:
        kind = channel['target']['path']
        name = document['nodes'][channel['target']['node']]['name']
        keys = tracks[kind].get(name)
        assert keys is not None, (name, kind)
        values = [sample(keys,t) for t in times]
        if kind == 'rotation':
            values = [tuple(v/math.sqrt(sum(c*c for c in row)) for v in (-row[0],row[1],row[2],-row[3])) for row in values]
            seams[name] = math.degrees(2*math.acos(min(1,abs(sum(a*b for a,b in zip(values[0],values[-1]))))))
        elif kind == 'translation':
            values = [(-row[0]*.01,row[1]*.01,row[2]*.01) for row in values]
        animation['samplers'][channel['sampler']] = {'input':time_accessor,'output':accessor(values,'VEC4' if kind=='rotation' else 'VEC3'),'interpolation':'LINEAR'}
    document['buffers'][0]['byteLength'] = len(binary)
    encoded = json.dumps(document,separators=(',',':')).encode()
    encoded += b' '*(-len(encoded)%4)
    binary.extend(b'\0'*(-len(binary)%4))
    output = struct.pack('<III',0x46546C67,2,28+len(encoded)+len(binary)) + struct.pack('<II',len(encoded),0x4E4F534A)+encoded+struct.pack('<II',len(binary),0x004E4942)+binary
    (ROOT/'Import/UnityTestLevel/Seoyoon_RunLoop.glb').write_bytes(output)
    report = {'source_duration':duration,'playback_rate':1.2,'export_duration':times[-1]/1.2,'frames':len(times),'seam_degrees':seams}
    (ROOT/'Docs/Porting/run-loop-source-verification.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
    assert max(seams.values()) < 5, report
    print(json.dumps(report,ensure_ascii=False,indent=2))

if __name__ == '__main__':
    main()
