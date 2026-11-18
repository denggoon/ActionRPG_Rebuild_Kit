# 실제 패키지에서 F2·F3 입력과 프리셋 순환을 확인한다.
param([string] $PackageDirectory = 'D:/Portfolio/UnrealProjects/MMO/Saved/PresetCyclePackage/Windows')
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$executable = Join-Path $PackageDirectory 'MMO/Binaries/Win64/MMO.exe'
$directory = Join-Path $PackageDirectory 'MMO/Saved/PresetCycleVerification'
$report = Join-Path $root 'Docs/InputMigration/PresetCycle/Verification'
$log = Join-Path $root 'Saved/PresetCycleRuntime.log'
$started = [DateTime]::UtcNow
$taskProcess = Start-Process -FilePath $executable -ArgumentList ('-VerifyPresetCycle -windowed -ResX=1600 -ResY=900 -nosound -unattended -abslog="'+$log+'"') -WindowStyle Hidden -PassThru
while (-not $taskProcess.WaitForExit(1000))
{
    if ([DateTime]::UtcNow-$started -gt [TimeSpan]::FromMinutes(3))
    {
        Stop-Process -Id $taskProcess.Id
        throw '프리셋 순환 검증 시간 초과'
    }
}
New-Item -ItemType Directory -Path $report -Force | Out-Null
foreach ($name in @('results.json','HelpLandscape.png','HelpPortrait.png'))
{
    $file = Get-Item -LiteralPath (Join-Path $directory $name)
    if ($file.LastWriteTimeUtc -lt $started)
    {
        throw ('새 검증 자료 누락: '+$name)
    }
    Copy-Item -LiteralPath $file.FullName -Destination $report -Force
}
$result = Get-Content -LiteralPath (Join-Path $report 'results.json') -Raw | ConvertFrom-Json
if ($taskProcess.ExitCode -ne 0 -or !$result.passed -or $result.checks.Count -lt 26)
{
    throw '프리셋 순환 검증 실패'
}
if (Select-String -LiteralPath $log -Pattern 'Failed to compile Material|Fatal error:|Assertion failed:|Ensure condition failed:' -Quiet)
{
    throw '프리셋 순환 검증 중 엔진 오류'
}
[pscustomobject]@{passed=$true;date=(Get-Date).ToString('s');executable_sha256=(Get-FileHash -LiteralPath $executable).Hash;checks=$result.checks.Count;captures=2} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $report 'execution.json') -Encoding utf8
Write-Output '아트풍·카메라 프리셋 순환 패키지 검증 통과'
