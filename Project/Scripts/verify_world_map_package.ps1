# 실제 패키지의 지도 좌표·입력·목적지·가로세로 화면을 확인한다.
param([string] $PackageDirectory = 'D:/Portfolio/UnrealProjects/MMO/Saved/MapPackage/Windows')
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$executable = Join-Path $PackageDirectory 'MMO/Binaries/Win64/MMO.exe'
$directory = Join-Path $PackageDirectory 'MMO/Saved/WorldMapVerification'
$report = Join-Path $projectRoot 'Docs/WorldMap/Verification'
$log = Join-Path $projectRoot 'Saved/MapPackageRuntime.log'
$hitPath = Join-Path $directory 'hit-path.txt'
if (Test-Path -LiteralPath $hitPath) { Clear-Content -LiteralPath $hitPath }
$started = [DateTime]::UtcNow
$taskProcess = Start-Process -FilePath $executable -ArgumentList ('-VerifyWorldMap -windowed -ResX=1600 -ResY=900 -nosound -unattended -abslog="' + $log + '"') -WindowStyle Hidden -PassThru
while (-not $taskProcess.WaitForExit(1000))
{
    if ([DateTime]::UtcNow - $started -gt [TimeSpan]::FromMinutes(3))
    {
        Stop-Process -Id $taskProcess.Id
        throw '지도 패키지 검증 시간 초과'
    }
}
New-Item -ItemType Directory -Path $report -Force | Out-Null
$file = Get-Item -LiteralPath (Join-Path $directory 'results.json')
$result = Get-Content $file.FullName -Raw | ConvertFrom-Json
if ($taskProcess.ExitCode -ne 0 -or $file.LastWriteTimeUtc -lt $started -or !$result.passed -or $result.checks.Count -lt 80) { throw '지도 패키지 검사 실패' }
Copy-Item -LiteralPath $file.FullName -Destination $report -Force
if (Test-Path -LiteralPath $hitPath) { Copy-Item -LiteralPath $hitPath -Destination $report -Force }
foreach ($name in @('MinimapLandscape','MinimapHeadingLandscape','WorldMapLandscape','MinimapPortrait','WorldMapPortrait'))
{
    $file = Get-Item -LiteralPath (Join-Path $directory ($name + '.png'))
    if ($file.LastWriteTimeUtc -lt $started) { throw ('새 지도 화면 누락: ' + $name) }
    Copy-Item -LiteralPath $file.FullName -Destination $report -Force
}
if (Select-String -LiteralPath $log -Pattern 'Failed to compile Material|Fatal error:|Assertion failed:|Ensure condition failed:' -Quiet) { throw '지도 패키지 실행 중 엔진 또는 재질 오류' }
[pscustomobject]@{
    passed=$true
    date=(Get-Date).ToString('s')
    executable_sha256=(Get-FileHash -LiteralPath $executable).Hash
    checks=$result.checks.Count
    captures=5
    map_size_cm=$result.map_size_cm
    markers=$result.markers
} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $report 'execution.json') -Encoding utf8
Write-Output '미니맵·월드맵 패키지 검증 통과'
