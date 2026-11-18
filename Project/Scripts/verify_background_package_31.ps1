param([string] $PackageDirectory = '', [string[]] $CheckNames = @(), [string] $ExtraArguments = '')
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
    AmbientNpcs = 'AmbientNpcsVerification.json'
    ConsoleInput = 'ConsoleInputVerification.json'
    EnhancedInput = 'EnhancedInputVerification.json'
}
$reportRoot = Join-Path $projectRoot 'Docs/Porting/MainSet31/Verification'
New-Item -ItemType Directory -Path $reportRoot -Force | Out-Null
foreach ($check in $checks.GetEnumerator())
{
    if ($CheckNames.Count -gt 0 -and $check.Key -notin $CheckNames)
    {
        continue
    }
    $output = Join-Path $PackageDirectory ('MMO/Saved/' + $check.Value)
    if (Test-Path -LiteralPath $output)
    {
        Remove-Item -LiteralPath $output
    }
    $log = Join-Path $projectRoot ('Saved/Logs/MainSet31-' + $check.Key + '.log')
    $arguments = '-Verify' + $check.Key + ' -VerifyMainSetStyles -windowed -ResX=1280 -ResY=720 -nosound -unattended -abslog="' + $log + '"'
    if (-not [string]::IsNullOrWhiteSpace($ExtraArguments))
    {
        $arguments += ' ' + $ExtraArguments
    }
    if ($check.Key -eq 'Training')
    {
        $arguments += ' -CaptureMainSetStyles'
    }
    if ($check.Key -eq 'AmbientNpcs')
    {
        $arguments += ' -CaptureAmbientNpcs'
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
    if ($check.Key -eq 'AmbientNpcs' -and (Select-String -LiteralPath $log -Pattern 'missing usage flag|Material with missing usage flag|Failed to compile Material|doesn''t have a valid ShaderMap' -Quiet))
    {
        throw '주민 패키지 실행에서 재질 사용 설정 또는 셰이더 오류가 발생함'
    }
    if ($check.Key -eq 'AmbientNpcs')
    {
        if ($result.checks -lt 196)
        {
            throw '주민 재질 및 인사 시간 검사가 포함되지 않은 이전 실행 파일임'
        }
        $captures = Join-Path $PackageDirectory 'MMO/Saved/Screenshots/NpcMaterials'
        $captureReport = Join-Path $projectRoot 'Docs/Characters/NPCAnimation/PackageCaptures'
        New-Item -ItemType Directory -Path $captureReport -Force | Out-Null
        foreach ($role in @('Blacksmith','Guard','Market','Innkeeper','Child'))
        {
            $capture = Join-Path $captures ($role + '.png')
            if (-not (Test-Path -LiteralPath $capture))
            {
                throw ('패키지 주민 화면 누락: ' + $role)
            }
            Copy-Item -LiteralPath $capture -Destination $captureReport -Force
        }
        $waveCaptures = Join-Path $PackageDirectory 'MMO/Saved/Screenshots/NpcWaving'
        $waveReport = Join-Path $projectRoot 'Docs/Characters/NPCAnimation/PackageWaveCaptures'
        New-Item -ItemType Directory -Path $waveReport -Force | Out-Null
        foreach ($role in @('Blacksmith','Guard','Market','Innkeeper'))
        {
            $capture = Join-Path $waveCaptures ($role + '.png')
            if (-not (Test-Path -LiteralPath $capture))
            {
                throw ('패키지 손 인사 화면 누락: ' + $role)
            }
            Copy-Item -LiteralPath $capture -Destination $waveReport -Force
        }
    }
    if (-not (Select-String -LiteralPath $log -Pattern 'MAIN_SET_STYLE_CYCLE_OK' -Quiet))
    {
        throw ('배경 스타일 전환 실패: ' + $check.Key)
    }
    if (-not (Select-String -LiteralPath $log -Pattern 'Bringing World /Game/Levels/MainSet31_MMO' -Quiet))
    {
        throw ('새 메인 맵으로 실행되지 않음: ' + $check.Key)
    }
    Copy-Item -LiteralPath $output -Destination (Join-Path $reportRoot $check.Value) -Force
    [pscustomobject]@{
        passed = $true
        executable_sha256 = (Get-FileHash -LiteralPath (Join-Path $PackageDirectory 'MMO/Binaries/Win64/MMO.exe')).Hash
        report_sha256 = (Get-FileHash -LiteralPath $output).Hash
        verified_at = [DateTimeOffset]::Now.ToString('o')
    } | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $reportRoot ($check.Key + 'Execution.json')) -Encoding utf8
    Write-Output ($check.Key + ' PASS')
}



