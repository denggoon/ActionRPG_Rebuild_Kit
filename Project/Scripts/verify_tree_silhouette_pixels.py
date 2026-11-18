"""켜짐·꺼짐 실제 화면에서 새로 나타난 금색 픽셀을 비교한다."""
import json
from pathlib import Path
from PIL import Image
root=Path(__file__).resolve().parents[1]/'Docs/CameraOcclusion/TreeVerification'
rows=[]
for index in range(6):
    with Image.open(root/f'On-{index}.png') as source:
        on=source.convert('RGB')
    with Image.open(root/f'Off-{index}.png') as source:
        off=source.convert('RGB')
    assert on.size==off.size
    left=on.get_flattened_data() if hasattr(on,'get_flattened_data') else on.getdata()
    right=off.get_flattened_data() if hasattr(off,'get_flattened_data') else off.getdata()
    count=sum(1 for (r,g,b),(rr,gg,bb) in zip(left,right)
              if r>140 and g>90 and r-g>15 and g-b>20 and r-rr>30 and g-gg>15)
    rows.append({'case':index,'new_gold_pixels':count})
passed=all(row['new_gold_pixels']>50 for row in rows[:4]) and all(row['new_gold_pixels']<=20 for row in rows[4:])
(root/'pixels.json').write_text(json.dumps({'passed':passed,'results':rows,'note':'복제한 실제 나무 자원의 고정 카메라 비교다. 금색 픽셀 차이는 보조 검사이며 모든 화면의 점멸·성능을 보장하지 않는다.'},ensure_ascii=False,indent=2),encoding='utf-8')
print('TREE_PIXELS',passed,rows)
raise SystemExit(0 if passed else 1)
