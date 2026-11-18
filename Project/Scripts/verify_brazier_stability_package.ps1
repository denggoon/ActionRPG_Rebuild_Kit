# 두 화로를 네 그래픽 스타일에서 연속 촬영한다.
param([string] $PackageDirectory)
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$saved = Join-Path $PackageDirectory 'MMO/Saved/BrazierFinal'
$receipt = Join-Path $saved 'runtime.json'
if (Test-Path -LiteralPath $receipt)
{
    Remove-Item -LiteralPath $receipt
}
$log = Join-Path $projectRoot 'Saved/Logs/BrazierFinalRuntime.log'
$arguments = '-VerifyTOD -VerifyNightFixtures -VerifyBrazierIsolation -VerifyBrazierFinal -windowed -ResX=1280 -ResY=720 -nosound -unattended -abslog="' + $log + '"'
$brazierProcess = Start-Process (Join-Path $PackageDirectory 'MMO.exe') -ArgumentList $arguments -WindowStyle Hidden -PassThru
while (-not $brazierProcess.WaitForExit(1000))
{
    if ((Get-Date) - $brazierProcess.StartTime -gt [TimeSpan]::FromMinutes(4))
    {
        throw '화로 연속 화면 검사 시간 초과'
    }
}
if ($brazierProcess.ExitCode -ne 0)
{
    throw '화로 검사 프로그램이 비정상 종료됨'
}
$result = Get-Content -LiteralPath (Join-Path $saved 'runtime.json') -Raw | ConvertFrom-Json
if (-not $result.passed -or @(Get-ChildItem -LiteralPath $saved -Filter '*.png').Count -ne 192)
{
    throw '화로 구성 또는 연속 화면 수 검사 실패'
}
if (Select-String -LiteralPath $log -Pattern 'Fatal error:|Assertion failed:|Ensure condition failed:|Failed to compile Material|doesn''t have a valid ShaderMap' -Quiet)
{
    throw '화로 실행 중 엔진 또는 재질 오류'
}
$report = Join-Path $projectRoot 'Docs/Environment/NightFixtures/BrazierVerification'
New-Item -ItemType Directory -Path $report -Force | Out-Null
Copy-Item -Path (Join-Path $saved '*.png') -Destination $report -Force
Copy-Item -LiteralPath (Join-Path $saved 'runtime.json') -Destination $report -Force
[pscustomobject]@{
    passed = $true
    date = (Get-Date).ToString('s')
    executable_sha256 = (Get-FileHash -LiteralPath (Join-Path $PackageDirectory 'MMO/Binaries/Win64/MMO.exe')).Hash
    map_sha256 = (Get-FileHash -LiteralPath (Join-Path $projectRoot 'Content/Levels/MainSet14_MMO.umap')).Hash
    captures = 192
    braziers = 2
    styles = 4
} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $report 'execution.json') -Encoding utf8
Write-Output '화로 두 곳·네 그래픽 스타일의 연속 화면 192장과 구성 검사 통과'
