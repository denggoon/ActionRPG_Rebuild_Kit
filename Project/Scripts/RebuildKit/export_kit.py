"""대용량 원본 배경을 제외한 독립 재구축 키트를 생성한다."""
import argparse
import datetime
import hashlib
import json
import re
import shutil
import subprocess
import tempfile
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TOOLS = Path(__file__).resolve().parent
MAX_GIT_BYTES = 100 * 1024 * 1024


def kit_gitignore(destination, previous):
    # 작업 폴더의 규칙을 우선 사용하고, 없으면 이전 키트 또는 기본 규칙을 읽는다.
    for directory in (destination, previous, TOOLS / 'Portable'):
        candidate = directory / '.gitignore'
        if candidate.is_file():
            return candidate
    raise FileNotFoundError('재구축 키트의 기본 .gitignore가 없습니다.')


def digest(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def dump(path, value):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(value, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')


def fingerprint():
    stamp = hashlib.sha256()
    for folder in ['Source', 'Config', 'Content']:
        for path in sorted((ROOT / folder).rglob('*')):
            if not path.is_file():
                continue
            info = path.stat()
            record = [path.relative_to(ROOT).as_posix(), info.st_size, info.st_mtime_ns]
            if folder != 'Content':
                record.append(digest(path))
            stamp.update(json.dumps(record).encode('utf-8'))
    stamp.update((ROOT / 'MMO.uproject').read_bytes())
    return stamp.hexdigest()


def generate(output, archive=None, expected=None, engine_root=None, stage_only=False):
    initial_stamp = fingerprint()
    if expected and initial_stamp != expected:
        raise RuntimeError('빌드 시작 뒤 소스·설정·에셋이 변경되어 이 패키지의 키트로 기록하지 않습니다.')
    output = output.resolve()
    if output.name != 'MMO_REBUILD_KIT' or output == ROOT or ROOT in output.parents:
        raise ValueError('키트 대상은 원본 프로젝트 바깥의 MMO_REBUILD_KIT 폴더여야 합니다.')
    marker = output / 'Manifest.json'
    if not stage_only and output.exists() and any(output.iterdir()) and not marker.is_file():
        raise ValueError('관리 표식이 없는 기존 폴더는 변경하지 않습니다.')
    previous = json.loads(marker.read_text(encoding='utf-8-sig')) if not stage_only and marker.exists() else {}
    if previous and previous.get('format') != 'MMO_REBUILD_KIT':
        raise ValueError('다른 형식의 관리 표식이 있어 폴더를 변경하지 않습니다.')
    destination = output
    staging_root = ROOT / 'Saved/RebuildKitStaging'
    staging_root.mkdir(parents=True, exist_ok=True)
    output = Path(tempfile.mkdtemp(prefix='kit-', dir=staging_root)).resolve()
    marker = output / 'Manifest.json'
    rows = json.loads((ROOT / 'Docs/RebuildKit/asset-registry.json').read_text(encoding='utf-8-sig'))
    scene = json.loads((ROOT / 'Docs/RebuildKit/scene-contract.json').read_text(encoding='utf-8-sig'))
    assets = {row['package']: row for row in rows}
    seeds = set()
    for package in assets:
        if package.startswith(('/Game/UI/', '/Game/Input/', '/Game/Combat/', '/Game/Environment/Weather/', '/Game/Ported/MainSet/StylizedLook/')):
            if not package.startswith(('/Game/UI/Maps/DA_', '/Game/UI/Maps/T_MainSet')):
                seeds.add(package)
    for file in (ROOT / 'Source').rglob('*'):
        if file.is_file():
            for value in re.findall(r'/Game/[A-Za-z0-9_/\.\-]+', file.read_text(encoding='utf-8-sig', errors='replace')):
                package = value.split('.')[0]
                if package in assets and not package.startswith(('/Game/Environment/Water/DA_MainSet', '/Game/Camera/Occlusion/DA_')):
                    seeds.add(package)
    for material in ['MI_Cel_M_SeoyoonSurface', 'MI_Mabinogi_Cel_M_SeoyoonSurface', 'MI_TreeOfSavior_Cel_M_SeoyoonSurface']:
        seeds.add('/Game/Ported/TestLevel/StylizedLook/' + material)
    seeds.update(['/Game/Ported/TestLevel/BP_Seoyoon', '/Game/Ported/TestLevel/BP_TestLevelGameMode'])
    # 캐릭터 프로필은 런타임의 소프트 참조로 선택하므로 명시적으로 보존한다.
    seeds.update(package for package in assets if package.startswith(('/Game/Characters/With/Profiles/', '/Game/Characters/With/Preview/')))

    def collect(value):
        if isinstance(value, dict):
            for key, child in value.items():
                if key in ('asset', 'mesh', 'anim_class') and child:
                    seeds.add(child.split('.')[0])
                else:
                    collect(child)
        elif isinstance(value, list):
            for child in value:
                collect(child)
    collect(scene)
    mesh_map = json.loads((ROOT / 'Docs/RebuildKit/mannequin-meshes.json').read_text(encoding='utf-8'))
    if not mesh_map or any(original not in assets or replacement not in assets
                           for original, replacement in mesh_map.items()):
        raise RuntimeError('마네킹 에셋 조사 결과가 없습니다. 원본과 목업을 함께 조사하세요.')
    selected = set()
    todo = list(seeds)
    while todo:
        package = todo.pop()
        if package not in assets or package in selected or assets[package]['class'] == 'World':
            continue
        selected.add(package)
        if package in mesh_map:
            todo.append(mesh_map[package])
        else:
            todo.extend(assets[package]['hard_dependencies'])
    files = {}

    def copy(source, relative):
        source = source.resolve()
        target = output / relative
        target.parent.mkdir(parents=True, exist_ok=True)
        sha = digest(source)
        if not target.exists() or digest(target) != sha:
            temporary = target.with_name(target.name + '.rebuild-tmp')
            shutil.copy2(source, temporary)
            temporary.replace(target)
        files[relative.as_posix()] = {'sha256': sha, 'bytes': source.stat().st_size}

    for folder in ['Source', 'Config', 'Scripts']:
        for source in sorted((ROOT / folder).rglob('*')):
            if source.is_file() and '__pycache__' not in source.parts and source.suffix != '.pyc':
                copy(source, Path('Project') / source.relative_to(ROOT))
    # 키트에서도 제작 시트와 편집용 모델을 열고 같은 파츠를 다시 내보낼 수 있다.
    atlas = ROOT / 'SourceArt/Characters/MannequinAtlas'
    for source in sorted(atlas.iterdir()):
        if source.suffix == '.blend' or source.name.endswith('-Parts.png') or source.name == 'JointFrames.json':
            copy(source, Path('Project') / source.relative_to(ROOT))
    for source in sorted((ROOT / 'Docs').rglob('*')):
        if source.is_file() and source.suffix.lower() in ('.md', '.json', '.txt') and source.stat().st_size < 1024 * 1024:
            copy(source, Path('Reference') / source.relative_to(ROOT))
    for name in ['AGENTS.md', 'MMO.uproject']:
        copy(ROOT / name, Path('Project') / name)
    # 게임 로직은 유지하고 독립 시간 검사에서만 동기 PNG 저장을 제외한다.
    guard_path = output / 'Project/Source/MMO/GuardVerificationComponent.cpp'
    guard_source = guard_path.read_text(encoding='utf-8-sig')
    guard_entry = 'void UGuardVerificationComponent::Capture(FString const& name)\n{'
    if guard_source.count(guard_entry) != 1:
        raise RuntimeError('가드 검증 어댑터 적용 위치가 달라 검토가 필요합니다.')
    guard_source = guard_source.replace(guard_entry, guard_entry + '\n\t// 화면 저장 지연과 모션 시간 측정을 분리한다.\n\tif (FParse::Param(FCommandLine::Get(), TEXT("RebuildTimingOnly")))\n\t{\n\t\treturn;\n\t}', 1)
    guard_path.write_text(guard_source, encoding='utf-8-sig')
    files[guard_path.relative_to(output).as_posix()] = {'sha256': digest(guard_path), 'bytes': guard_path.stat().st_size}
    copy(ROOT / 'Source/MMO/GuardVerificationComponent.cpp', Path('Reference/OriginalVerification/GuardVerificationComponent.cpp'))
    for package in sorted(selected):
        if package in mesh_map:
            continue
        source = ROOT / 'Content' / (package[6:] + '.uasset')
        if not source.is_file():
            raise FileNotFoundError(package)
        copy(source, Path('Project') / source.relative_to(ROOT))
    for source in (ROOT / 'Content/Slate').rglob('*'):
        if source.is_file():
            copy(source, Path('Project') / source.relative_to(ROOT))
    backup = (ROOT / 'Saved/RebuildKitPrevious').resolve()
    copy(kit_gitignore(destination, backup), Path('.gitignore'))
    # 다음 도구는 키트 자체에서 원본 절대 경로를 요구하지 않는다.
    for source in (ROOT / 'Scripts/RebuildKit/Portable').rglob('*'):
        if source.is_file() and source.name != '.gitignore':
            copy(source, source.relative_to(ROOT / 'Scripts/RebuildKit/Portable'))
    for name in ['PROJECT_REBUILD_PROMPT.md', 'FEATURE_MATRIX.md', 'RESOURCE_CONTRACTS.md']:
        copy(ROOT / 'Docs/RebuildKit' / name, Path(name))
    copy(ROOT / 'Docs/RebuildKit/START_HERE.md', Path('README.md'))
    copy(ROOT / 'Docs/RebuildKit/scene-contract.json', Path('Specification/scene-contract.json'))
    copy(ROOT / 'Docs/RebuildKit/player-defaults.json', Path('Specification/player-defaults.json'))
    copy(ROOT / 'Docs/Explanations/content.json', Path('Specification/implementation-explanations.json'))

    # 원본 게임 설정은 사본으로 보관하고 시험 프로젝트의 시작 맵만 교체한다.
    engine = output / 'Project/Config/DefaultEngine.ini'
    text = engine.read_text(encoding='utf-8-sig').replace('/Game/Levels/MainSet31_MMO', '/Game/Levels/RebuildSandbox')
    engine.write_text(text, encoding='utf-8-sig')
    project = output / 'Project/MMO.uproject'
    descriptor = json.loads(project.read_text(encoding='utf-8-sig'))
    descriptor['Plugins'] = [p for p in descriptor['Plugins'] if p['Name'] not in ['MCPClientToolset', 'ModelContextProtocol', 'EditorToolset', 'UMGToolSet']]
    dump(project, descriptor)
    game = output / 'Project/Config/DefaultGame.ini'
    game_text = game.read_text(encoding='utf-8-sig').replace('/Game/Levels/MainSet31_MMO', '/Game/Levels/RebuildSandbox')
    game.write_text(game_text + '\n[MMO.CharacterPresentation]\nMannequinOnly=True\n', encoding='utf-8-sig')
    for path in [engine, game, project]:
        relative = path.relative_to(output).as_posix()
        files[relative] = {'sha256': digest(path), 'bytes': path.stat().st_size}
    mocks = {}
    request = {package: mesh_map[package] for package in sorted(selected.intersection(mesh_map))}
    if request:
        editor = engine_root / 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
        dump(output / 'mesh-mock-request.json', request)
        mock_log = ROOT / 'Saved/RebuildKitMeshMocks.log'
        binaries = project.parent / 'Binaries/Win64'
        binaries.mkdir(parents=True, exist_ok=True)
        for source in (ROOT / 'Binaries/Win64').iterdir():
            if source.name == 'UnrealEditor.modules' or source.suffix == '.dll':
                shutil.copy2(source, binaries / source.name)
        subprocess.run([str(editor), str(project), '-run=pythonscript',
                        f'-script={TOOLS / "install_mannequin_defaults.py"}', '-unattended', '-nullrhi', '-nosound',
                        '-DisablePlugins=Fab,Tripo3DUEBridge', f'-abslog={mock_log}'], check=True)
        (output / 'mesh-mock-result.json').unlink()
        (output / 'mesh-mock-request.json').unlink()
        for package, replacement in request.items():
            relative = 'Project/Content/' + package[6:] + '.uasset'
            path = output / relative
            info = {'mannequin': replacement, 'before_bytes': assets[package]['bytes'], 'after_bytes': path.stat().st_size}
            mocks[package] = info
            files[relative] = {'sha256': digest(path), 'bytes': info['after_bytes']}
        for name in ('Binaries', 'Saved', 'Intermediate', 'DerivedDataCache'):
            scratch = output / 'Project' / name
            if scratch.is_dir() and scratch.resolve().parent == output / 'Project':
                shutil.rmtree(scratch)
    omitted = [{'package': key, 'class': row['class'], 'reason': '대용량 배경·원본 아트 또는 편집기 미리보기 참조; 원본 코드·교체 규격은 보존'}
               for key, row in assets.items() if key not in selected]
    dependencies = {'roots': sorted(seeds), 'included': sorted(selected), 'omitted': omitted, 'mesh_mocks': mocks,
                    'soft_references': [{'package': key, 'target': dep} for key in selected
                                        for dep in assets[key]['dependencies'] if dep.startswith('/Game/') and dep not in selected]}
    dep_path = output / 'Specification/asset-selection.json'
    dump(dep_path, dependencies)
    files[dep_path.relative_to(output).as_posix()] = {'sha256': digest(dep_path), 'bytes': dep_path.stat().st_size}
    actual_files = {path.relative_to(output).as_posix(): path.stat().st_size
                    for path in output.rglob('*') if path.is_file()}
    oversized = [f'{name}: {size / 1048576:.2f} MiB'
                 for name, size in actual_files.items() if size > MAX_GIT_BYTES]
    if oversized:
        raise RuntimeError('Git 파일 크기 제한을 넘는 키트 파일:\n' + '\n'.join(oversized))
    if actual_files != {name: row['bytes'] for name, row in files.items()}:
        raise RuntimeError('기록되지 않은 파일 또는 변경된 파일 크기가 임시 키트에 있습니다.')
    try:
        commit = subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=ROOT, text=True).strip()
        dirty = subprocess.check_output(['git', 'status', '--porcelain'], cwd=ROOT, text=True)
    except (OSError, subprocess.CalledProcessError):
        commit, dirty = None, '조회 실패'
    binary = Path(archive) / 'Windows/MMO/Binaries/Win64/MMO.exe' if archive else None
    manifest = {'format': 'MMO_REBUILD_KIT', 'version': 1,
                'generated_at': datetime.datetime.now().astimezone().isoformat(),
                'engine': descriptor['EngineAssociation'], 'source_commit': commit, 'source_dirty': bool(dirty),
                'source_snapshot': 'Source·Config·에셋 파일의 실제 해시가 기준이며 커밋만으로 복원하지 않는다.',
                'package_sha256': digest(binary) if binary and binary.is_file() else None,
                'source_stamp': initial_stamp,
                'source_adaptations': ['가드 검증 Capture에 RebuildTimingOnly 플래그 추가. PNG 저장을 끄는 검사 전용이며 게임·모션·판정 로직과 합격 기준은 변경하지 않는다. 원본 검증 소스는 Reference/OriginalVerification에 보존한다.'],
                'package_source_consistency': '빌드 시작 지문 일치' if expected else '기존 패키지 해시 참고; 빌드 시작 지문은 이번 수동 생성에서 미검증',
                'validation': {'file_integrity': True, 'independent_build': False, 'all_features': False},
                'included_assets': len(selected), 'payload_bytes': sum(x['bytes'] for x in files.values()),
                'external_requirements': ['Windows', 'Unreal Engine 5.8', 'Visual Studio 2022 C++ 및 Windows SDK', 'PowerShell 7', 'Python 3', 'Node.js 문서 생성용'],
                'files': files}
    restore_files = {name: row['sha256'] for name, row in files.items()
                     if name.startswith(('Project/Source/', 'Project/Config/', 'Project/Content/', 'Tools/')) or name == 'Project/MMO.uproject'}
    signature = hashlib.sha256(json.dumps(restore_files, sort_keys=True).encode('utf-8')).hexdigest()
    manifest['restore_signature'] = signature
    validation_path = ROOT / 'Docs/RebuildKit/independent-validation.json'
    if validation_path.is_file():
        validation = json.loads(validation_path.read_text(encoding='utf-8-sig'))
        if validation.get('restore_signature') == signature:
            manifest['validation'].update(validation['validation'])
    dump(marker, manifest)
    verification = {'passed': all((output / name).is_file() and digest(output / name) == row['sha256'] for name, row in files.items()),
                    'files': len(files), 'assets': len(selected),
                    'largest_file_bytes': max(actual_files.values()),
                    'payload_mib': round(manifest['payload_bytes'] / 1048576, 2)}
    dump(ROOT / 'Docs/RebuildKit/export-verification.json', verification)
    if not verification['passed']:
        raise RuntimeError('키트 파일 무결성 검사 실패')
    if fingerprint() != initial_stamp:
        raise RuntimeError('키트 생성 중 원본이 변경되어 기존 키트를 유지합니다.')
    if stage_only:
        print(json.dumps({'staging': str(output), **verification}, ensure_ascii=False))
        return manifest
    repository_hold = None
    if backup.exists() and (backup.parent != (ROOT / 'Saved').resolve() or not (backup / 'Manifest.json').is_file()):
        raise ValueError('이전 키트 보관 경로 확인 실패')
    # 생성물에 사용자가 추가한 저장소는 삭제하지 않고 새 키트에서도 유지한다.
    if (backup / '.git').exists() and not (destination / '.git').exists():
        (backup / '.git').rename(destination / '.git')
    if backup.exists():
        if backup.parent != (ROOT / 'Saved').resolve() or not (backup / 'Manifest.json').is_file():
            raise ValueError('이전 키트 보관 경로 확인 실패')
        if (backup / '.git').exists():
            repository_archive = ROOT / 'Saved/RebuildKitRepositoryArchives' / datetime.datetime.now().strftime('%Y%m%d-%H%M%S')
            repository_archive.parent.mkdir(parents=True, exist_ok=True)
            backup.rename(repository_archive)
        else:
            shutil.rmtree(backup)
    if (destination / '.git').exists():
        repository_hold = staging_root / ('repository-' + datetime.datetime.now().strftime('%Y%m%d-%H%M%S'))
        (destination / '.git').rename(repository_hold)
    if destination.exists():
        shutil.move(str(destination), str(backup))
    try:
        shutil.move(str(output), str(destination))
    except Exception:
        if backup.exists() and not destination.exists():
            shutil.move(str(backup), str(destination))
        if repository_hold and repository_hold.exists() and destination.exists():
            repository_hold.rename(destination / '.git')
        raise
    if repository_hold and repository_hold.exists():
        repository_hold.rename(destination / '.git')
    archive_path = destination.with_suffix('.zip')
    archive_temporary = archive_path.with_suffix('.zip.tmp')
    with zipfile.ZipFile(archive_temporary, 'w', compression=zipfile.ZIP_DEFLATED, compresslevel=6) as archive_file:
        for relative in sorted([*files, 'Manifest.json']):
            archive_file.write(destination / relative, 'MMO_REBUILD_KIT/' + relative)
    archive_temporary.replace(archive_path)
    dump(ROOT / 'Docs/RebuildKit/zip-verification.json', {'bytes': archive_path.stat().st_size,
          'sha256': digest(archive_path), 'payload_bytes': manifest['payload_bytes']})
    print(json.dumps(verification, ensure_ascii=False))
    return manifest


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--output', default=str(ROOT.parent / 'MMO_REBUILD_KIT'))
    parser.add_argument('--archive')
    parser.add_argument('--expected-stamp')
    parser.add_argument('--fingerprint', action='store_true')
    parser.add_argument('--engine-root', type=Path, default=Path('C:/Program Files/Epic Games/UE_5.8'))
    parser.add_argument('--stage-only', action='store_true')
    args = parser.parse_args()
    if args.fingerprint:
        print(fingerprint())
    else:
        generate(Path(args.output), args.archive, args.expected_stamp, args.engine_root, args.stage_only)
