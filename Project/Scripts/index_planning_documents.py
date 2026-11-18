"""기획 사본의 원본 경로·해시·검색 색인과 그림 검토용 축소판을 만든다."""
from pathlib import Path
from urllib.parse import quote
import hashlib
import json
from PIL import Image, ImageDraw

root = Path("Docs/Planning")
documents = json.loads((root / "documents.json").read_text(encoding="utf-8"))
inventory = json.loads((root / "inventory.json").read_text(encoding="utf-8"))
metadata = {item["relative_path"].replace("\\", "/"): item for item in inventory}
lines = [
    "# 기획 문서 색인", "", "검토일: 2026-10-08",
    "원본 루트: `\\\\artcenter\\art_data\\9_DG\\문서모음`", "",
    "현행 문서 16개의 추출 텍스트를 검토하고, 과거 시놉시스 1개는 연대표와 주요 변경을 비교했다. 문단/표 번호는 추출 과정의 번호이며 원문 페이지 번호가 아니다. 그림 검토는 선별 범위다.", "",
    "| 문서 | 검색용 텍스트 | 원본 수정일 | 취급 |", "|---|---|---|---|",
]
for item in documents:
    path = item["path"].replace("\\", "/")
    local = root / "Sources" / path
    assert hashlib.sha256(local.read_bytes()).hexdigest() == item["sha256"]
    status = "과거 자료·연대표/버전 비교" if "/old/" in path else "현행 참고 후보·본문 검토"
    date = metadata[path]["modified"][:10]
    text_path = item["extracted"].replace("\\", "/")
    lines.append(f"| [{path}]({quote('Sources/' + path)}) | [열기]({quote(text_path)}) | {date} | {status} |")
    item["original_path"] = "\\\\artcenter\\art_data\\9_DG\\문서모음\\" + path.replace("/", "\\")
    item["original_modified"] = metadata[path]["modified"]
    item["review_date"] = "2026-10-08"
    item["review_scope"] = status
lines += ["", "## 참고 자료 범위", "",
    "전체 파일 목록은 `inventory.json`, 17개 사본의 무결성과 원본 위치는 `documents.json`에서 확인한다. 다른 이미지·영상은 목록만 수집했으며 전체 내용을 학습했다고 간주하지 않는다. Word 잠금 파일은 문서 사본에서 제외했다.", "",
    "문서 안에 인용된 외부 설정 자료(지리/던전, 국가, 이동 동선 v2 등)는 이 17개 문서 목록과 일치하지 않을 수 있다. 존재·내용을 확인하지 않은 인용 자료를 읽은 것으로 간주하지 않는다.", "",
    "## 선별 그림 확인", "",
    "PDF는 시작 전 메모와 밸런스 1페이지를 직접 렌더링해 확인했다. PPT와 Word 내부 그림은 검토용 축소판을 별도로 생성했다. 축소판 확인은 작은 글자·좌표·세부 수치 판독을 대신하지 않으며 해당 기능 구현 때 원문을 확인한다.", ""]
(root / "DOCUMENT_INDEX.md").write_text("\n".join(lines), encoding="utf-8")
(root / "documents.json").write_text(json.dumps(documents, ensure_ascii=False, indent=2), encoding="utf-8")

for name in ["달빛조각사_오리진_컨셉제안서", "메인스토리_시놉시스_v2", "달빛조각사_오리진_월드맵_챕터구성_기획서", "조각상_시스템_문서_v3", "길드콘텐츠_오대결계전_기획서"]:
    pictures = list((root / "Embedded" / name).glob("*"))
    pictures.sort(key=lambda path: (int(''.join(filter(str.isdigit, path.stem)) or '0'), path.name))
    columns, width, height = 4, 360, 260
    rows = (len(pictures) + columns - 1) // columns
    if not rows:
        continue
    sheet = Image.new("RGB", (columns * width, rows * height), "#dddddd")
    draw = ImageDraw.Draw(sheet)
    for number, path in enumerate(pictures):
        try:
            with Image.open(path) as picture:
                preview = picture.convert("RGB")
                preview.thumbnail((width - 12, height - 28))
            x, y = (number % columns) * width, (number // columns) * height
            sheet.paste(preview, (x + (width - preview.width) // 2, y + 24))
            draw.text((x + 6, y + 4), path.name, fill="black")
        except (OSError, ValueError):
            continue
    sheet.save(root / "Embedded" / (name + "_검토.jpg"))
print("문서 17개 해시 검증 및 색인 생성 완료")
