param([string] $PackageDirectory = '')
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
if ([string]::IsNullOrWhiteSpace($PackageDirectory))
{
    $PackageDirectory = Join-Path $projectRoot 'Saved/QuestPackage/Windows'
}
$checks = [ordered]@{
    Training = 'TrainingVerification.json'
    Dodge = 'DodgeVerification.json'
    Targeting = 'TargetingVerification.json'
    DirectionalDamage = 'DirectionalDamageVerification.json'
    Quest = 'QuestVerification.json'
    QuestRestore = 'QuestRestoreVerification.json'
    IdleReturn = 'IdleReturnVerification.json'
}
$reportRoot = Join-Path $projectRoot 'Docs/Porting/MainSet11/Verification'
New-Item -ItemType Directory -Path $reportRoot -Force | Out-Null
foreach ($check in $checks.GetEnumerator())
{
    $output = Join-Path $PackageDirectory ('MMO/Saved/' + $check.Value)
    if (Test-Path -LiteralPath $output)
    {
        Remove-Item -LiteralPath $output
    }
    $log = Join-Path $projectRoot ('Saved/Logs/MainSet11-' + $check.Key + '.log')
    $arguments = '-Verify' + $check.Key + ' -VerifyMainSetStyles -windowed -ResX=1280 -ResY=720 -nosound -unattended -abslog="' + $log + '"'
    if ($check.Key -eq 'Training')
    {
        $arguments += ' -CaptureMainSetStyles'
    }
    $process = Start-Process (Join-Path $PackageDirectory 'MMO.exe') -ArgumentList $arguments -WindowStyle Hidden -PassThru
    # 검증 세션은 순서대로 실행해 GPU 메모리 사용이 겹치지 않게 한다.
    while (-not $process.WaitForExit(1000))
    {
		$timeoutMinutes = if ($check.Key -eq 'Targeting') { 10 } else { 5 }
        if ((Get-Date) - $process.StartTime -gt [TimeSpan]::FromMinutes($timeoutMinutes))
        {
            throw ('검증 시간 초과: ' + $check.Key)
        }
    }
    if (-not (Test-Path -LiteralPath $output))
    {
        throw ('검증 결과가 없음: ' + $check.Key)
    }
    $result = Get-Content -LiteralPath $output -Raw | ConvertFrom-Json
    if (-not $result.passed)
    {
        throw ('검증 실패: ' + $check.Key)
    }
    if (-not (Select-String -LiteralPath $log -Pattern 'MAIN_SET_STYLE_CYCLE_OK' -Quiet))
    {
        throw ('배경 스타일 전환 실패: ' + $check.Key)
    }
    if (-not (Select-String -LiteralPath $log -Pattern 'Bringing World /Game/Levels/MainSet11_MMO' -Quiet))
    {
        throw ('새 메인 맵으로 실행되지 않음: ' + $check.Key)
    }
    Copy-Item -LiteralPath $output -Destination (Join-Path $reportRoot $check.Value) -Force
    Write-Output ($check.Key + ' PASS')
}

