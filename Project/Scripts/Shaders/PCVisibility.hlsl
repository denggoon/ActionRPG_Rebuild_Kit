float pc = abs(Stencil.r - 240.0) < 0.5 ? 1.0 : 0.0;
if (pc < 0.5 || Strength <= 0.0) return Source.rgb;

float2 viewportUV = GetViewportUV(Parameters);
float2 stencilUV = GetDefaultSceneTextureUV(Parameters, PPI_CustomStencil);
float2 stencilTexel = GetSceneTextureBufferSize(PPI_CustomStencil).zw;
// Custom Depth는 지터가 꺼져 있으므로 일반 깊이를 같은 화면 위치로 맞춘다.
float2 depthUV = ViewportUVToSceneTextureUV(viewportUV + View.TemporalAAJitter.xy * float2(0.5, -0.5), PPI_SceneDepth);
float2 depthTexel = GetSceneTextureBufferSize(PPI_SceneDepth).zw;
float farthestDepth = 0.0;
[unroll]
for (int y = -1; y <= 1; ++y)
{
    [unroll]
    for (int x = -1; x <= 1; ++x)
    {
        float2 offset = float2(x, y);
        float stencil = SceneTextureLookup(ClampSceneTextureUV(stencilUV + offset * stencilTexel, PPI_CustomStencil), PPI_CustomStencil, false).r;
        // 대각선까지 확인해 얇은 머리카락과 의상 가장자리의 잘못된 비교를 제외한다.
        if (abs(stencil - 240.0) >= 0.5) return Source.rgb;
        float sceneDepth = SceneTextureLookup(ClampSceneTextureUV(depthUV + offset * depthTexel, PPI_SceneDepth), PPI_SceneDepth, false).r;
        farthestDepth = max(farthestDepth, sceneDepth);
    }
}
// 주변 깊이까지 PC보다 앞에 있을 때만 구조물에 가려진 픽셀로 인정한다.
float tolerance = max(3.0, CustomDepth.r * 0.002);
float occluded = smoothstep(tolerance, tolerance + 5.0, CustomDepth.r - farthestDepth);
return lerp(Source.rgb, float3(0.95, 0.72, 0.28), occluded * saturate(Strength));
