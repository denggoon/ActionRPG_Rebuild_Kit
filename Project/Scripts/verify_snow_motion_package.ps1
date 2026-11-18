# 눈 이동 보정 패키지의 실제 이동과 GPU 좌표를 확인한다.
param([string] $PackageDirectory = 'D:/Portfolio/UnrealProjects/MMO/Saved/WeatherPackage/Windows')
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$executable = Join-Path $PackageDirectory 'MMO/Binaries/Win64/MMO.exe'
$directory = Join-Path $PackageDirectory 'MMO/Saved/WeatherVerification'
$report = Join-Path $projectRoot 'Docs/Environment/Weather/SnowMotion/Verification'
$log = Join-Path $projectRoot 'Saved/SnowMovementPackage.log'
$started = [DateTime]::UtcNow
$taskProcess = Start-Process -FilePath $executable -ArgumentList ('-VerifySnowMovement -windowed -ResX=1600 -ResY=900 -nosound -unattended -abslog="' + $log + '"') -WindowStyle Hidden -PassThru
while (-not $taskProcess.WaitForExit(1000))
{
    if ([DateTime]::UtcNow - $started -gt [TimeSpan]::FromMinutes(3))
    {
        Stop-Process -Id $taskProcess.Id
        throw '눈 이동 검증 시간 초과'
    }
}
if ($taskProcess.ExitCode -ne 0) { throw '눈 이동 검증 실행 실패' }
New-Item -ItemType Directory -Path $report -Force | Out-Null
foreach ($name in @('motion.json','movement.json'))
{
    $file = Get-Item -LiteralPath (Join-Path $directory $name)
    if ($file.LastWriteTimeUtc -lt $started -or !(Get-Content $file.FullName -Raw | ConvertFrom-Json).passed) { throw ('눈 이동 검증 결과 실패: ' + $name) }
    Copy-Item -LiteralPath $file.FullName -Destination $report -Force
}
foreach ($step in 1..7)
{
    $file = Get-Item -LiteralPath (Join-Path $directory ('Motion{0:00}.png' -f $step))
    if ($file.LastWriteTimeUtc -lt $started) { throw '새 이동 검증 화면 누락' }
    Copy-Item -LiteralPath $file.FullName -Destination $report -Force
}
if (Select-String -LiteralPath $log -Pattern 'Failed to compile Material|Fatal error:|Assertion failed:|Ensure condition failed:' -Quiet) { throw '눈 이동 검증 중 재질 또는 엔진 오류' }
$motion = Get-Content (Join-Path $report 'motion.json') -Raw | ConvertFrom-Json
[pscustomobject]@{
    passed=$true
    date=(Get-Date).ToString('s')
    executable_sha256=(Get-FileHash -LiteralPath $executable).Hash
    gpu_checks=$motion.checks.Count
    max_error_cm=($motion.checks | Measure-Object error_cm -Maximum).Maximum
    movement_stages=7
    captures=7
} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $report 'execution.json') -Encoding utf8
Write-Output '눈 이동·GPU 좌표 패키지 검증 통과'
