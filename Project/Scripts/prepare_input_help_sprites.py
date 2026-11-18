"""생성한 아틀라스에서 UI용 원본 조각을 추출한다. 그림의 형태나 색은 바꾸지 않는다."""
from pathlib import Path

from PIL import Image

root = Path(__file__).resolve().parents[1] / 'SourceArt/UI/InputHelp'
atlas = Image.open(root / 'KeycapAtlas.png')
names = ['KeyNeutral', 'KeyGold', 'KeyTeal', 'KeyBlue', 'KeyPurple', 'TabSelected']
boxes = [(39, 296, 517, 472), (533, 296, 1004, 472), (1018, 296, 1500, 472),
         (39, 497, 517, 673), (533, 497, 1004, 673), (1018, 497, 1500, 673)]
for name, box in zip(names, boxes):
    atlas.crop(box).save(root / (name + '.png'))
