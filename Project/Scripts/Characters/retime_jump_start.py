"""도약 클립의 자세 데이터는 보존하고 재생 시간만 압축한다."""
import hashlib
import json
import shutil
from pathlib import Path

import unreal

ROOT = Path(unreal.Paths.project_dir()).resolve()
TARGET_SECONDS = 0.18


def configure(clip):
    # 기존 값에 곱하지 않아 재실행하거나 다시 베이크해도 속도가 누적되지 않는다.
    clip.set_editor_property('rate_scale', clip.sequence_length / TARGET_SECONDS)


def main():
    folder = ROOT / 'Docs/Characters/JumpTiming'
    folder.mkdir(parents=True, exist_ok=True)
    paths = ['/Game/Characters/Seoyoon/Locomotion/Animations/A_Seoyoon_JumpStart']
    for suffix in ['3_5', '4_0', '4_3', '4_5']:
        variant = 'V_' + suffix + ('_Final' if suffix == '3_5' else '')
        paths.append(f'/Game/Characters/With/Variants/{variant}/Animation/A_With_{suffix}_JumpStart')
    changed_files = {Path('Content' + path[5:] + '.uasset').as_posix() for path in paths}
    # 범위 밖 에셋과 점프 물리 소스의 해시를 전후 비교한다.
    protected = list((ROOT / 'Content/Characters').rglob('*.uasset'))
    protected += [ROOT / 'Source/MMO/TestLevelCharacter.cpp', ROOT / 'Source/MMO/CharacterLocomotionAnimInstance.cpp']
    digest = lambda path: hashlib.sha256(path.read_bytes()).hexdigest()
    before = {str(path.relative_to(ROOT)): digest(path) for path in protected
              if path.relative_to(ROOT).as_posix() not in changed_files}
    rows = []
    for path in paths:
        clip = unreal.load_asset(path)
        assert clip, path
        disk = ROOT / ('Content' + path[5:] + '.uasset')
        backup = ROOT / 'Saved/JumpTimingPrevious' / disk.relative_to(ROOT)
        backup.parent.mkdir(parents=True, exist_ok=True)
        if not backup.exists():
            shutil.copy2(disk, backup)
        old_rate = clip.get_editor_property('rate_scale')
        options = unreal.AnimPoseEvaluationOptions()
        times = [clip.sequence_length * i / 12 for i in range(13)]
        bones = ['Hips', 'Head', 'LeftFoot', 'RightFoot']
        def sample():
            return [[unreal.AnimPoseExtensions.get_bone_pose(
                unreal.AnimPoseExtensions.get_anim_pose_at_time(clip, time, options),
                bone, unreal.AnimPoseSpaces.WORLD).translation for bone in bones] for time in times]
        original = sample()
        configure(clip)
        assert unreal.EditorAssetLibrary.save_loaded_asset(clip, False), path
        error = max((a - b).length() for old, new in zip(original, sample()) for a, b in zip(old, new))
        assert error < 0.001, (path, error)
        duration = clip.sequence_length / clip.get_editor_property('rate_scale')
        assert abs(duration - TARGET_SECONDS) < 0.0001
        rows.append({'clip': path, 'source_duration': clip.sequence_length,
                     'before_rate': old_rate, 'after_rate': clip.get_editor_property('rate_scale'),
                     'before_seconds': clip.sequence_length / old_rate, 'after_seconds': duration,
                     'unchanged_pose_max_error_cm': error})
    unchanged = all(digest(ROOT / path) == value for path, value in before.items())
    assert unchanged, '수정 대상 밖의 에셋 또는 점프 물리 코드가 변경됐습니다.'
    report = {'reviewed': '2026-11-06', 'passed': unchanged,
              'target_seconds': TARGET_SECONDS, 'clips': rows,
              'protected_files': len(before), 'protected_hashes': before}
    (folder / 'asset-verification.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
    print('JUMP_TIMING_ASSETS_PASS', len(rows), len(before))


if __name__ == '__main__':
    main()
