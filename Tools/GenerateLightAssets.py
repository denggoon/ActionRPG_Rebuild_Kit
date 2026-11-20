"""외부 환경에서 경량 키트에 필요한 텍스처와 스켈레탈 메시를 생성한다."""
import json
from pathlib import Path
import struct
import zlib

import unreal


project = Path(unreal.Paths.project_dir()).resolve()
kit = project.parent
specification = kit / 'Specification'
manifest = json.loads((kit / 'Manifest.json').read_text(encoding='utf-8'))
if manifest.get('format') != 'MMO_REBUILD_KIT_LIGHT':
    raise RuntimeError('경량 리빌드 키트에서만 실행할 수 있습니다.')

assets = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
edit = unreal.MaterialEditingLibrary
generated = project / 'Saved/GeneratedKitArt'
generated.mkdir(parents=True, exist_ok=True)
folder = '/Game/Characters/Mannequins'


def save_png(path, size, pixels):
    raw = b''.join(b'\0' + bytes(channel for x in range(size) for channel in pixels(x, y, size)) for y in range(size))

    def chunk(tag, data):
        return struct.pack('!I', len(data)) + tag + data + struct.pack('!I', zlib.crc32(tag + data))

    header = struct.pack('!IIBBBBB', size, size, 8, 6, 0, 0, 0)
    path.write_bytes(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', header) + chunk(b'IDAT', zlib.compress(raw)) + chunk(b'IEND', b''))


def compass(x, y, size):
    u = (x + .5) / size * 2 - 1
    v = (y + .5) / size * 2 - 1
    r = u * u + v * v
    if .83 < r < .94:
        return 231, 197, 105, 255
    if r < .83 and abs(u) + abs(v) * .24 < .19:
        return (244, 221, 161, 255) if v < 0 else (153, 124, 58, 255)
    if abs(v) + abs(u) * .4 < .16 and r < .62:
        return 209, 171, 85, 255
    return 18, 30, 45, 240 if r < .94 else 0


def mouse(x, y, size):
    u, v = x / size, y / size
    inside = ((u - .5) / .35) ** 2 + ((v - .52) / .43) ** 2 < 1
    if not inside:
        return 0, 0, 0, 0
    if abs(u - .5) < .045 and .17 < v < .44:
        return 227, 190, 100, 255
    if v < .45:
        return (185, 211, 231, 255) if u < .5 else (132, 168, 199, 255)
    return 53, 72, 94, 255


def thumbnail(x, y, size, ratio):
    u, v = x / size, y / size
    body_width = .14
    head_radius = .41 / ratio
    head = (u - .5) ** 2 + (v - (.1 + head_radius)) ** 2 < head_radius ** 2
    chest = .1 + 2 * head_radius < v < .60 and abs(u - .5) < body_width
    arm = .40 < v < .64 and .14 < abs(u - .5) < .21
    leg = .59 < v < .90 and .02 < abs(u - .5) < .12
    if head or chest or arm or leg:
        return (200, 145, 88, 255) if head else (166, 113, 76, 255)
    return 27, 39, 55, 255


def texture_pixels(name, mode):
    if mode == 'compass':
        return 128, compass
    if mode == 'mouse':
        return 128, mouse
    if mode == 'preview':
        ratio = float(name.removeprefix('T_Male_').replace('_', '.'))
        return 96, lambda x, y, size: thumbnail(x, y, size, ratio)
    if mode == 'scene':
        base = (105, 122, 69) if ('Meadow' in name or 'Flora' in name) else (117, 94, 68)

        def scene(x, y, size):
            offset = ((x * 11 + y * 7 + (x // 7) * (y // 11)) % 23) - 11
            return (*[channel + offset for channel in base], 255)

        return 64, scene
    colors = {'normal': (128, 128, 255, 255), 'metallic': (0, 0, 0, 255),
              'roughness': (193, 193, 193, 255), 'base': (237, 237, 237, 255)}
    return 8, lambda x, y, size: colors[mode]


def import_texture(path, mode):
    if assets.does_asset_exist(path):
        return
    destination, name = path.rsplit('/', 1)
    png = generated / (name + '.png')
    size, pixels = texture_pixels(name, mode)
    save_png(png, size, pixels)
    task = unreal.AssetImportTask()
    task.filename = str(png)
    task.destination_path = destination
    task.destination_name = name
    task.automated = True
    task.replace_existing = False
    task.save = False
    tools.import_asset_tasks([task])
    texture = unreal.load_asset(path)
    if not isinstance(texture, unreal.Texture2D):
        raise RuntimeError(f'목업 텍스처를 만들지 못했습니다. {path}')
    if mode == 'normal':
        texture.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_NORMALMAP)
    if mode in ('normal', 'metallic', 'roughness'):
        texture.set_editor_property('srgb', False)
    if not assets.save_loaded_asset(texture, False):
        raise RuntimeError(f'목업 텍스처를 저장하지 못했습니다. {path}')


def create_style(name, style):
    path = f'{folder}/{name}'
    if assets.does_asset_exist(path):
        return
    material = tools.create_asset(name, folder, unreal.Material, unreal.MaterialFactoryNew())
    material.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
    edit.set_base_material_usage(material, unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH)
    shader = edit.create_material_expression(material, unreal.MaterialExpressionCustom, 450, 0)
    shader.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    code = '''
        float light = saturate(dot(normalize(Normal), normalize(LightDirection.xyz)) * .5 + .5);
        float width = max(0.01, Softness * STYLE_WIDTH);
        float band = smoothstep(Threshold - width, Threshold + width, light);
        float shade = lerp(band, light, STYLE_MIX);
        float3 color = lerp(dot(Base, float3(.2126,.7152,.0722)), Base, Saturation);
        float rim = pow(saturate(1 - abs(dot(normalize(Normal), normalize(View)))), max(.1, RimPower));
        return max(0, color * lerp(ShadowTint.xyz, LightTint.xyz, shade) * Brightness + rim * RimStrength * LightTint.xyz);
    '''.replace('STYLE_WIDTH', str(style[0])).replace('STYLE_MIX', str(style[1]))
    shader.set_editor_property('code', code)
    scalars = {'Threshold': .43, 'Softness': .08, 'Saturation': 1., 'RimPower': 3., 'RimStrength': .12, 'Brightness': 1.}
    vectors = {'LightDirection': (.48, .34, .8, 0), 'ShadowTint': (.65, .7, .8, 1), 'LightTint': (1., .98, .94, 1)}
    inputs = []
    for key in ('Normal', 'View', 'Base', *scalars, *vectors):
        entry = unreal.CustomInput()
        entry.set_editor_property('input_name', key)
        inputs.append(entry)
    shader.set_editor_property('inputs', inputs)

    for key, kind, output in (
        ('Normal', unreal.MaterialExpressionVertexNormalWS, ''),
        ('View', unreal.MaterialExpressionCameraVectorWS, ''),
        ('Base', unreal.MaterialExpressionVertexColor, ''),
    ):
        node = edit.create_material_expression(material, kind, -500, 0)
        assert edit.connect_material_expressions(node, output, shader, key), key
    for key, value in scalars.items():
        node = edit.create_material_expression(material, unreal.MaterialExpressionScalarParameter, -300, 0)
        node.set_editor_property('parameter_name', key)
        node.set_editor_property('default_value', value)
        assert edit.connect_material_expressions(node, '', shader, key), key
    for key, value in vectors.items():
        node = edit.create_material_expression(material, unreal.MaterialExpressionVectorParameter, -300, 0)
        node.set_editor_property('parameter_name', key)
        node.set_editor_property('default_value', unreal.LinearColor(*value))
        assert edit.connect_material_expressions(node, '', shader, key), key
    assert edit.connect_material_property(shader, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    edit.recompile_material(material)
    assert assets.save_loaded_asset(material, False), path


for path, mode in manifest['generated_textures'].items():
    import_texture(path, mode)
for name, style in [('M_MannequinCel', (.65, .12)), ('M_MannequinMobile', (1.9, .58)), ('M_MannequinPainted', (2.8, .8))]:
    create_style(name, style)

base_material = unreal.load_asset(f'{folder}/M_Mannequin')
meshes = []
for profile_path, mannequin_path in manifest['generated_meshes'].items():
    name = mannequin_path.rsplit('/', 1)[1]
    rig = specification / 'Rigs' / (name + '.json')
    if not assets.does_asset_exist(mannequin_path):
        if not unreal.MannequinEditorLibrary.build_mannequin_from_rig(str(rig), mannequin_path, base_material, name == 'Female_SecondaryMotion'):
            raise RuntimeError(f'마네킹 메시를 만들지 못했습니다. {name}')
        assert assets.save_asset(mannequin_path, only_if_is_dirty=False), mannequin_path

    mesh = unreal.load_asset(mannequin_path)
    profile_mesh = unreal.load_asset(profile_path) if assets.does_asset_exist(profile_path) else assets.duplicate_asset(mannequin_path, profile_path)
    contract = json.loads(rig.read_text(encoding='utf-8'))
    skeleton = mesh.get_editor_property('skeleton')
    physics = mesh.get_editor_property('physics_asset')
    assert skeleton.get_path_name() == contract['skeleton'] and skeleton == profile_mesh.get_editor_property('skeleton'), name
    assert (physics.get_path_name() if physics else '') == contract['physics'], name
    assert assets.save_loaded_asset(profile_mesh, False), profile_path
    meshes.append({'name': name, 'mesh': mannequin_path, 'profile_mesh': profile_path, 'skeleton': skeleton.get_path_name()})

textures = list(manifest['generated_textures'])
(project / 'Saved/GeneratedKitArt.json').write_text(json.dumps({'passed': True, 'meshes': meshes, 'textures': textures}, indent=2) + '\n', encoding='utf-8')
unreal.log(f'마네킹 {len(meshes)}종과 목업 텍스처 {len(textures)}개 생성 확인')
