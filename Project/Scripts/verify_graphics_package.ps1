# 완성된 패키지에서 그래픽 패널과 기존 입력 처리를 순서대로 검사한다.
param([switch] $CaptureDropdown, [switch] $CaptureCompatibility)
$ErrorActionPreference = 'Stop'
$projectDirectory = Split-Path -Parent $PSScriptRoot
$packageDirectory = Join-Path $projectDirectory 'Saved/GraphicsSettingsPackage/Windows'
$executable = Join-Path $packageDirectory 'MMO/Binaries/Win64/MMO.exe'
$reportDirectory = Join-Path $projectDirectory 'Docs/Graphics/Verification'
New-Item -ItemType Directory -Path $reportDirectory -Force | Out-Null
$results = [ordered]@{}
foreach ($case in @(
    @{Flag='VerifyGraphicsSettings'; Report='GraphicsVerification/Results.json'; Name='GraphicsSettings'},
    @{Flag='VerifyConsoleInput'; Report='ConsoleInputVerification.json'; Name='ConsoleInput'},
    @{Flag='VerifyEnhancedInput'; Report='EnhancedInputVerification.json'; Name='EnhancedInput'}
))
{
    $reportPath = Join-Path $packageDirectory ('MMO/Saved/' + $case.Report)
    $previousWrite = if (Test-Path -LiteralPath $reportPath) { (Get-Item -LiteralPath $reportPath).LastWriteTimeUtc } else { [DateTime]::MinValue }
    $arguments = @('-' + $case.Flag, '-RenderOffscreen', '-windowed', '-ResX=1600', '-ResY=1000', '-unattended', '-nosplash', '-nosound')
    if ($CaptureDropdown -and $case.Name -eq 'GraphicsSettings')
    {
        $arguments += '-CaptureGraphicsDropdown'
    }
    if ($CaptureCompatibility -and $case.Name -eq 'GraphicsSettings')
    {
        $arguments += '-CaptureGraphicsCompatibility'
    }
    $process = Start-Process -FilePath $executable -ArgumentList $arguments -WindowStyle Hidden -PassThru
    if (-not $process.WaitForExit(180000))
    {
        Stop-Process -Id $process.Id
        throw ($case.Name + ' 검사가 제한 시간 안에 끝나지 않았습니다.')
    }
    if (-not (Test-Path -LiteralPath $reportPath) -or (Get-Item -LiteralPath $reportPath).LastWriteTimeUtc -le $previousWrite)
    {
        throw ($case.Name + ' 새 검사 보고서가 없습니다.')
    }
    $report = Get-Content -LiteralPath $reportPath -Raw | ConvertFrom-Json
    if (-not $report.passed)
    {
        throw ($case.Name + ' 패키지 검사가 실패했습니다.')
    }
    Copy-Item -LiteralPath $reportPath -Destination (Join-Path $reportDirectory ($case.Name + '.json')) -Force
    $results[$case.Name] = $report
    Write-Output ($case.Name + ' 통과: ' + $report.checks)
}
if ($CaptureCompatibility)
{
    $captureDirectory = Join-Path $packageDirectory 'MMO/Saved/GraphicsVerification'
    $uiReport = Get-Content -LiteralPath (Join-Path $captureDirectory 'PresetUIResults.json') -Raw | ConvertFrom-Json
    if (-not $uiReport.passed)
    {
        throw '사용자 프리셋 팝업 검사가 실패했습니다.'
    }
    $results['PresetUI'] = $uiReport
    Copy-Item -LiteralPath (Join-Path $captureDirectory 'PresetUIResults.json') -Destination (Join-Path $reportDirectory 'PresetUI.json') -Force
    foreach ($capture in Get-ChildItem -LiteralPath $captureDirectory -File)
    {
        if ($capture.Name -like 'Appearance*.png' -or $capture.Name -like 'Values*.png' -or $capture.Name -in @('PresetPopup.png', 'UserPresetDropdown.png'))
        {
            Copy-Item -LiteralPath $capture.FullName -Destination $reportDirectory -Force
        }
    }
    Write-Output ('프리셋 팝업 통과: ' + $uiReport.checks)
}
$captureDirectory = Join-Path $packageDirectory 'MMO/Saved/GraphicsVerification'
foreach ($name in @('Panel0.png','Panel1.png','Panel2.png','ScreenBefore.png','ScreenAfter.png'))
{
    $capture = Join-Path $captureDirectory $name
    if (-not (Test-Path -LiteralPath $capture))
    {
        throw ('패키지 촬영 파일이 없습니다: ' + $name)
    }
    Copy-Item -LiteralPath $capture -Destination (Join-Path $reportDirectory $name) -Force
}
$receipt = [ordered]@{
    passed = $true
    executable_sha256 = (Get-FileHash -LiteralPath $executable).Hash
    checks = $results
}
$receipt | ConvertTo-Json -Depth 9 | Set-Content -LiteralPath (Join-Path $reportDirectory 'package-verification.json') -Encoding utf8
Write-Output 'Windows 패키지 검증 완료'
