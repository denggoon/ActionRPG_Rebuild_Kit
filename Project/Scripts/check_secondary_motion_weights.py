"""수정 영역의 가중치 합과 인체 가중치 잔존을 검사한다."""
import bpy
import json

mesh = bpy.data.objects["Seoyoon_SecondaryMotion"]
hair = {575864, 273920}
robe = {26536, 2256, 974656, 470136, 313720, 915088, 799888, 804064, 53816, 766120, 462184}
labels = mesh.data.attributes["SecondaryRegion"]
errors = []
maximum = 0
tested = 0
for vertex in mesh.data.vertices:
    region = labels.data[vertex.index].value
    adjusted = mesh.data.attributes.get("SecondaryAdjusted")
    if region not in hair and region not in robe and not (adjusted and adjusted.data[vertex.index].value >= 2):
        continue
    tested += 1
    total = sum(assignment.weight for assignment in vertex.groups)
    names = [mesh.vertex_groups[assignment.group].name for assignment in vertex.groups]
    hair_valid = all(name.startswith("Hair_") or name == "Head" for name in names)
    robe_valid = all(name.startswith("Robe_") or name == "Hips" for name in names)
    root_blend = vertex.co.z > 1.19 and all(name in mesh.parent.data.bones for name in names)
    valid = hair_valid or robe_valid or root_blend
    if abs(total - 1.0) > 0.0001 or not valid:
        if len(errors) < 10:
            errors.append({"vertex": vertex.index, "sum": total, "groups": names})
    maximum = max(maximum, len(names))
print(json.dumps({"tested": tested, "max_influences": maximum, "errors": errors}))
