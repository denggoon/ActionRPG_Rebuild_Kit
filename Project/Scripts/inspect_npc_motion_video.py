"""사용자가 첨부한 재생 영상에서 비교용 프레임을 추출한다."""
import bpy,json
from pathlib import Path
root=Path('D:/Portfolio/UnrealProjects/MMO')
source=Path('C:/Users/jwchung/Videos/Captures/MMO (64-bit Development PCD3D_SM6)  2026-10-17 02-04-09.mp4')
scene=bpy.context.scene
editor=scene.sequence_editor_create()
strip=editor.strips.new_movie('참고 영상',str(source),channel=1,frame_start=1)
scene.render.resolution_x=1280;scene.render.resolution_y=720;scene.render.resolution_percentage=100
scene.render.image_settings.file_format='PNG'
out=root/'Saved/NpcMotionVideo';out.mkdir(exist_ok=True)
frames=[int(1+(strip.frame_final_duration-1)*i/7) for i in range(8)]
(out/'metadata.json').write_text(json.dumps({'frames':strip.frame_final_duration,'source_fps':strip.fps,'samples':frames},indent=2),encoding='utf-8')
for frame in frames:
    scene.frame_set(frame);scene.render.filepath=str(out/f'frame-{frame:05d}.png');bpy.ops.render.render(write_still=True)
