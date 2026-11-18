"""실제 폐허 구도의 수정 전후 판정과 반복 캡처를 비교한다."""
import json
from pathlib import Path
from PIL import Image

root = Path(__file__).resolve().parents[1]
saved = root / 'Saved/CameraOcclusionPackage/Windows/MMO/Saved'
output = root / 'Docs/CameraOcclusion/SilhouetteTerrainVerification'
output.mkdir(parents=True, exist_ok=True)
rows = []
for index in range(32):
    before = json.loads((saved / 'SilhouetteMeshyBefore' / f'Case-{index:02}.json').read_text(encoding='utf-8-sig'))
    after = json.loads((saved / 'SilhouetteMeshyAfter' / f'Case-{index:02}.json').read_text(encoding='utf-8-sig'))
    assert before['name'] == after['name'] and before['camera'] == after['camera']
    rows.append({'case': index, 'name': after['name'], 'before': before['amount'], 'after': after['amount']})
repeat = [json.loads(path.read_text(encoding='utf-8-sig'))['amount']
          for path in sorted((saved / 'SilhouetteRepeatAfter').glob('Case-*.json'))]
changed = [row['case'] for row in rows if row['before'] != row['after']]
passed = changed == [5, 17] and all(rows[index]['after'] == 0 for index in changed)
passed &= rows[7]['after'] == 1 and len(repeat) == 20 and all(amount == 0 for amount in repeat)
# 금색 계열에는 의상과 풀이 포함되므로 아래 수치는 합격 판정에 쓰지 않는다.
pixel_counts = []
for run in ['SilhouetteMeshyBefore', 'SilhouetteMeshyAfter', 'SilhouetteRepeatAfter']:
    counts = []
    for path in sorted((saved / run).glob('On-*.png')):
        with Image.open(path) as source:
            image = source.convert('RGB')
            width, height = image.size
            region = image.crop((int(width*.42), int(height*.30), int(width*.61), int(height*.83)))
            pixels = region.get_flattened_data()
            counts.append(sum(1 for red, green, blue in pixels if red > 155 and green > 110 and blue < 120
                              and red-green > 20 and green-blue > 35))
    pixel_counts.append({'run': run, 'gold_family_pixels': counts})
report = {'passed': bool(passed), 'cases': rows, 'repeat_amounts': repeat, 'pixel_counts': pixel_counts,
          'note': '사용자 영상의 정확한 위치가 아닌 실제 레벨 폐허 32구도 비교다. 캡처에는 CPU 판정과 별개로 후처리를 강제했다. 금색 픽셀 수에는 풀과 의상이 섞이므로 보조 자료이며 전체 프레임의 점멸 부재를 보장하지 않는다.'}
(output / 'results.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
print('SILHOUETTE_TERRAIN_OK' if passed else 'SILHOUETTE_TERRAIN_FAILED')
raise SystemExit(0 if passed else 1)
