"""실제 패키지 연속 화면의 화로 표면 안정성과 등불 네 방향을 검사한다."""
import json
from pathlib import Path
import numpy as np
from PIL import Image

root = Path(__file__).resolve().parents[1]
directory = root/'Docs/Environment/NightFixtures/Verification'
frames = [Image.open(directory/f'Brazier_Static{i:02}.png').convert('RGB') for i in range(20)]
width, height = frames[0].size
# 불꽃·풀 대신 화로 앞쪽 철판의 무늬를 비교한다.
box = (int(width*.38),int(height*.78),int(width*.62),int(height*.87))
baseline = np.asarray(frames[0].crop(box),dtype=np.int16)
differences = []
for index, frame in enumerate(frames[1:],1):
    delta = np.abs(np.asarray(frame.crop(box),dtype=np.int16)-baseline)
    differences.append({'frame':index,'mean_channel_delta':float(delta.mean()),'changed_fraction':float(np.mean(delta.max(axis=2)>12))})
maximum = max(d['mean_channel_delta'] for d in differences)
changed = max(d['changed_fraction'] for d in differences)
assert maximum<5 and changed<.15, ('화로 철판의 화면 변화가 큽니다.',maximum,changed)
faces = []
for angle in range(4):
    image = np.asarray(Image.open(directory/f'StreetLamp_Face{angle}.png').convert('RGB'),dtype=np.float32)
    h,w = image.shape[:2]
    counts = []
    for left,right in [(.42,.50),(.50,.58)]:
        pane = image[int(h*.42):int(h*.62),int(w*left):int(w*right)]
        r,g,b = pane[...,0],pane[...,1],pane[...,2]
        counts.append(int(np.count_nonzero((r>120)&(r>g*1.1)&(g>b*1.15))))
    assert min(counts)>30, ('측면 유리의 발광 부족',angle,counts)
    faces.append({'view':angle,'left_warm_pixels':counts[0],'right_warm_pixels':counts[1]})
small = [frame.resize((960,540),Image.Resampling.LANCZOS) for frame in frames]
palette = small[0].quantize(colors=256,dither=Image.Dither.NONE)
indexed = [frame.quantize(palette=palette,dither=Image.Dither.NONE) for frame in small]
indexed[0].save(directory/'Brazier_Stability.gif',save_all=True,append_images=indexed[1:],duration=200,loop=0,optimize=False)
report = {'passed':True,'frames':20,'body_region_normalized':[.38,.78,.62,.87],'maximum_mean_channel_delta':maximum,'maximum_changed_fraction':changed,'differences':differences,'street_lamp_faces':faces}
(directory/'sequence_checks.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print(json.dumps({'passed':True,'maximum_mean_channel_delta':maximum,'maximum_changed_fraction':changed,'faces':faces},ensure_ascii=False))
