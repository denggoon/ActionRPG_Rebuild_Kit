# 실제 충돌체와 프레임별 거리 변화를 검증한다.
param([string] $PackageDirectory = 'D:/Portfolio/UnrealProjects/MMO/Saved/SmoothCollisionPackage/Windows')
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$executable = Join-Path $PackageDirectory 'MMO/Binaries/Win64/MMO.exe'
$saved = Join-Path $PackageDirectory 'MMO/Saved'
$report = Join-Path $root 'Docs/CameraPresets/SmoothCollision/Verification'
$log = Join-Path $root 'Saved/SmoothCollisionRuntime.log'
$started = [DateTime]::UtcNow
$taskProcess = Start-Process -FilePath $executable -ArgumentList ('-VerifyCameraOcclusion -windowed -ResX=1600 -ResY=900 -nosound -unattended -abslog="'+$log+'"') -WindowStyle Hidden -PassThru
while (-not $taskProcess.WaitForExit(1000))
{
    if ([DateTime]::UtcNow-$started -gt [TimeSpan]::FromMinutes(3))
    {
        Stop-Process -Id $taskProcess.Id
        throw '충돌 거리 보정 검증 시간 초과'
    }
}
New-Item -ItemType Directory -Path $report -Force | Out-Null
foreach ($name in @('CameraOcclusionVerification.json','CameraSmoothCollisionMetrics.json'))
{
    $file = Get-Item -LiteralPath (Join-Path $saved $name)
    if ($file.LastWriteTimeUtc -lt $started)
    {
        throw ('새 검증 자료 누락: '+$name)
    }
    Copy-Item -LiteralPath $file.FullName -Destination $report -Force
}
$result = Get-Content -LiteralPath (Join-Path $report 'CameraOcclusionVerification.json') -Raw | ConvertFrom-Json
if (!$result.passed -or $taskProcess.ExitCode -ne 0)
{
    $failed = @($result.results | Where-Object { !$_.passed } | ForEach-Object { $_.label }) -join ', '
    throw ('충돌 거리 보정 검사 실패: '+$failed)
}
if (Select-String -LiteralPath $log -Pattern 'Fatal error:|Assertion failed:|Ensure condition failed:' -Quiet)
{
    throw '충돌 거리 보정 검사 중 엔진 오류'
}
[pscustomobject]@{passed=$true;date=(Get-Date).ToString('s');checks=$result.checks;executable_sha256=(Get-FileHash -LiteralPath $executable).Hash} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $report 'execution.json') -Encoding utf8
Write-Output '자동 충돌 거리 보정·프레임별 안전 검사 통과'
