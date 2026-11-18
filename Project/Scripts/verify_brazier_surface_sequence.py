"""같은 시점의 테두리·몸통·다리·받침을 연속 화면으로 비교한다."""
import json
from pathlib import Path
import numpy as np
from PIL import Image

root=Path(__file__).resolve().parents[1]
directory=root/'Docs/Environment/NightFixtures/BrazierVerification'
regions={'테두리':(.46875,.30382,.53711,.32899),
         '몸통':(.41992,.56771,.58105,.625),
         '다리':(.58105,.61632,.60059,.69444),
         '받침':(.44434,.74913,.55176,.79427)}
rows=[]
passed=True
for brazier in range(2):
    for style in range(4):
        images=[Image.open(path).convert('RGB') for path in sorted(directory.glob(f'Brazier{brazier}_Mode{style}_*.png'))]
        assert len(images)==24
        stack=np.stack([np.asarray(image,dtype=np.float32) for image in images])
        height,width=stack.shape[1:3]
        for name,rect in regions.items():
            x0,y0,x1,y1=[int(value*size) for value,size in zip(rect,(width,height,width,height))]
            delta=np.abs(np.diff(stack[:,y0:y1,x0:x1],axis=0))
            mean=float(delta.mean(axis=(1,2,3)).max())
            fraction=float((delta.max(axis=-1)>12).mean(axis=(1,2)).max())
            okay=mean<1 and fraction<.01
            passed &= okay
            rows.append({'brazier':brazier,'style':style,'region':name,'max_step_mean_delta':mean,'max_step_fraction_over_12':fraction,'passed':okay})
        if style==0:
            small=[image.resize((1024,576),Image.Resampling.LANCZOS) for image in images]
            palette=small[0].quantize(colors=256,dither=Image.Dither.NONE)
            indexed=[image.quantize(palette=palette,dither=Image.Dither.NONE) for image in small]
            indexed[0].save(directory/f'Brazier{brazier}_After.gif',save_all=True,append_images=indexed[1:],duration=100,loop=0,optimize=False)
(directory/'surface_checks.json').write_text(json.dumps({'passed':passed,'frames_per_view':24,'interval_seconds_minimum':.1,'regions':regions,'checks':rows},ensure_ascii=False,indent=2),encoding='utf-8')
print(json.dumps({'passed':passed,'checks':len(rows),'max_mean':max(row['max_step_mean_delta'] for row in rows)},ensure_ascii=False))
assert passed,'화로 표면 연속 화면 검사 실패: surface_checks.json을 확인한다.'
