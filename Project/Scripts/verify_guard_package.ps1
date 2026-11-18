# 쿠킹된 게임에서 가드의 입력·방어·이동·킥과 실제 PC 화면을 검증한다.
param([string] $PackageDirectory = 'D:/Portfolio/UnrealProjects/MMO/Saved/GuardPackage/Windows', [string] $ReportDirectory = '', [ValidateRange(0,240)] [int] $FrameRate = 0, [switch] $CaptureMotion)
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$executable = Join-Path $PackageDirectory 'MMO/Binaries/Win64/MMO.exe'
$directory = Join-Path $PackageDirectory 'MMO/Saved/GuardVerification'
$report = if ([string]::IsNullOrWhiteSpace($ReportDirectory)) { Join-Path $projectRoot 'Docs/Combat/GuardPlan/Verification' } else { $ReportDirectory }
$log = Join-Path $projectRoot 'Saved/GuardPackageRuntime.log'
$frameArgument = if ($FrameRate -gt 0) { ' -benchmark -fps=' + $FrameRate + ' -ExecCmds="t.MaxFPS ' + $FrameRate + '"' } else { '' }
if ($CaptureMotion) { $frameArgument += ' -CaptureGuardMotion' }
$started = [DateTime]::UtcNow
$taskProcess = Start-Process -FilePath $executable -ArgumentList ('-VerifyGuard -windowed -ResX=1600 -ResY=900 -nosound -unattended -abslog="' + $log + '"' + $frameArgument) -WindowStyle Hidden -PassThru
while (-not $taskProcess.WaitForExit(1000))
{
    if ([DateTime]::UtcNow - $started -gt [TimeSpan]::FromMinutes(3))
    {
        Stop-Process -Id $taskProcess.Id
        throw '가드 검사 시간 초과'
    }
}
New-Item -ItemType Directory -Path $report -Force | Out-Null
foreach ($name in @('results.json','GuardHold.png','GuardWalk.png','GuardStrafe.png','Kick.png','SideKick.png'))
{
    $file = Get-Item -LiteralPath (Join-Path $directory $name)
    if ($file.LastWriteTimeUtc -lt $started) { throw ('새 검사 자료 누락: ' + $name) }
    Copy-Item -LiteralPath $file.FullName -Destination $report -Force
}
$result = Get-Content -LiteralPath (Join-Path $report 'results.json') -Raw | ConvertFrom-Json
foreach ($file in Get-ChildItem -LiteralPath $directory -File | Where-Object { $_.Name -eq 'motion.json' -or $_.Name -like 'Motion*.png' })
{
    if ($file.LastWriteTimeUtc -ge $started) { Copy-Item -LiteralPath $file.FullName -Destination $report -Force }
}
if (!$result.passed -or $taskProcess.ExitCode -ne 0) { throw '가드 패키지 검사 실패' }
if (Select-String -LiteralPath $log -Pattern 'Failed to compile Material|Fatal error:|Assertion failed:|Ensure condition failed:|missing usage flag MorphTargets' -Quiet) { throw '가드 검사 중 엔진 오류' }
[pscustomobject]@{passed=$true;date=(Get-Date).ToString('s');executable_sha256=(Get-FileHash -LiteralPath $executable).Hash;checks=$result.checks.Count;captures=5;frame_rate_limit=$FrameRate} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $report 'execution.json') -Encoding utf8
Write-Output '가드 패키지 입력·방어·킥 검증 통과'
