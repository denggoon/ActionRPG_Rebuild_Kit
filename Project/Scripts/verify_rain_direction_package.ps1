# 비 방향 보정 패키지의 낙하 축과 실제 이동을 확인한다.
param([string] $PackageDirectory = 'D:/Portfolio/UnrealProjects/MMO/Saved/WeatherPackage/Windows')
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$executable = Join-Path $PackageDirectory 'MMO/Binaries/Win64/MMO.exe'
$directory = Join-Path $PackageDirectory 'MMO/Saved/WeatherVerification'
$report = Join-Path $projectRoot 'Docs/Environment/Weather/RainDirection/Verification'
$log = Join-Path $projectRoot 'Saved/RainDirectionPackageRuntime.log'
$started = [DateTime]::UtcNow
$taskProcess = Start-Process -FilePath $executable -ArgumentList ('-VerifyRainDirection -windowed -ResX=1600 -ResY=900 -nosound -unattended -abslog="' + $log + '"') -WindowStyle Hidden -PassThru
while (-not $taskProcess.WaitForExit(1000))
{
    if ([DateTime]::UtcNow - $started -gt [TimeSpan]::FromMinutes(3))
    {
        Stop-Process -Id $taskProcess.Id
        throw '비 방향 검증 시간 초과'
    }
}
if ($taskProcess.ExitCode -ne 0) { throw '비 방향 검증 실행 실패' }
New-Item -ItemType Directory -Path $report -Force | Out-Null
foreach ($name in @('motion.json','rain-movement.json','rain-direction.json'))
{
    $file = Get-Item -LiteralPath (Join-Path $directory $name)
    if ($file.LastWriteTimeUtc -lt $started -or !(Get-Content $file.FullName -Raw | ConvertFrom-Json).passed) { throw ('비 방향 검증 결과 실패: ' + $name) }
    Copy-Item -LiteralPath $file.FullName -Destination $report -Force
}
foreach ($step in 1..7)
{
    $file = Get-Item -LiteralPath (Join-Path $directory ('RainMotion{0:00}.png' -f $step))
    if ($file.LastWriteTimeUtc -lt $started) { throw '새 이동 검증 화면 누락' }
    Copy-Item -LiteralPath $file.FullName -Destination $report -Force
}
if (Select-String -LiteralPath $log -Pattern 'Failed to compile Material|Fatal error:|Assertion failed:|Ensure condition failed:' -Quiet) { throw '비 방향 검증 중 재질 또는 엔진 오류' }
$motion = Get-Content (Join-Path $report 'motion.json') -Raw | ConvertFrom-Json
$direction = Get-Content (Join-Path $report 'rain-direction.json') -Raw | ConvertFrom-Json
if ($direction.checks.Count -ne 64 -or $motion.checks.Count -ne 18) { throw '예상한 GPU 검사 수와 다릅니다.' }
[pscustomobject]@{
    passed=$true
    date=(Get-Date).ToString('s')
    executable_sha256=(Get-FileHash -LiteralPath $executable).Hash
    gpu_checks=$motion.checks.Count
    direction_checks=$direction.checks.Count
    max_angle_error_degrees=($direction.checks | Where-Object { $_.label -like '빗줄기 축*' } | Measure-Object error -Maximum).Maximum
    max_error_cm=($motion.checks | Measure-Object error_cm -Maximum).Maximum
    movement_stages=7
    captures=7
} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $report 'execution.json') -Encoding utf8
Write-Output '비 방향·GPU 좌표 패키지 검증 통과'


