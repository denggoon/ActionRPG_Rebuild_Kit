# 실제 패키지에서 축 잠금 조합·호환·체크박스 입력을 확인한다.
param([string] $PackageDirectory = 'D:/Portfolio/UnrealProjects/MMO/Saved/CameraDragLocksPackage/Windows')
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$executable = Join-Path $PackageDirectory 'MMO/Binaries/Win64/MMO.exe'
$directory = Join-Path $PackageDirectory 'MMO/Saved/CameraDragLockVerification'
$report = Join-Path $projectRoot 'Docs/CameraPresets/DragLockVerification'
$log = Join-Path $projectRoot 'Saved/CameraDragLocksRuntime.log'
$started = [DateTime]::UtcNow
$taskProcess = Start-Process -FilePath $executable -ArgumentList ('-VerifyCameraDragLocks -windowed -ResX=1600 -ResY=900 -nosound -unattended -abslog="' + $log + '"') -WindowStyle Hidden -PassThru
while (-not $taskProcess.WaitForExit(1000))
{
    if ([DateTime]::UtcNow - $started -gt [TimeSpan]::FromMinutes(3))
    {
        Stop-Process -Id $taskProcess.Id
        throw '카메라 축 잠금 검사 시간 초과'
    }
}
New-Item -ItemType Directory -Path $report -Force | Out-Null
foreach ($name in @('results.json','unit.json','Landscape.png','Portrait.png'))
{
    $file = Get-Item -LiteralPath (Join-Path $directory $name)
    if ($file.LastWriteTimeUtc -lt $started) { throw ('새 검사 자료 누락: ' + $name) }
    Copy-Item -LiteralPath $file.FullName -Destination $report -Force
}
$result = Get-Content -LiteralPath (Join-Path $report 'results.json') -Raw | ConvertFrom-Json
$unit = Get-Content -LiteralPath (Join-Path $report 'unit.json') -Raw | ConvertFrom-Json
if (!$result.passed -or !$unit.passed -or $taskProcess.ExitCode -ne 0) { throw '카메라 축 잠금 패키지 검사 실패' }
if (Select-String -LiteralPath $log -Pattern 'Failed to compile Material|Fatal error:|Assertion failed:|Ensure condition failed:' -Quiet) { throw '축 잠금 검사 중 엔진 오류' }
[pscustomobject]@{passed=$true;date=(Get-Date).ToString('s');executable_sha256=(Get-FileHash -LiteralPath $executable).Hash;checks=($result.checks.Count+$unit.checks.Count);captures=2} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $report 'execution.json') -Encoding utf8
Write-Output '카메라 축 잠금·실제 체크박스 입력 검증 통과'
