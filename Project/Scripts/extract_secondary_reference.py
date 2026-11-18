"""사용자 참고 영상에서 동작 비교용 프레임을 추출한다."""
import subprocess
import sys
from pathlib import Path
import imageio_ffmpeg

source = Path(sys.argv[1]) if len(sys.argv) > 1 else Path('C:/Users/jwchung/Videos/Captures/리메멘토 - 하얀 그림자 [에픽 퀘스트 - 빛과 어둠의 윤무곡 - 4. 어둠의 자물쇠를 풀며 4] - YouTube - Chrome 2026-10-07 08-31-40.mp4')
output = Path(sys.argv[2]) if len(sys.argv) > 2 else Path('Docs/SecondaryMotion/Reference')
output.mkdir(parents=True, exist_ok=True)
subprocess.run([imageio_ffmpeg.get_ffmpeg_exe(), '-hide_banner', '-loglevel', 'error', '-i', str(source), '-vf', 'fps=1/3,scale=960:-2', '-frames:v', '12', '-y', str(output/'reference_%02d.jpg')], check=True)

