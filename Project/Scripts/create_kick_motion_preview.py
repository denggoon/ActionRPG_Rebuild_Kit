"""검증 실행에서 얻은 실제 게임 프레임을 모션 확인용 GIF로 묶는다."""
from pathlib import Path
from PIL import Image

root = Path(__file__).resolve().parents[1]
report = root / 'Docs/Combat/KickEffects/Verification'
# 이전 실행에서 남은 프레임을 섞지 않는다.
cutoff = (report / 'Kick.png').stat().st_mtime
sources = sorted(p for p in report.glob('Motion*.png') if p.stat().st_mtime >= cutoff)
assert len(sources) >= 20
frames = []
durations = []
for index, path in enumerate(sources):
    with Image.open(path) as source:
        width, height = source.size
        # 화면의 빈 바닥을 줄이고 검과 양발을 포함한다.
        image = source.crop((int(width * .07), 0, int(width * .62), int(height * .82)))
        image.thumbnail((800, 700), Image.Resampling.LANCZOS)
        frames.append(image.convert('RGB').quantize(colors=192))
    current = int(path.stem.removeprefix('Motion'))
    following = int(sources[index + 1].stem.removeprefix('Motion')) if index + 1 < len(sources) else current + 1
    durations.append(round((following - current) * 1000 / 30))
durations[-1] = 500
output = report.parent / 'kick-combo-actual.gif'
frames[0].save(output, save_all=True, append_images=frames[1:], duration=durations, loop=0, disposal=2)
print(f'실제 킥 모션 GIF: {len(frames)}프레임, {output}')
