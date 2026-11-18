"""첨부 영상에서 원본 해상도 프레임을 추출한다."""
import bpy
import json
from pathlib import Path

source = 'C:/Users/jwchung/AppData/Local/Packages/Microsoft.ScreenSketch_8wekyb3d8bbwe/TempState/Recordings/20261020-0235-21.0567880.mp4'
out = Path('D:/Portfolio/UnrealProjects/MMO/Saved/BrazierReview')
out.mkdir(parents=True,exist_ok=True)
scene = bpy.context.scene
sequence = scene.sequence_editor_create()
strip = sequence.strips.new_movie('사용자 영상',source,channel=1,frame_start=1)
scene.render.resolution_x = strip.elements[0].orig_width
scene.render.resolution_y = strip.elements[0].orig_height
scene.render.resolution_percentage = 100
scene.render.use_sequencer = True
scene.view_settings.view_transform = 'Standard'
scene.render.image_settings.file_format = 'PNG'
for frame in [1,10,20,30,45,60]:
    if frame>strip.frame_duration:
        continue
    scene.frame_set(frame)
    scene.render.filepath = str(out/f'User_{frame:03}.png')
    bpy.ops.render.render(write_still=True)
(out/'video.json').write_text(json.dumps({'width':scene.render.resolution_x,'height':scene.render.resolution_y,'frames':strip.frame_duration},indent=2))
