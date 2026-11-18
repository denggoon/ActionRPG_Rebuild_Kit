"""원본을 보존하면서 센티미터 골격을 GLTF 미터 단위로 정규화한다."""
import json
import struct
from pathlib import Path

root = Path(__file__).resolve().parents[1] / "Import/UnityTestLevel"
source = (root / "Seoyoon.glb").read_bytes()
length = struct.unpack_from("<I", source, 12)[0]
document = json.loads(source[20:20 + length])
binary = bytearray(source[28 + length:])
nodes = document["nodes"]
joints = set(document["skins"][0]["joints"])
for node in nodes:
    if node.get("scale") == [0.01, 0.01, 0.01] or (node.get("scale") and abs(node["scale"][0] - .01) < 1e-6):
        node["scale"] = [1, 1, 1]
for index in joints:
    if "translation" in nodes[index]:
        nodes[index]["translation"] = [v * .01 for v in nodes[index]["translation"]]

def scale_accessor(index, width, components):
    accessor = document["accessors"][index]
    assert accessor["componentType"] == 5126
    view = document["bufferViews"][accessor["bufferView"]]
    offset = view.get("byteOffset", 0) + accessor.get("byteOffset", 0)
    stride = view.get("byteStride", width * 4)
    for row in range(accessor["count"]):
        for component in components:
            position = offset + row * stride + component * 4
            value = struct.unpack_from("<f", binary, position)[0]
            struct.pack_into("<f", binary, position, value * .01)
    for key in ("min", "max"):
        if key in accessor:
            accessor[key] = [v * .01 if i in components else v for i, v in enumerate(accessor[key])]

scale_accessor(document["skins"][0]["inverseBindMatrices"], 16, [0,1,2,4,5,6,8,9,10,12,13,14])
scaled = set()
for animation in document.get("animations", []):
    for channel in animation["channels"]:
        if channel["target"]["path"] == "translation" and channel["target"]["node"] in joints:
            index = animation["samplers"][channel["sampler"]]["output"]
            if index not in scaled:
                scale_accessor(index, 3, [0,1,2])
                scaled.add(index)
encoded = json.dumps(document, separators=(",", ":")).encode()
encoded += b" " * (-len(encoded) % 4)
output = struct.pack("<III", 0x46546C67, 2, 28 + len(encoded) + len(binary))
output += struct.pack("<II", len(encoded), 0x4E4F534A) + encoded
output += struct.pack("<II", len(binary), 0x004E4942) + binary
(root / "Seoyoon_Normalized.glb").write_bytes(output)
print("골격 정규화 완료", len(joints), len(scaled))
