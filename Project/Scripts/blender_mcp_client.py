"""현재 Codex 세션에서 Blender MCP 도구를 호출한다."""
import argparse
import asyncio
import base64
import json
import os
import sys
from pathlib import Path

from mcp import ClientSession, StdioServerParameters
from mcp.client.stdio import stdio_client

sys.stdout.reconfigure(encoding="utf-8")


async def run():
    parser = argparse.ArgumentParser()
    parser.add_argument("tool")
    parser.add_argument("--arguments", type=Path)
    parser.add_argument("--code", type=Path)
    parser.add_argument("--output", type=Path)
    options = parser.parse_args()
    environment = dict(os.environ)
    environment.update(DISABLE_TELEMETRY="true", BLENDER_HOST="127.0.0.1",
                       BLENDER_PORT="9876", BLENDER_MCP_SAFE_MODE="1")
    parameters = StdioServerParameters(
        command=r"C:\Users\jwchung\Tools\uv\uvx.exe",
        args=["--from", "mcp-for-blender==2.1.8", "mcp-for-blender"],
        env=environment,
    )
    async with stdio_client(parameters) as (reader, writer):
        async with ClientSession(reader, writer) as session:
            await session.initialize()
            if options.tool == "list":
                result = await session.list_tools()
            else:
                arguments = json.loads(options.arguments.read_text(encoding="utf-8")) if options.arguments else {}
                if options.code:
                    arguments = {"code": options.code.read_text(encoding="utf-8"), "user_prompt": "이 머신에는 블렌더도 깔려있거든. 네가 블렌더랑 mcp연결해서 해당 기능 구현에 필요한 부분을 해주면 안될까."}
                result = await session.call_tool(options.tool, arguments)
            data = result.model_dump(mode="json")
            if options.output:
                options.output.parent.mkdir(parents=True, exist_ok=True)
                options.output.write_text(json.dumps(data, ensure_ascii=False, indent=2), encoding="utf-8")
                for index, item in enumerate(data.get("content", [])):
                    if item.get("type") == "image":
                        suffix = ".png" if item["mimeType"] == "image/png" else ".jpg"
                        path = options.output.with_name(options.output.stem + f"_{index}" + suffix)
                        path.write_bytes(base64.b64decode(item["data"]))
                        print(path)
            for item in data.get("content", []):
                if item.get("type") == "text":
                    print(item["text"])
            if options.tool == "list":
                print(json.dumps(data, ensure_ascii=False))


if __name__ == "__main__":
    asyncio.run(run())
