# 실제 Windows 패키지의 시간·설정·환경 화면을 검증한다.
param([string] $PackageDirectory = '')
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
if ([string]::IsNullOrWhiteSpace($PackageDirectory))
{
    $PackageDirectory = Join-Path $projectRoot 'Saved/TODPackage/Windows'
}
$saved = Join-Path $PackageDirectory 'MMO/Saved/TODVerification'
$reportRoot = Join-Path $projectRoot 'Docs/Environment/Verification'
New-Item -ItemType Directory -Path $reportRoot -Force | Out-Null
foreach ($name in @('results.json', 'runtime.json'))
{
    $oldReport = Join-Path $saved $name
    if (Test-Path -LiteralPath $oldReport)
    {
        Remove-Item -LiteralPath $oldReport
    }
}
$log = Join-Path $projectRoot 'Saved/Logs/TODPackageRuntime.log'
$arguments = '-VerifyTOD -windowed -ResX=1600 -ResY=900 -nosound -unattended -abslog="' + $log + '"'
$todVerificationProcess = Start-Process (Join-Path $PackageDirectory 'MMO.exe') -ArgumentList $arguments -WindowStyle Hidden -PassThru
while (-not $todVerificationProcess.WaitForExit(1000))
{
    if ((Get-Date) - $todVerificationProcess.StartTime -gt [TimeSpan]::FromMinutes(6))
    {
        throw 'TOD 패키지 검사 시간 초과'
    }
}
foreach ($name in @('results.json', 'runtime.json'))
{
    $resultPath = Join-Path $saved $name
    $result = Get-Content -LiteralPath $resultPath -Raw | ConvertFrom-Json
    if (-not $result.passed)
    {
        throw ('TOD 검사 실패: ' + $name)
    }
    Copy-Item -LiteralPath $resultPath -Destination (Join-Path $reportRoot $name) -Force
}
if (Select-String -LiteralPath $log -Pattern 'Fatal error:|Assertion failed:|Ensure condition failed:|Failed to compile Material|doesn''t have a valid ShaderMap|TOD 필수 환경 참조가 없습니다|TOD 프로파일 오류' -Quiet)
{
    throw 'TOD 실행 중 엔진·재질·환경 연결 오류 발생'
}
$names = @('PanelNight.png', 'PanelLighting.png', 'InnkeeperDay.png', 'InnkeeperNight.png', 'Twilight0.png', 'Twilight1.png', 'Twilight2.png', 'Twilight3.png')
foreach ($style in 0..3)
{
    foreach ($time in 0..5)
    {
        $names += ('Style' + $style + '_Time' + $time + '.png')
    }
}
foreach ($name in $names)
{
    $capture = Join-Path $saved $name
    if (-not (Test-Path -LiteralPath $capture))
    {
        throw ('TOD 화면 누락: ' + $name)
    }
    Copy-Item -LiteralPath $capture -Destination (Join-Path $reportRoot $name) -Force
}
[pscustomobject]@{
    passed = $true
    date = (Get-Date).ToString('s')
    executable_sha256 = (Get-FileHash -LiteralPath (Join-Path $PackageDirectory 'MMO/Binaries/Win64/MMO.exe')).Hash
    map_sha256 = (Get-FileHash -LiteralPath (Join-Path $projectRoot 'Content/Levels/MainSet14_MMO.umap')).Hash
    captures = $names.Count
    checks = (Get-Content (Join-Path $reportRoot 'results.json') -Raw | ConvertFrom-Json).checks
} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $reportRoot 'execution.json') -Encoding utf8
Write-Output ('TOD 패키지 및 화면 ' + $names.Count + '개 검사 통과')
