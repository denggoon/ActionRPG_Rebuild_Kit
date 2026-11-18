"""실루엣 캡처의 PC 영역에서 잘못 남은 금색 픽셀을 검사한다."""
import json
from pathlib import Path
from PIL import Image

root = Path(__file__).resolve().parents[1] / 'Docs/CameraOcclusion/SilhouetteVerification'
results = []
names = [f'ClearSilhouette-{index}.png' for index in range(6)] + ['ClearSilhouette-Off.png', 'Silhouette.png']
for name in names:
    with Image.open(root / name) as source:
        image = source.convert('RGB')
        width, height = image.size
        region = image.crop((int(width * .46), int(height * .33), int(width * .55), int(height * .60)))
        pixels = region.get_flattened_data() if hasattr(region, 'get_flattened_data') else region.getdata()
        count = sum(1 for red, green, blue in pixels
                    if red > 160 and green > 100 and blue < 130 and red - green > 25 and green - blue > 30)
        results.append({'file': name, 'gold_pixels': count, 'width': width, 'height': height})

passed = all(item['gold_pixels'] == 0 for item in results[:-1]) and results[-1]['gold_pixels'] > 100
report = {
    'passed': passed,
    'note': '고정 카메라의 PC 영역에서 실루엣 금색을 검사하는 보조 검사다. 모든 종류의 외곽선 흔들림을 판정하지 않는다.',
    'results': results,
}
(root / 'pixel-verification.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
print('SILHOUETTE_PIXELS_OK' if passed else 'SILHOUETTE_PIXELS_FAILED')
if not passed:
    raise SystemExit(1)
