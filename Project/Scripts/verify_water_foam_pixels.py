"""같은 노을 시점의 수면 비교 화면에서 거품 색 변화가 실제 렌더링됐는지 확인한다."""
import json
from pathlib import Path
import numpy as np
from PIL import Image
folder=Path(__file__).resolve().parents[1]/'Docs/WaterInteraction/ColorControls/Verification'
images=[np.array(Image.open(folder/(name+'.png')).convert('RGB')).astype(float) for name in ['Original','Neutral','Blue']]
original,neutral,blue=images
mask=(np.max(abs(original-neutral),axis=2)>45)&(np.min(neutral,axis=2)>150)
count=int(mask.sum())
means=[image[mask].mean(axis=0).tolist() if count else [0,0,0] for image in images]
a,b,c=means
passed=count>1000 and max(b)-min(b)<(max(a)-min(a))*.5 and c[2]>c[0]+20
result={'passed':bool(passed),'changed_shore_pixels':count,'original_rgb_mean':a,'neutral_rgb_mean':b,'blue_rgb_mean':c,'note':'같은 시각·카메라에서 조명 영향과 반사를 1에서 0으로 바꾼 비교다. 화면 전체 카툰 색 보정은 흰색으로 고정했다.'}
(folder/'pixels.json').write_text(json.dumps(result,ensure_ascii=False,indent=2),encoding='utf-8')
assert passed,result
print('수면 색상 화면 비교 통과',count)
