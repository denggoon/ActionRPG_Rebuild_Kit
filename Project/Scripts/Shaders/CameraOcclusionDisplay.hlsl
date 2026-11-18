// 원근과 직교 모두 화면에서 PC를 가리는 시선의 주변만 잘라낸다.
float ModeId = fmod(Mode, 4.0);
float Amount = saturate(Fade * Supported * (Mode >= 4.0 ? InstanceAmount : 1.0));
if (Amount <= 0.0)
{
    return 1.0;
}
if (ModeId < 0.5)
{
    return TemporalMask;
}

float3 Focus = float3(FocusX, FocusY, FocusZ);
float3 Axis = Focus - Camera;
float DistanceToRay;
if (IsOrthoProjection(ResolvedView))
{
    float3 Delta = World - Focus;
    DistanceToRay = length(Delta - dot(Delta, ResolvedView.ViewForward) * ResolvedView.ViewForward);
}
else
{
    float Along = saturate(dot(World - Camera, Axis) / max(dot(Axis, Axis), 1.0));
    DistanceToRay = length(World - (Camera + Along * Axis));
}

if (ModeId > 1.5)
{
    return step(Radius * Amount, DistanceToRay);
}

float Region = 1.0 - smoothstep(Radius * 0.75, Radius, DistanceToRay);
float Coverage = 1.0 - Amount * Region * (1.0 - saturate(MinimumOpacity));
// 프레임 번호를 사용하지 않는 4×4 점무늬다.
uint2 Cell = uint2(floor(Parameters.SvPosition.xy)) & 3;
uint2 Low = Cell & 1;
uint2 High = Cell >> 1;
uint Index = 4 * (2 * (Low.x ^ Low.y) + Low.y) + 2 * (High.x ^ High.y) + High.y;
return step((float(Index) + 0.5) / 16.0, Coverage);
