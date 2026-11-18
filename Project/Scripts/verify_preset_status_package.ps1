# 실제 패키지에서 상태 표시·프리셋 편집·가로세로 배치를 확인한다.
param([string] $PackageDirectory = 'D:/Portfolio/UnrealProjects/MMO/Saved/PresetStatusPackage/Windows')
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$executable = Join-Path $PackageDirectory 'MMO/Binaries/Win64/MMO.exe'
$directory = Join-Path $PackageDirectory 'MMO/Saved/PresetStatusVerification'
$report = Join-Path $root 'Docs/HUD/PresetStatus/Verification'
$log = Join-Path $root 'Saved/PresetStatusRuntime.log'
$started = [DateTime]::UtcNow
$taskProcess = Start-Process -FilePath $executable -ArgumentList ('-VerifyPresetStatus -windowed -ResX=1600 -ResY=900 -nosound -unattended -abslog="'+$log+'"') -WindowStyle Hidden -PassThru
while (-not $taskProcess.WaitForExit(1000))
{
    if ([DateTime]::UtcNow-$started -gt [TimeSpan]::FromMinutes(3))
    {
        Stop-Process -Id $taskProcess.Id
        throw '프리셋 상태 표시 검증 시간 초과'
    }
}
New-Item -ItemType Directory -Path $report -Force | Out-Null
foreach ($name in @('results.json','Landscape.png','Modified.png','Portrait.png'))
{
    $file = Get-Item -LiteralPath (Join-Path $directory $name)
    if ($file.LastWriteTimeUtc -lt $started)
    {
        throw ('새 검증 자료 누락: '+$name)
    }
    Copy-Item -LiteralPath $file.FullName -Destination $report -Force
}
$result = Get-Content -LiteralPath (Join-Path $report 'results.json') -Raw | ConvertFrom-Json
if ($taskProcess.ExitCode -ne 0 -or !$result.passed -or $result.checks.Count -lt 29)
{
    throw '프리셋 상태 표시 검증 실패'
}
if (Select-String -LiteralPath $log -Pattern 'Failed to compile Material|Fatal error:|Assertion failed:|Ensure condition failed:' -Quiet)
{
    throw '프리셋 상태 표시 검증 중 엔진 오류'
}
[pscustomobject]@{passed=$true;date=(Get-Date).ToString('s');executable_sha256=(Get-FileHash -LiteralPath $executable).Hash;checks=$result.checks.Count;captures=3} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $report 'execution.json') -Encoding utf8
Write-Output '아트풍·카메라 프리셋 상태 표시 패키지 검증 통과'
