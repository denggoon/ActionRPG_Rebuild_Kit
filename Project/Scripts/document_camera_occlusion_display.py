"""검증이 끝난 가림 표시 패키지의 설명과 화면을 정리한다."""
import hashlib
import json
import shutil
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
PACKAGE = ROOT / 'Saved/CameraDisplayPackage/Windows/MMO'
DOCS = ROOT / 'Docs/CameraOcclusion'
REPORTS = DOCS / 'DisplayVerification'


def read(path):
    content = path.read_bytes()
    return json.loads(content.decode('utf-16' if content.startswith(b'\xff\xfe') else 'utf-8-sig'))


def write(path, value):
    path.write_text(json.dumps(value, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')


def append(path, heading, content):
    if heading not in path.read_text(encoding='utf-8-sig'):
        with path.open('a', encoding='utf-8') as output:
            output.write(f'\n\n{heading}\n\n{content}\n')


def main():
    REPORTS.mkdir(exist_ok=True)
    executable = PACKAGE / 'Binaries/Win64/MMO.exe'
    containers = sorted(path for path in (PACKAGE / 'Content/Paks').iterdir() if path.is_file())
    built = max(path.stat().st_mtime for path in [executable] + containers)
    counts = {}
    for name, relative in [
        ('wall', 'CameraOcclusionVerification.json'),
        ('trees', 'TreeSilhouetteVerification/results.json'),
        ('presets', 'CameraPresetVerification/results.json')
    ]:
        path = PACKAGE / 'Saved' / relative
        data = read(path)
        assert path.stat().st_mtime > built and data['passed'], (name, data)
        counts[name] = data['checks'] if isinstance(data['checks'], int) else len(data['checks'])
        write(REPORTS / f'{name}.json', data)
    for name in ['Panel', 'ModeDropdown', 'Blocked', 'FullFade', 'LocalDither', 'LocalCutout', 'Silhouette']:
        path = PACKAGE / 'Saved/CameraOcclusionCaptures' / f'{name}.png'
        assert path.stat().st_mtime > built, name
        shutil.copy2(path, REPORTS / path.name)
    for source, name in [
        ('Mode-1-1', 'TreeFade'), ('Mode-2-1', 'TreeDither'), ('Cutout-1', 'TreeCutout'), ('On-1', 'TreeSilhouette')
    ]:
        path = PACKAGE / 'Saved/TreeSilhouetteVerification' / f'{source}.png'
        assert path.stat().st_mtime > built, source
        shutil.copy2(path, REPORTS / f'{name}.png')
    digest = lambda path: hashlib.file_digest(path.open('rb'), 'sha256').hexdigest()
    write(REPORTS / 'execution.json', {
        'passed': True,
        'counts': counts,
        'executable_sha256': digest(executable),
        'containers': {p.name: digest(p) for p in containers},
        'independent_rebuild_verified': False
    })
    append(ROOT / 'Docs/Updates/README.md', '## 추가 · 2026.11.16 캐릭터 가림 표시 선택',
           '- 카메라 설정의 시야 확보 메뉴에서 전체 페이드, 주변 디더링, 주변 컷아웃, 실루엣을 전환할 수 있습니다.\n'
           '- 방식별 조절값을 표시하고 기존 카메라 프리셋을 새 형식으로 불러옵니다.\n'
           '- 현재 레벨의 지원 건물과 나무에 적용하며, 묶인 나무는 실제로 가린 인스턴스에만 표시 효과가 적용됩니다.')
    append(ROOT / 'Docs/IMPLEMENTATION_PROMPTS.md', '## 2026-11-16 카메라 가림 표시 통합',
           '기존 전체 페이드·PC 주변 제거·실루엣을 한 선택 메뉴에 모으고, 영상과 같은 주변 디더링을 추가한다. 네 가지 방식의 UI 시안과 구현 계획을 승인하여 적용을 요청했다.')
    append(DOCS / 'README.md', '## 최신 가림 표시 선택 메뉴',
           '시야 확보에서 네 가지 표시 방식 중 하나를 고르는 현재 사양과 이전 파일 변환 규칙은 [캐릭터 가림 표시](DISPLAY_MODES.md)에 있다. 위의 개별 토글과 버전 6 설명은 이전 사양이다.')
    append(DOCS / 'DISPLAY_MODES.md', '## 검수 화면과 결과',
           'DisplayVerification 폴더에 패널과 펼친 선택 메뉴, 같은 벽과 같은 나무의 방식별 화면, 가림·나무·프리셋 실행 검사를 보관한다.')
    append(ROOT / 'Docs/RebuildKit/FEATURE_MATRIX.md', '## 캐릭터 가림 표시 선택 · 2026-11-16',
           '켜고 끄기와 네 표시 방식, 방식별 설정, 원근·직교 시점, 이전 JSON 변환과 A/B 비교를 검사한다. 지원 나무에서는 가린 인스턴스만 반응하고 방식 전환 시 이전 데이터가 복구되는지도 확인한다.')
    append(ROOT / 'Docs/RebuildKit/RESOURCE_CONTRACTS.md', '## 캐릭터 가림 표시 재질 · 2026-11-16',
           '가림 대상 마스터 재질은 configure_camera_occlusion_display.py에서 CameraOcclusionMaskV2 마스크에 연결한다. 기존 Opacity Mask를 곱한다. Custom Primitive Data 24~30과 지원 인스턴스의 임시 사용자 데이터 0을 사용한다. 교체 에셋에서는 머티리얼 도메인·기존 슬롯·수관 프로필과 실제 화면을 확인한다.')
    path = ROOT / 'Docs/Explanations/content.json'
    doc = read(path)
    article = {
        'id': 'camera-occlusion-display', 'title': '캐릭터 가림 표시와 네 가지 재질 처리',
        'summary': '가림 표시 선택 하나로 페이드, 주변 디더링, 주변 컷아웃, 실루엣을 전환한다.',
        'goal': '카메라와 캐릭터 사이에 벽이나 나무가 들어올 때 원하는 방식으로 위치와 동작을 확인한다.',
        'status': '구현됨', 'reviewed': '2026-11-16',
        'steps': [
            {'title': '표시 방식 선택', 'detail': '기존 카메라 패널에서 방식을 고른다. A/B와 같은 설정 수치로 저장하고 이전 JSON은 새 방식으로 변환한다.'},
            {'title': '가리는 대상 확인', 'detail': '벽은 충돌 조회 결과를 사용하고 나무는 등록한 수관 영역을 인스턴스별로 확인한다.'},
            {'title': '화면에 반영', 'detail': '구조물을 변경하는 세 방식은 마스크용 데이터를 넘긴다. 실루엣은 가려진 PC 픽셀만 기존 깊이 후처리로 표시한다.'},
            {'title': '원래 표시 복원', 'detail': '가림이 해제되거나 방식을 바꾸면 가림 데이터와 깊이·스텐실을 기존 값으로 복구한다.'}
        ],
        'modules': [
            {'file': 'Source/MMO/CameraSettingsWidget.cpp', 'role': '선택 메뉴와 방식별 조절값 표시'},
            {'file': 'Source/MMO/CameraSettingsPreset.cpp', 'role': '이전 JSON 호환과 새 값 검증'},
            {'file': 'Source/MMO/CameraOcclusionComponent.cpp', 'role': '표시 방식 선택, 대상별 상태 갱신과 원복'},
            {'file': 'Source/MMO/CameraTreeSilhouette.cpp', 'role': '수관과 인스턴스별 가림 검사'},
            {'file': 'Scripts/configure_camera_occlusion_display.py', 'role': '기존 재질 그래프의 마스크 연결'},
            {'file': 'Scripts/Shaders/CameraOcclusionDisplay.hlsl', 'role': '주변 디더링과 컷아웃의 픽셀 판정'}
        ],
        'stack': [
            {'name': 'UMG·C++', 'role': '방식별 조절값과 카메라 프리셋 연동'},
            {'name': 'Masked 재질·Custom Primitive Data', 'role': '벽과 나무의 기존 색상 및 마스크를 유지하며 가림 부분만 조절'},
            {'name': 'Per Instance Custom Data', 'role': '묶인 나무 중 필요한 인스턴스만 적용'},
            {'name': 'Custom Depth·Stencil', 'role': '실제 가려진 PC 픽셀 구분'}
        ],
        'example': '같은 벽 앞에서 디더링을 고르면 PC 주변에 점무늬가 남고, 컷아웃에서는 그 부분이 깨끗하게 열린다. 실루엣에서는 벽을 그대로 보며 가려진 캐릭터 위치를 확인한다.',
        'cautions': ['기존 전체 페이드와 실루엣이 함께 켜진 프리셋은 전체 페이드를 우선한다.',
                     '재질 마스크는 지원 대상에 적용한다. 이미 사용자 데이터를 사용하는 인스턴스의 슬롯은 덮지 않는다.',
                     '수관 프로필에 없는 신규 나무는 등록과 화면 검증이 필요하다.'],
        'debug': ['방식과 지원 재질 수를 확인한 뒤 같은 장면에서 끄기와 비교한다.',
                  '나무 무리에서는 한 인스턴스만 가리도록 배치하고 다른 인스턴스의 값을 검사한다.',
                  '모드를 바꿀 때 이전 마스크와 실루엣이 남는지 확인한다.'],
        'checks': ['Docs/CameraOcclusion/DisplayVerification/execution.json', 'Docs/CameraOcclusion/DisplayVerification/wall.json',
                   'Docs/CameraOcclusion/DisplayVerification/trees.json', 'Docs/CameraOcclusion/DisplayVerification/presets.json'],
        'references': ['Docs/CameraOcclusion/DISPLAY_MODES.md', 'Docs/CameraOcclusion/TREE_SILHOUETTE.md'],
        'history': [{'date': '2026-11-16', 'change': '네 가지 가림 방식 통합, 재질 마스크와 카메라 프리셋 연동'}]
    }
    doc['articles'] = [item for item in doc['articles'] if item['id'] != article['id']] + [article]
    doc['updated'] = '2026-11-16'
    write(path, doc)
    print(counts)


if __name__ == '__main__':
    main()
