"""로컬 Blender MCP 연결을 준비한다."""
import bpy
import blender_mcp

bpy.ops.preferences.addon_enable(module="blender_mcp")
bpy.context.preferences.addons["blender_mcp"].preferences.telemetry_consent = False
bpy.context.scene.blendermcp_auto_start_server = True
bpy.context.scene.blendermcp_port = 9876
server = blender_mcp.BlenderMCPServer(host="127.0.0.1", port=9876)
bpy.types.blendermcp_server = server
server.start()
bpy.context.scene.blendermcp_server_running = server.running
bpy.ops.wm.save_userpref()
print("로컬 Blender MCP 연결 준비 완료", flush=True)
