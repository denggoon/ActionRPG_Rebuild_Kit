# 허리 깊이의 실제 이동·도약·공격과 설정 호환을 배포 실행 파일에서 확인한다.
param([string] $PackageDirectory = 'D:/Portfolio/UnrealProjects/MMO/Saved/WadingPackage/Windows', [int] $MaxFPS = 0)
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$executable = Join-Path $PackageDirectory 'MMO/Binaries/Win64/MMO.exe'
$directory = Join-Path $PackageDirectory 'MMO/Saved/WadingVerification'
$report = Join-Path $projectRoot ('Docs/WaterInteraction/Wading/Verification' + $(if ($MaxFPS -gt 0) { $MaxFPS } else { '' }))
$log = Join-Path $projectRoot 'Saved/WadingRuntime.log'
$started = [DateTime]::UtcNow
$arguments = '-VerifyWading -windowed -ResX=1600 -ResY=900 -nosound -unattended -abslog="' + $log + '"'
if ($MaxFPS -gt 0) { $arguments += ' -ExecCmds="t.MaxFPS ' + $MaxFPS + '"' }
$taskProcess = Start-Process -FilePath $executable -ArgumentList $arguments -WindowStyle Hidden -PassThru
while (-not $taskProcess.WaitForExit(1000))
{
    if ([DateTime]::UtcNow - $started -gt [TimeSpan]::FromMinutes(3))
    {
        Stop-Process -Id $taskProcess.Id
        throw '수중 이동·동작 검증 시간 초과'
    }
}
New-Item -ItemType Directory -Path $report -Force | Out-Null
$file = Get-Item -LiteralPath (Join-Path $directory 'results.json')
if ($file.LastWriteTimeUtc -lt $started) { throw '새 수중 검증 결과 누락' }
Copy-Item -LiteralPath $file.FullName -Destination $report -Force
$result = Get-Content -LiteralPath $file.FullName -Raw | ConvertFrom-Json
if (!$result.passed) { throw '수중 이동·동작 검증 실패. results.json 확인' }
foreach ($name in @('WaistWading','Jump','Landing','Attack','Dodge','Settings'))
{
    $file = Get-Item -LiteralPath (Join-Path $directory ($name + '.png'))
    if ($file.LastWriteTimeUtc -lt $started) { throw ('새 수중 화면 누락: ' + $name) }
    Copy-Item -LiteralPath $file.FullName -Destination $report -Force
}
if (Select-String -LiteralPath $log -Pattern 'Failed to compile Material|Fatal error:|Assertion failed:|Ensure condition failed:|Missing cached shadermap' -Quiet) { throw '수중 검증 중 엔진·재질 오류' }
[pscustomobject]@{passed=$true;date=(Get-Date).ToString('s');executable_sha256=(Get-FileHash -LiteralPath $executable).Hash;checks=$result.checks.Count;captures=6;water_distance_cm=$result.water_distance_cm;dry_distance_cm=$result.dry_distance_cm;max_fps=$MaxFPS} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $report 'execution.json') -Encoding utf8
Write-Output '수중 이동 감속·큰 동작 물튀김 패키지 검사 통과'
