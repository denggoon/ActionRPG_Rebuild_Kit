# 카메라 확장 기능을 실제 Windows 패키지에서 검사한다.
param([string] $PackageDirectory = '')
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
if ([string]::IsNullOrWhiteSpace($PackageDirectory))
{
    $PackageDirectory = Join-Path $projectRoot 'Saved/CameraReviewPackage/Windows'
}
$saved = Join-Path $PackageDirectory 'MMO/Saved'
$reportRoot = Join-Path $projectRoot 'Docs/CameraReview'
New-Item -ItemType Directory -Path $reportRoot -Force | Out-Null
$reports = @('CameraReviewVerification.json', 'CameraSettingsVerification.json', 'CameraPresetVerification.json')
foreach ($name in $reports)
{
    $oldReport = Join-Path $saved $name
    if (Test-Path -LiteralPath $oldReport)
    {
        Remove-Item -LiteralPath $oldReport
    }
}
$log = Join-Path $projectRoot 'Saved/Logs/CameraReviewRuntime.log'
$arguments = '-VerifyCameraSettings -VerifyCameraPresets -VerifyMainSetStyles -windowed -ResX=1280 -ResY=720 -nosound -unattended -abslog="' + $log + '"'
$verificationProcess = Start-Process (Join-Path $PackageDirectory 'MMO.exe') -ArgumentList $arguments -WindowStyle Hidden -PassThru
while (-not $verificationProcess.WaitForExit(1000))
{
    if ((Get-Date) - $verificationProcess.StartTime -gt [TimeSpan]::FromMinutes(3))
    {
        throw '카메라 패키지 검사 시간 초과'
    }
}
foreach ($name in $reports)
{
    $resultPath = Join-Path $saved $name
    $result = Get-Content -LiteralPath $resultPath -Raw | ConvertFrom-Json
    if (-not $result.passed)
    {
        throw ('검사 실패: ' + $name)
    }
    Copy-Item -LiteralPath $resultPath -Destination (Join-Path $reportRoot $name) -Force
}
if (-not (Select-String -LiteralPath $log -Pattern 'MAIN_SET_STYLE_CYCLE_OK' -Quiet))
{
    throw '기존 배경 스타일 전환 검사 실패'
}
if (Select-String -LiteralPath $log -Pattern 'Fatal error:|Assertion failed:|Ensure condition failed:' -Quiet)
{
    throw '실행 중 엔진 오류 발생'
}
foreach ($name in @('CameraSettingsOpen.png', 'CameraSettingsClosed.png'))
{
    Copy-Item -LiteralPath (Join-Path $saved ('Screenshots/' + $name)) -Destination (Join-Path $reportRoot $name) -Force
}
[pscustomobject]@{
    passed = $true
    date = (Get-Date).ToString('s')
    executable_sha256 = (Get-FileHash -LiteralPath (Join-Path $PackageDirectory 'MMO/Binaries/Win64/MMO.exe')).Hash
    panel_sha256 = (Get-FileHash -LiteralPath (Join-Path $projectRoot 'Content/UI/HUD/WBP_CameraSettings.uasset')).Hash
    checks = (Get-Content (Join-Path $reportRoot 'CameraReviewVerification.json') -Raw | ConvertFrom-Json).checks
} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $reportRoot 'execution.json') -Encoding utf8
Write-Output '카메라 비교·파일·패널 검사 통과'
