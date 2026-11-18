# 실제 물 위 동작과 강수 반응, 설정 파일 및 패널을 확인한다.
param([string] $PackageDirectory = 'D:/Portfolio/UnrealProjects/MMO/Saved/WeatherPackage/Windows', [int] $MaxFPS = 0, [switch] $Run)
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$executable = Join-Path $PackageDirectory 'MMO/Binaries/Win64/MMO.exe'
$directory = Join-Path $PackageDirectory 'MMO/Saved/WaterVerification'
$report = Join-Path $projectRoot 'Docs/WaterInteraction/Verification'
if ($MaxFPS -gt 0) { $report = Join-Path $projectRoot ('Docs/WaterInteraction/FootContact/Verification' + $MaxFPS) }
if ($Run) { $report = Join-Path $projectRoot 'Docs/WaterInteraction/FootContact/VerificationRun' }
$log = Join-Path $projectRoot 'Saved/WaterPackageRuntime.log'
$started = [DateTime]::UtcNow
$arguments = '-VerifyWaterInteraction -windowed -ResX=1600 -ResY=900 -nosound -unattended -abslog="' + $log + '"'
if ($MaxFPS -gt 0) { $arguments += ' -ExecCmds="t.MaxFPS ' + $MaxFPS + '"' }
if ($Run) { $arguments += ' -VerifyWaterRun' }
$taskProcess = Start-Process -FilePath $executable -ArgumentList $arguments -WindowStyle Hidden -PassThru
while (-not $taskProcess.WaitForExit(1000))
{
    if ([DateTime]::UtcNow - $started -gt [TimeSpan]::FromMinutes(3))
    {
        Stop-Process -Id $taskProcess.Id
        throw '수면 반응 검증 시간 초과'
    }
}
if ($taskProcess.ExitCode -ne 0) { throw '수면 반응 검증 실행 실패' }
New-Item -ItemType Directory -Path $report -Force | Out-Null
foreach ($name in @('surface.json','runtime.json'))
{
    $file = Get-Item -LiteralPath (Join-Path $directory $name)
    if ($file.LastWriteTimeUtc -lt $started -or !(Get-Content $file.FullName -Raw | ConvertFrom-Json).passed) { throw ('수면 검증 결과 실패: ' + $name) }
    Copy-Item -LiteralPath $file.FullName -Destination $report -Force
}
foreach ($name in @('RainWater','SnowWater','WalkingWater','JumpWater','LandingWater','DodgeWater','AttackWater','WaterSettings'))
{
    $file = Get-Item -LiteralPath (Join-Path $directory ($name + '.png'))
    if ($file.LastWriteTimeUtc -lt $started) { throw ('새 수면 예시 화면 누락: ' + $name) }
    Copy-Item -LiteralPath $file.FullName -Destination $report -Force
}
if (Select-String -LiteralPath $log -Pattern 'Failed to compile Material|Fatal error:|Assertion failed:|Ensure condition failed:|Missing cached shadermap' -Quiet) { throw '수면 검증 중 재질 또는 엔진 오류' }
$surface = Get-Content (Join-Path $report 'surface.json') -Raw | ConvertFrom-Json
$runtime = Get-Content (Join-Path $report 'runtime.json') -Raw | ConvertFrom-Json
[pscustomobject]@{
    passed=$true
    date=(Get-Date).ToString('s')
    executable_sha256=(Get-FileHash -LiteralPath $executable).Hash
    surface_checks=$surface.checks.Count
    runtime_checks=$runtime.checks.Count
    captures=8
    emissions=$runtime.emissions
    max_fps=$MaxFPS
    running=[bool]$Run
    foot_contacts=$runtime.foot_contacts
} | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $report 'execution.json') -Encoding utf8
Write-Output '수면 반응·동작·설정 패키지 검증 통과'
