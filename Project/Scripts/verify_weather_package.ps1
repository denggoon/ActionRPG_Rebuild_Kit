# 패키지의 날씨 화면·파일 호환·지붕 깊이를 확인한다.
param([string] $PackageDirectory = 'D:/Portfolio/UnrealProjects/MMO/Saved/WeatherPackage/Windows')
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$executable = Join-Path $PackageDirectory 'MMO/Binaries/Win64/MMO.exe'
$directory = Join-Path $PackageDirectory 'MMO/Saved/WeatherVerification'
$log = Join-Path $projectRoot 'Saved/WeatherPackageRuntime.log'
$started = [DateTime]::UtcNow
$weatherProcess = Start-Process -FilePath $executable -ArgumentList ('-VerifyWeather -windowed -ResX=1600 -ResY=900 -unattended -abslog="' + $log + '"') -WindowStyle Hidden -PassThru
while (-not $weatherProcess.WaitForExit(1000))
{
    if ([DateTime]::UtcNow - $started -gt [TimeSpan]::FromMinutes(3))
    {
        Stop-Process -Id $weatherProcess.Id
        throw '날씨 검증 시간 초과'
    }
}
if ($weatherProcess.ExitCode -ne 0)
{
    throw ('날씨 검증 실행 실패: ' + $weatherProcess.ExitCode)
}
$report = Join-Path $projectRoot 'Docs/Environment/Weather/Verification'
New-Item -ItemType Directory -Path $report -Force | Out-Null
foreach ($name in @('settings.json','runtime.json','motion.json'))
{
    $file = Get-Item -LiteralPath (Join-Path $directory $name)
    if ($file.LastWriteTimeUtc -lt $started -or !(Get-Content -LiteralPath $file.FullName -Raw | ConvertFrom-Json).passed)
    {
        throw ('날씨 검증 결과 실패: ' + $name)
    }
    Copy-Item -LiteralPath $file.FullName -Destination $report -Force
}
foreach ($name in @('WeatherPanel.png','Rain.png','Snow.png','WeatherPortrait.png','Clear.png','roof-depth.txt','rain-state.txt','snow-state.txt'))
{
    $file = Get-Item -LiteralPath (Join-Path $directory $name)
    if ($file.LastWriteTimeUtc -lt $started)
    {
        throw ('새 검증 자료가 없습니다: ' + $name)
    }
    Copy-Item -LiteralPath $file.FullName -Destination $report -Force
}
if (Select-String -LiteralPath $log -Pattern 'Fatal error:|Assertion failed:|Ensure condition failed:|Failed to compile Material' -Quiet)
{
    throw '날씨 검증 중 엔진 또는 날씨 셰이더 오류'
}
[pscustomobject]@{
    passed=$true
    date=(Get-Date).ToString('s')
    executable_sha256=(Get-FileHash -LiteralPath $executable).Hash
    checks=(Get-Content (Join-Path $report 'settings.json') -Raw | ConvertFrom-Json).checks.Count
    captures=5
    roof_depth_checked=$true
    motion_checks=(Get-Content (Join-Path $report 'motion.json') -Raw | ConvertFrom-Json).checks.Count
} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $report 'execution.json') -Encoding utf8
Write-Output '날씨 패키지 검증 통과'
