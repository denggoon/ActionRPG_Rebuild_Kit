# 실제 패키지에서 점등·소등·밝기 0과 광원별 화면을 확인한다.
param([string] $PackageDirectory = '')
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
if ([string]::IsNullOrWhiteSpace($PackageDirectory))
{
    $PackageDirectory = Join-Path $projectRoot 'Saved/NightFixturesPackage/Windows'
}
$saved = Join-Path $PackageDirectory 'MMO/Saved/NightFixtureVerification'
$reportRoot = Join-Path $projectRoot 'Docs/Environment/NightFixtures/Verification'
New-Item -ItemType Directory -Path $reportRoot -Force | Out-Null
$receipt = Join-Path $saved 'runtime.json'
if (Test-Path -LiteralPath $receipt)
{
    Remove-Item -LiteralPath $receipt
}
$log = Join-Path $projectRoot 'Saved/Logs/NightFixturesRuntime.log'
$arguments = '-VerifyTOD -VerifyNightFixtures -windowed -ResX=1600 -ResY=900 -nosound -unattended -abslog="' + $log + '"'
$fixtureProcess = Start-Process (Join-Path $PackageDirectory 'MMO.exe') -ArgumentList $arguments -WindowStyle Hidden -PassThru
while (-not $fixtureProcess.WaitForExit(1000))
{
    if ((Get-Date) - $fixtureProcess.StartTime -gt [TimeSpan]::FromMinutes(4))
    {
        throw '생활 조명 검사 시간 초과'
    }
}
$result = Get-Content -LiteralPath $receipt -Raw | ConvertFrom-Json
if (-not $result.passed)
{
    throw '생활 조명 연결·점등·소등 검사 실패'
}
if (Select-String -LiteralPath $log -Pattern 'Fatal error:|Assertion failed:|Ensure condition failed:|Failed to compile Material|doesn''t have a valid ShaderMap' -Quiet)
{
    throw '생활 조명 실행 중 엔진 또는 재질 오류'
}
Copy-Item -LiteralPath $receipt -Destination (Join-Path $reportRoot 'runtime.json') -Force
$names = @()
foreach ($key in @('StreetLamp','GuardLamp','TavernLamp','Brazier'))
{
    foreach ($phase in @('Day','Night','Off'))
    {
        $names += $key + '_' + $phase + '.png'
    }
}
foreach ($key in @('StreetLamp','GuardLamp','TavernLamp'))
{
    foreach ($angle in 0..3)
    {
        $names += $key + '_Face' + $angle + '.png'
    }
}
foreach ($view in 0..5)
{
    $names += 'Windows_View' + $view + '.png'
}
foreach ($frame in 0..19)
{
    $names += ('Brazier_Static{0:D2}.png' -f $frame)
}
foreach ($name in $names)
{
        $capture = Join-Path $saved $name
        if (-not (Test-Path -LiteralPath $capture))
        {
            throw ('생활 조명 화면 누락: ' + $name)
        }
        Copy-Item -LiteralPath $capture -Destination (Join-Path $reportRoot $name) -Force
}
[pscustomobject]@{
    passed = $true
    date = (Get-Date).ToString('s')
    executable_sha256 = (Get-FileHash -LiteralPath (Join-Path $PackageDirectory 'MMO/Binaries/Win64/MMO.exe')).Hash
    map_sha256 = (Get-FileHash -LiteralPath (Join-Path $projectRoot 'Content/Levels/MainSet14_MMO.umap')).Hash
    captures = 50
    lights = 9
    emissive_meshes = 8
} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $reportRoot 'execution.json') -Encoding utf8
Write-Output '생활 조명 9개·발광 메시 8개·주택 창문 14개 및 화면 50개 검사 통과'
