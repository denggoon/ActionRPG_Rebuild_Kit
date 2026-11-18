# 컬러피커의 실제 패키지 입력·파일·가로세로 화면을 확인한다.
param([string] $PackageDirectory = '')
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
if ([string]::IsNullOrWhiteSpace($PackageDirectory))
{
    $PackageDirectory = Join-Path $projectRoot 'Saved/CameraOcclusionPackage/Windows'
}
$executable = Join-Path $PackageDirectory 'MMO/Binaries/Win64/MMO.exe'
$directory = Join-Path $PackageDirectory 'MMO/Saved/TODColorVerification'
$started = [DateTime]::UtcNow
$log = Join-Path $projectRoot 'Saved/Logs/TODColorsPackageRuntime.log'
$taskProcess = Start-Process -FilePath $executable -ArgumentList ('-VerifyTODColors -windowed -ResX=1600 -ResY=900 -nosound -unattended -abslog="' + $log + '"') -WindowStyle Hidden -PassThru
while (-not $taskProcess.WaitForExit(1000))
{
    if ([DateTime]::UtcNow - $started -gt [TimeSpan]::FromMinutes(2))
    {
        Stop-Process -Id $taskProcess.Id
        throw 'TOD 색상 검증 시간 초과'
    }
}
if ($taskProcess.ExitCode -ne 0)
{
    throw 'TOD 색상 검증 실행 실패'
}
$reportDirectory = Join-Path $projectRoot 'Docs/Environment/TODColorVerification'
New-Item -ItemType Directory -Force -Path $reportDirectory | Out-Null
foreach ($name in @('results.json','runtime.json'))
{
    $path = Join-Path $directory $name
    if ((Get-Item -LiteralPath $path).LastWriteTimeUtc -lt $started -or !(Get-Content -LiteralPath $path -Raw | ConvertFrom-Json).passed)
    {
        throw ('새 색상 검증 실패: ' + $name)
    }
    Copy-Item -LiteralPath $path -Destination $reportDirectory -Force
}
foreach ($name in @('PaletteDusk','PickerDusk','PickerBlue','Cancelled','PickerPortrait'))
{
    $path = Join-Path $directory ($name + '.png')
    if ((Get-Item -LiteralPath $path).LastWriteTimeUtc -lt $started)
    {
        throw ('새 화면 누락: ' + $name)
    }
    Copy-Item -LiteralPath $path -Destination $reportDirectory -Force
}
if (Select-String -LiteralPath $log -Pattern 'Fatal error:|Assertion failed:|Ensure condition failed:' -Quiet)
{
    throw '색상 검증 중 엔진 오류'
}
[pscustomobject]@{
    passed=$true
    date=(Get-Date).ToString('s')
    executable_sha256=(Get-FileHash -LiteralPath $executable).Hash
    checks=(Get-Content (Join-Path $directory 'results.json') -Raw | ConvertFrom-Json).checks
    captures=5
} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $reportDirectory 'execution.json') -Encoding utf8
Write-Output 'TOD 색상 검증 통과'
