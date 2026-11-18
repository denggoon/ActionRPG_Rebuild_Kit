# 새 배경 패키지에서 맵에 연결된 환경·지도와 기존 조작 기능을 확인한다.
param([string] $PackageDirectory = 'D:/Portfolio/UnrealProjects/MMO/Saved/MainSet31Package/Windows', [switch] $EnvironmentOnly)
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$reportRoot = Join-Path $projectRoot 'Docs/Porting/MainSet31/Verification'
$exe = Join-Path $PackageDirectory 'MMO/Binaries/Win64/MMO.exe'
New-Item -ItemType Directory -Path $reportRoot -Force | Out-Null

function Invoke-Check([string] $name, [string] $flag, [string] $relative)
{
    $log = Join-Path $projectRoot ('Saved/Logs/MainSet31-' + $name + '.log')
    $start = [DateTime]::UtcNow
    $taskProcess = Start-Process -FilePath $exe -ArgumentList ('-' + $flag + ' -windowed -ResX=1600 -ResY=900 -nosound -unattended -abslog="' + $log + '"') -WindowStyle Hidden -PassThru
    while (!$taskProcess.WaitForExit(1000))
    {
        if ([DateTime]::UtcNow - $start -gt [TimeSpan]::FromMinutes(4))
        {
            Stop-Process -Id $taskProcess.Id
            throw ($name + ' 시간 초과')
        }
    }
    $file = Get-Item -LiteralPath (Join-Path $PackageDirectory ('MMO/Saved/' + $relative))
    $result = Get-Content -LiteralPath $file.FullName -Raw | ConvertFrom-Json
    if ($taskProcess.ExitCode -ne 0 -or $file.LastWriteTimeUtc -lt $start -or !$result.passed) { throw ($name + ' 검사 실패') }
    Copy-Item -LiteralPath $file.FullName -Destination (Join-Path $reportRoot ($name + '.json')) -Force
    if (Select-String -LiteralPath $log -Pattern 'Fatal error:|Assertion failed:|Ensure condition failed:|Failed to compile Material' -Quiet) { throw ($name + ' 엔진 오류') }
    Write-Output ($name + ' PASS')
}

if (!$EnvironmentOnly)
{
Invoke-Check 'Graphics' 'VerifyGraphicsSettings' 'GraphicsVerification/Results.json'
Invoke-Check 'ScreenshotMode' 'VerifyScreenshotMode' 'ScreenshotModeVerification.json'
Invoke-Check 'InputHelp' 'VerifyInputHelp' 'InputHelpVerification.json'
Invoke-Check 'HudScale' 'VerifyHudScale' 'HudScaleVerification.json'
& "$PSScriptRoot/verify_camera_drag_locks_package.ps1" -PackageDirectory $PackageDirectory
& "$PSScriptRoot/verify_guard_package.ps1" -PackageDirectory $PackageDirectory -ReportDirectory (Join-Path $reportRoot 'Guard') -FrameRate 30
& "$PSScriptRoot/verify_world_map_package.ps1" -PackageDirectory $PackageDirectory
}
& "$PSScriptRoot/verify_weather_package.ps1" -PackageDirectory $PackageDirectory
& "$PSScriptRoot/verify_weather_tod_regression.ps1" -PackageDirectory $PackageDirectory
& "$PSScriptRoot/verify_water_package.ps1" -PackageDirectory $PackageDirectory
& "$PSScriptRoot/verify_wading_package.ps1" -PackageDirectory $PackageDirectory
& "$PSScriptRoot/verify_tree_silhouette_package.ps1" -PackageDirectory $PackageDirectory
[pscustomobject]@{passed=$true;executable_sha256=(Get-FileHash -LiteralPath $exe).Hash;date=(Get-Date).ToString('s');map='/Game/Levels/MainSet31_MMO'} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $reportRoot 'systems-execution.json') -Encoding utf8
Write-Output 'MAIN31_SYSTEMS_PASS'
