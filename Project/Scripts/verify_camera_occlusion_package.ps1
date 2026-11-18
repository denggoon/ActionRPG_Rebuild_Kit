# 최종 패키지에서 가림 대응과 기존 카메라·그래픽·입력을 순서대로 검사한다.
param([string] $PackageDirectory = '')
$ErrorActionPreference = 'Stop'
$projectDirectory = Split-Path -Parent $PSScriptRoot
if ([string]::IsNullOrWhiteSpace($PackageDirectory))
{
    $PackageDirectory = Join-Path $projectDirectory 'Saved/CameraOcclusionPackage/Windows'
}
$executable = Join-Path $PackageDirectory 'MMO/Binaries/Win64/MMO.exe'
$saved = Join-Path $PackageDirectory 'MMO/Saved'
$reportDirectory = Join-Path $projectDirectory 'Docs/CameraOcclusion/Verification'
New-Item -ItemType Directory -Path $reportDirectory -Force | Out-Null
$cases = @(
    @{Name='InputHelp'; Flags='-VerifyInputHelp'; Reports=@('InputHelpVerification.json')},
    @{Name='PortraitHud'; Flags='-VerifyPortraitHud'; Reports=@('PortraitHudVerification.json')},
    @{Name='Screenshot'; Flags='-VerifyScreenshotMode'; Reports=@('ScreenshotModeVerification.json')},
    @{Name='Occlusion'; Flags='-VerifyCameraOcclusion'; Reports=@('CameraOcclusionVerification.json')},
    @{Name='Camera'; Flags='-VerifyCameraSettings -VerifyCameraPresets'; Reports=@('CameraReviewVerification.json','CameraPresetVerification.json','CameraSettingsVerification.json')},
    @{Name='Graphics'; Flags='-VerifyGraphicsSettings'; Reports=@('GraphicsVerification/Results.json')},
    @{Name='Console'; Flags='-VerifyConsoleInput'; Reports=@('ConsoleInputVerification.json')},
    @{Name='Input'; Flags='-VerifyEnhancedInput'; Reports=@('EnhancedInputVerification.json')},
    @{Name='Capture'; Flags='-CaptureCameraOcclusion'; Reports=@()}
)
$checks = @()
foreach ($case in $cases)
{
    $started = [DateTime]::UtcNow
    $log = Join-Path $projectDirectory ('Saved/Logs/CameraOcclusionPackage-' + $case.Name + '.log')
    $arguments = $case.Flags + ' -windowed -ResX=1600 -ResY=900 -nosound -unattended -abslog="' + $log + '"'
    $taskProcess = Start-Process -FilePath $executable -ArgumentList $arguments -WindowStyle Hidden -PassThru
    while (-not $taskProcess.WaitForExit(1000))
    {
        if ([DateTime]::UtcNow - $started -gt [TimeSpan]::FromMinutes(3))
        {
            Stop-Process -Id $taskProcess.Id
            throw ($case.Name + ' 검사 시간 초과')
        }
    }
    if ($taskProcess.ExitCode -ne 0)
    {
        throw ($case.Name + ' 실행 실패: ' + $taskProcess.ExitCode)
    }
    foreach ($relative in $case.Reports)
    {
        $reportPath = Join-Path $saved $relative
        if (-not (Test-Path -LiteralPath $reportPath) -or (Get-Item -LiteralPath $reportPath).LastWriteTimeUtc -lt $started)
        {
            throw ('새 검사 결과가 없습니다: ' + $relative)
        }
        $report = Get-Content -LiteralPath $reportPath -Raw | ConvertFrom-Json
        if (-not $report.passed)
        {
            throw ('검사 실패: ' + $relative)
        }
        Copy-Item -LiteralPath $reportPath -Destination (Join-Path $reportDirectory ([IO.Path]::GetFileName($relative))) -Force
        $checks += [pscustomobject]@{name=$relative;passed=$true;checks=$report.checks}
    }
    if (Select-String -LiteralPath $log -Pattern 'Fatal error:|Assertion failed:|Ensure condition failed:' -Quiet)
    {
        throw ($case.Name + ' 실행 중 엔진 오류')
    }
    Write-Output ($case.Name + ' 검사 통과')
}
foreach ($name in @('Blocked','FullFade','LocalCutout','Silhouette','Panel','MinimumDistance','HighView','NarrowMovement','RecoveryDisabled','RecoveryOptions'))
{
    $capture = Join-Path $saved ('CameraOcclusionCaptures/' + $name + '.png')
    if (-not (Test-Path -LiteralPath $capture))
    {
        throw ('화면 캡처 누락: ' + $name)
    }
    Copy-Item -LiteralPath $capture -Destination $reportDirectory -Force
}
$silhouetteDirectory = Join-Path $projectDirectory 'Docs/CameraOcclusion/SilhouetteVerification'
New-Item -ItemType Directory -Path $silhouetteDirectory -Force | Out-Null
foreach ($name in @('ClearSilhouette-0','ClearSilhouette-1','ClearSilhouette-2','ClearSilhouette-3','ClearSilhouette-4','ClearSilhouette-5','ClearSilhouette-Off','Silhouette'))
{
    Copy-Item -LiteralPath (Join-Path $saved ('CameraOcclusionCaptures/' + $name + '.png')) -Destination $silhouetteDirectory -Force
}
$screenshotReportDirectory = Join-Path $projectDirectory 'Docs/ScreenshotMode/Verification'
New-Item -ItemType Directory -Path $screenshotReportDirectory -Force | Out-Null
Copy-Item -LiteralPath (Join-Path $saved 'ScreenshotModeVerification.json') -Destination $screenshotReportDirectory -Force
foreach ($name in @('Before','Clean','Restored'))
{
    $path = Join-Path $saved ('ScreenshotModeVerification/' + $name + '.png')
    $bytes = [IO.File]::ReadAllBytes($path)
    if ($bytes.Length -lt 24 -or ($bytes[0..7] -join ',') -ne '137,80,78,71,13,10,26,10')
    {
        throw ('올바른 PNG 파일이 아닙니다: ' + $name)
    }
    if ($name -eq 'Clean')
    {
        $screenshot = Get-Content -LiteralPath (Join-Path $saved 'ScreenshotModeVerification.json') -Raw | ConvertFrom-Json
        $width = $bytes[16]*16777216 + $bytes[17]*65536 + $bytes[18]*256 + $bytes[19]
        $height = $bytes[20]*16777216 + $bytes[21]*65536 + $bytes[22]*256 + $bytes[23]
        if ($width -ne $screenshot.width -or $height -ne $screenshot.height)
        {
            throw '촬영 PNG의 크기가 실제 게임 뷰포트 크기와 다릅니다.'
        }
    }
    Copy-Item -LiteralPath $path -Destination $screenshotReportDirectory -Force
}
$portraitReportDirectory = Join-Path $projectDirectory 'Docs/UI/Portrait/Verification'
New-Item -ItemType Directory -Path $portraitReportDirectory -Force | Out-Null
Copy-Item -LiteralPath (Join-Path $saved 'PortraitHudVerification.json') -Destination $portraitReportDirectory -Force
foreach ($name in @('LandscapeBefore','Portrait9x16','PortraitReferenceRatio','PortraitMenu','PortraitChat','PortraitDetails','LandscapeRestored'))
{
    Copy-Item -LiteralPath (Join-Path $saved ('PortraitHudVerification/' + $name + '.png')) -Destination $portraitReportDirectory -Force
}
$helpReportDirectory = Join-Path $projectDirectory 'Docs/UI/InputHelp/Verification'
New-Item -ItemType Directory -Path $helpReportDirectory -Force | Out-Null
Copy-Item -LiteralPath (Join-Path $saved 'InputHelpVerification.json') -Destination $helpReportDirectory -Force
foreach ($name in @('LandscapeClean','LandscapeBasic','LandscapeCapture','LandscapeDevelopment','PortraitClean','PortraitBasic','PortraitCapture','PortraitDevelopment','LandscapePause','PortraitPause'))
{
    Copy-Item -LiteralPath (Join-Path $saved ('InputHelpVerification/' + $name + '.png')) -Destination $helpReportDirectory -Force
}
[pscustomobject]@{
    passed=$true
    date=(Get-Date).ToString('s')
    executable_sha256=(Get-FileHash -LiteralPath $executable).Hash
    cases=$checks
} | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $reportDirectory 'package-verification.json') -Encoding utf8
