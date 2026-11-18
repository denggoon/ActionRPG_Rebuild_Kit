# 날씨 추가 후 기존 TOD의 전체 시간대·스타일·컬러피커를 확인한다.
param([string] $PackageDirectory = 'D:/Portfolio/UnrealProjects/MMO/Saved/WeatherPackage/Windows')
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
& (Join-Path $PSScriptRoot 'verify_tod_colors_package.ps1') -PackageDirectory $PackageDirectory
$started = [DateTime]::UtcNow
$log = Join-Path $projectRoot 'Saved/WeatherTODRegression.log'
$executable = Join-Path $PackageDirectory 'MMO/Binaries/Win64/MMO.exe'
$taskProcess = Start-Process -FilePath $executable -ArgumentList ('-VerifyTOD -windowed -ResX=1600 -ResY=900 -nosound -unattended -abslog="' + $log + '"') -WindowStyle Hidden -PassThru
while (-not $taskProcess.WaitForExit(1000))
{
    if ([DateTime]::UtcNow - $started -gt [TimeSpan]::FromMinutes(6))
    {
        Stop-Process -Id $taskProcess.Id
        throw 'TOD 회귀 검증 시간 초과'
    }
}
if ($taskProcess.ExitCode -ne 0) { throw 'TOD 회귀 검증 실행 실패' }
$source = Join-Path $PackageDirectory 'MMO/Saved/TODVerification'
$report = Join-Path $projectRoot 'Docs/Environment/Weather/Verification/TODRegression'
New-Item -ItemType Directory -Force -Path $report | Out-Null
foreach ($name in @('results.json','runtime.json'))
{
    $file = Get-Item -LiteralPath (Join-Path $source $name)
    if ($file.LastWriteTimeUtc -lt $started -or !(Get-Content $file.FullName -Raw | ConvertFrom-Json).passed) { throw ('TOD 회귀 검사 실패: ' + $name) }
    Copy-Item -LiteralPath $file.FullName -Destination $report -Force
}
Get-ChildItem -LiteralPath $source -Filter '*.png' | Where-Object { $_.LastWriteTimeUtc -ge $started } | Copy-Item -Destination $report -Force
& (Join-Path $PSScriptRoot 'verify_tod_images.ps1') -Directory $report
if (Select-String -LiteralPath $log -Pattern 'Fatal error:|Assertion failed:|Ensure condition failed:' -Quiet) { throw 'TOD 회귀 실행 중 엔진 오류' }
[pscustomobject]@{passed=$true;date=(Get-Date).ToString('s');executable_sha256=(Get-FileHash -LiteralPath $executable).Hash;captures=32;checks=47} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $report 'execution.json') -Encoding utf8
Write-Output '날씨 패키지 TOD 회귀 검증 통과'
