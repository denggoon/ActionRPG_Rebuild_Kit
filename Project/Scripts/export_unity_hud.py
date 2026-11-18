"""Unity 프리팹의 HUD 계층을 읽기 전용으로 추출한다. 원본을 수정하지 않는다."""
import json
import re
from pathlib import Path

SOURCE = Path('D:/Portfolio/UnityProjects/MMO_Unity6000_4_8_f1')
DEST = Path(__file__).resolve().parents[1]
raw = (SOURCE / 'Assets/Prefabs/System/_System.prefab').read_text(encoding='utf-8-sig')
objects = {int(m[1]): m[2] for m in re.finditer(r'^--- !u!\d+ &(\d+)\n(.*?)(?=^--- |\Z)', raw, re.M | re.S)}

def scalar(body, key, default=''):
    match = re.search(r'^\s+' + re.escape(key) + r': (.*)', body, re.M)
    if not match:
        return default
    value = match[1]
    if value.startswith('"'):
        tail = body[match.start(1):]
        value = re.match(r'"(?:[^"\\]|\\.)*"', tail, re.S)[0]
        value = re.sub(r'\\\n\s*', '', value)
        value = re.sub(r'\n\s*', ' ', value)
        value = re.sub(r'\\x([0-9a-fA-F]{2})', r'\\u00\1', value)
        return json.loads(value)
    return value

def vector(body, key, keys='xy', defaults=None):
    value = scalar(body, key)
    return [float(re.search(r'\b' + k + r': ([-\d.eE+]+)', value)[1]) for k in keys] if value else (defaults or [0] * len(keys))

def reference(body, key):
    return int(re.search(r'fileID: (-?\d+)', scalar(body, key, '{fileID: 0}'))[1])

sprites = {}
for meta in (SOURCE / 'Assets/UI/GoldenOathHUD/Sprites').rglob('*.png.meta'):
    data = meta.read_text()
    sprites[re.search(r'^guid: (\w+)', data, re.M)[1]] = {
        'name': meta.name[:-9], 'border': vector(data, 'spriteBorder', 'xyzw')}

nodes = []
def visit(rect_id, parent=-1, path=''):
    if rect_id not in objects:
        print(f'별도 프리팹 참조: {rect_id} ({path})')
        return
    rect = objects[rect_id]
    obj = objects[reference(rect, 'm_GameObject')]
    name = scalar(obj, 'm_Name')
    node = dict(name=name, path=f'{path}/{name}'.strip('/'), parent=parent,
                position=vector(rect, 'm_AnchoredPosition'), size=vector(rect, 'm_SizeDelta'),
                anchorMin=vector(rect, 'm_AnchorMin'), anchorMax=vector(rect, 'm_AnchorMax'),
                pivot=vector(rect, 'm_Pivot'), scale=vector(rect, 'm_LocalScale'),
                active=scalar(obj, 'm_IsActive') == '1')
    index = len(nodes)
    nodes.append(node)
    for comp_id in re.findall(r'component: \{fileID: (\d+)\}', obj):
        comp = objects[int(comp_id)]
        if '  m_Sprite:' in comp:
            guid = re.search(r'guid: (\w+)', scalar(comp, 'm_Sprite'))
            node['image'] = dict(sprites.get(guid[1], {}) if guid else {}, color=vector(comp, 'm_Color', 'rgba'),
                                  raycast=scalar(comp, 'm_RaycastTarget') == '1', type=int(scalar(comp, 'm_Type', '0')),
                                  fill=float(scalar(comp, 'm_FillAmount', '1')))
        if '  m_Text:' in comp:
            node['text'] = dict(value=scalar(comp, 'm_Text'), color=vector(comp, 'm_Color', 'rgba'),
                               fontSize=int(scalar(comp, 'm_FontSize')), alignment=int(scalar(comp, 'm_Alignment')))
        if '  m_OnClick:' in comp:
            node['action'] = dict(method=scalar(comp, 'm_MethodName'), string=scalar(comp, 'm_StringArgument'),
                                 integer=int(scalar(comp, 'm_IntArgument', '0')))
        if '  m_FillRect:' in comp:
            node['slider'] = float(scalar(comp, 'm_Value', '0'))
    children = re.search(r'  m_Children:(.*?)(?=  m_Father:)', rect, re.S)[1]
    for child in re.findall(r'fileID: (\d+)', children):
        visit(int(child), index, node['path'])

root = next(key for key, body in objects.items() if body.startswith('GameObject:') and scalar(body, 'm_Name') == 'GoldenOathHUD')
rect_id = int(re.search(r'component: \{fileID: (\d+)\}', objects[root])[1])
visit(rect_id)
payload = json.dumps(nodes, ensure_ascii=False, separators=(',', ':'))
chunks = [payload[i:i+8000] for i in range(0, len(payload), 8000)]
expression = ' +\n'.join('FString(UTF8_TO_TCHAR(R"HUD(' + chunk + ')HUD"))' for chunk in chunks)
(DEST / 'Source/MMO/UnityHudData.inl').write_text('// Unity 프리팹에서 자동 추출한 HUD 원본 데이터다.\nstatic FString const UnityHudJson = ' + expression + ';\n', encoding='utf-8')
(DEST / 'Docs/Porting/UnityHud-source.json').write_text(json.dumps(nodes, ensure_ascii=False, indent=2), encoding='utf-8')
print(json.dumps({'nodes': len(nodes), 'buttons': sum('action' in n for n in nodes), 'images': sum('image' in n for n in nodes)}, ensure_ascii=False))
