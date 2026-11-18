"""엔진 공식 로컬 Python 연결로 현재 프로젝트의 검증 스크립트를 실행한다."""
import json
import sys
import time
from pathlib import Path

sys.path.insert(0, "C:/Program Files/Epic Games/UE_5.8/Engine/Plugins/Experimental/PythonScriptPlugin/Content/Python")
import remote_execution

sys.stdout.reconfigure(encoding="utf-8")

session = remote_execution.RemoteExecution()
session.start()
try:
    for attempt in range(20):
        nodes = [node for node in session.remote_nodes if node.get("project_name") == "MMO"]
        if nodes:
            break
        time.sleep(0.25)
    if len(nodes) != 1:
        raise RuntimeError(f"MMO 에디터 연결이 하나여야 합니다: {session.remote_nodes}")
    session.open_command_connection(nodes[0]["node_id"])
    script = Path(sys.argv[1]).resolve()
    result = session.run_command(script.read_text(encoding="utf-8-sig"), raise_on_failure=False)
    result.pop("command", None)
    print(json.dumps(result, ensure_ascii=False, indent=2))
    if not result.get("success"):
        raise SystemExit(1)
finally:
    session.stop()
