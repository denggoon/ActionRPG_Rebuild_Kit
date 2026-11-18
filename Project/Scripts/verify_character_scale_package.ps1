param([string] $PackageDirectory = '', [string] $ReportPrefix = 'final')
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
if ([string]::IsNullOrWhiteSpace($PackageDirectory))
{
    $PackageDirectory = Join-Path $projectRoot 'Saved/QuestPackage/Windows'
}
$reportRoot = Join-Path $projectRoot 'Docs/Characters/Scale'
$saved = Join-Path $PackageDirectory 'MMO/Saved'
foreach ($check in @('Scale', 'Camera'))
{
    $reports = if ($check -eq 'Scale') { @('CharacterScaleVerification.json') } else { @('CameraSettingsVerification.json', 'CameraPresetVerification.json') }
    foreach ($name in $reports)
    {
        $path = Join-Path $saved $name
        if (Test-Path -LiteralPath $path)
        {
            Remove-Item -LiteralPath $path
        }
    }
    $flags = if ($check -eq 'Scale') { '-VerifyCharacterScale' } else { '-VerifyCameraSettings -VerifyCameraPresets' }
    $log = Join-Path $projectRoot ('Saved/Logs/CharacterScale-' + $ReportPrefix + '-' + $check + '.log')
    $arguments = $flags + ' -VerifyMainSetStyles -windowed -ResX=1280 -ResY=720 -nosound -unattended -abslog="' + $log + '"'
    $process = Start-Process (Join-Path $PackageDirectory 'MMO.exe') -ArgumentList $arguments -WindowStyle Hidden -PassThru
    while (-not $process.WaitForExit(1000))
    {
        if ((Get-Date) - $process.StartTime -gt [TimeSpan]::FromMinutes(3))
        {
            throw ('검사 시간 초과: ' + $check)
        }
    }
    foreach ($name in $reports)
    {
        $path = Join-Path $saved $name
        $result = Get-Content -LiteralPath $path -Raw | ConvertFrom-Json
        if (-not $result.passed)
        {
            throw ('검사 실패: ' + $name)
        }
        Copy-Item -LiteralPath $path -Destination (Join-Path $reportRoot ($ReportPrefix + '-' + $name)) -Force
    }
    if (-not (Select-String -LiteralPath $log -Pattern 'MAIN_SET_STYLE_CYCLE_OK' -Quiet))
    {
        throw '배경 스타일 전환 실패'
    }
    if (-not (Select-String -LiteralPath $log -Pattern 'Bringing World /Game/Levels/MainSet14_MMO' -Quiet))
    {
        throw '기본 레벨 실행 실패'
    }
    Write-Output ($check + ' PASS')
}
Copy-Item -LiteralPath (Join-Path $saved 'CharacterScaleVerification.json') -Destination (Join-Path $reportRoot 'runtime-verification.json') -Force
foreach ($capture in @(@('CharacterScaleComparison.png', 'comparison.png'), @('CharacterScaleCloseUp.png', 'close-up.png')))
{
    Copy-Item -LiteralPath (Join-Path $saved ('Screenshots/' + $capture[0])) -Destination (Join-Path $reportRoot $capture[1]) -Force
}
exit 0
