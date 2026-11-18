# 같은 카메라에서 촬영한 낮·밤 화면의 밝기와 색감 차이를 검사한다.
param([string] $Directory = '')
$ErrorActionPreference = 'Stop'
if ([string]::IsNullOrWhiteSpace($Directory))
{
    $Directory = Join-Path (Split-Path -Parent $PSScriptRoot) 'Docs/Environment/Verification'
}
Add-Type -AssemblyName System.Drawing
function Get-SceneMean([string] $Path)
{
    $image = [System.Drawing.Bitmap]::new($Path)
    try
    {
        $red = 0.0
        $green = 0.0
        $blue = 0.0
        $count = 0
        for ($y = [int]($image.Height * 0.25); $y -lt $image.Height * 0.65; $y += 8)
        {
            for ($x = [int]($image.Width * 0.32); $x -lt $image.Width * 0.73; $x += 8)
            {
                $pixel = $image.GetPixel($x, $y)
                $red += $pixel.R
                $green += $pixel.G
                $blue += $pixel.B
                ++$count
            }
        }
        return [pscustomobject]@{
            r = $red / $count
            g = $green / $count
            b = $blue / $count
            luminance = ($red * 0.2126 + $green * 0.7152 + $blue * 0.0722) / $count
        }
    }
    finally
    {
        $image.Dispose()
    }
}
$results = @()
foreach ($style in 0..3)
{
    $day = Get-SceneMean (Join-Path $Directory ('Style' + $style + '_Time3.png'))
    $night = Get-SceneMean (Join-Path $Directory ('Style' + $style + '_Time5.png'))
    $dawn = Get-SceneMean (Join-Path $Directory ('Style' + $style + '_Time1.png'))
    $dusk = Get-SceneMean (Join-Path $Directory ('Style' + $style + '_Time4.png'))
    $ratio = $night.luminance / $day.luminance
    $warmTransitions = ($dawn.r / $dawn.b) -gt ($night.r / $night.b) * 1.2 -and ($dusk.r / $dusk.b) -gt ($night.r / $night.b) * 1.5 -and $dawn.luminance -gt $night.luminance -and $dusk.luminance -gt $night.luminance
    $passed = $ratio -lt 0.8 -and $night.luminance -gt 12 -and ($night.b / $night.r) -gt ($day.b / $day.r) * 1.1 -and $warmTransitions
    $results += [pscustomobject]@{ style = $style; passed = $passed; day = $day; night = $night; dawn = $dawn; dusk = $dusk; warm_transitions = $warmTransitions; brightness_ratio = $ratio }
}
$allPassed = @($results | Where-Object { -not $_.passed }).Count -eq 0
[pscustomobject]@{ passed = $allPassed; results = $results } | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $Directory 'image_checks.json') -Encoding utf8
if (-not $allPassed)
{
    throw 'TOD 화면의 낮·밤·새벽·노을 표현 또는 최소 가독성 수치 검사 실패'
}
Write-Output '네 가지 그래픽 스타일의 낮·밤 대비와 새벽·노을의 따뜻한 색감 검사 통과'
