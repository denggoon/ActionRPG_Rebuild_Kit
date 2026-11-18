# 같은 카메라의 점등·소등 화면에서 따뜻한 발광 증가를 확인한다.
param([string] $Directory = '')
$ErrorActionPreference = 'Stop'
if ([string]::IsNullOrWhiteSpace($Directory))
{
    $Directory = Join-Path (Split-Path -Parent $PSScriptRoot) 'Docs/Environment/NightFixtures/Verification'
}
Add-Type -AssemblyName System.Drawing
$results = @()
foreach ($key in @('StreetLamp','GuardLamp','TavernLamp','Brazier'))
{
    $night = [System.Drawing.Bitmap]::new((Join-Path $Directory ($key + '_Night.png')))
    $off = [System.Drawing.Bitmap]::new((Join-Path $Directory ($key + '_Off.png')))
    try
    {
        $warmIncrease = 0
        $lightIncrease = 0
        for ($y = 0; $y -lt $night.Height; $y += 3)
        {
            for ($x = 0; $x -lt $night.Width; $x += 3)
            {
                $lit = $night.GetPixel($x,$y)
                $dark = $off.GetPixel($x,$y)
                if ($lit.R -gt 110 -and $lit.R -gt $lit.G * 1.1 -and $lit.G -gt $lit.B * 1.15 -and $lit.R -gt $dark.R + 35)
                {
                    ++$warmIncrease
                }
                if (($lit.R + $lit.G + $lit.B) -gt ($dark.R + $dark.G + $dark.B + 40))
                {
                    ++$lightIncrease
                }
            }
        }
        $passed = $warmIncrease -gt 50 -and $lightIncrease -gt 100
        $results += [pscustomobject]@{ fixture = $key; passed = $passed; warm_increase_samples = $warmIncrease; light_increase_samples = $lightIncrease }
        if (-not $passed)
        {
            throw ('따뜻한 발광 증가가 부족함: ' + $key)
        }
    }
    finally
    {
        $night.Dispose()
        $off.Dispose()
    }
}
[pscustomobject]@{ passed = $true; sample_step = 3; results = $results } | ConvertTo-Json -Depth 5 | Set-Content (Join-Path $Directory 'image_checks.json') -Encoding utf8
Write-Output '광원 4종의 따뜻한 발광 및 점등·소등 화면 차이 확인'
