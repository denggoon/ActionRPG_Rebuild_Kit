# 사용자 카메라 프리셋과 참고 구도를 실제 패키지에서 확인한다.
param([string] $PackageDirectory = 'D:/Portfolio/UnrealProjects/MMO/Saved/WeatherPackage/Windows')
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$executable = Join-Path $PackageDirectory 'MMO/Binaries/Win64/MMO.exe'
$directory = Join-Path $PackageDirectory 'MMO/Saved/CameraPresetVerification'
$report = Join-Path $projectRoot 'Docs/CameraPresets/Verification'
$log = Join-Path $projectRoot 'Saved/CameraLibraryPackageRuntime.log'
New-Item -ItemType Directory -Path $directory -Force | Out-Null
Copy-Item -LiteralPath (Join-Path $projectRoot 'Docs/CameraPresets/Imported20261102/CameraSettings.json') -Destination (Join-Path $directory 'Expected.json') -Force
$started = [DateTime]::UtcNow
$taskProcess = Start-Process -FilePath $executable -ArgumentList ('-VerifyCameraLibrary -windowed -ResX=1600 -ResY=900 -nosound -unattended -abslog="' + $log + '"') -WindowStyle Hidden -PassThru
while (-not $taskProcess.WaitForExit(1000))
{
    if ([DateTime]::UtcNow - $started -gt [TimeSpan]::FromMinutes(3))
    {
        Stop-Process -Id $taskProcess.Id
        throw '카메라 프리셋 검증 시간 초과'
    }
}
if ($taskProcess.ExitCode -ne 0) { throw ('카메라 프리셋 검증 실패: ' + $taskProcess.ExitCode) }
New-Item -ItemType Directory -Path $report -Force | Out-Null
foreach ($name in @('results.json','Panel.png','ReferenceLandscape.png','Dropdown.png','NamePopup.png','PortraitPanel.png','ReferencePortrait.png','OrthographicLandscape.png','OrthographicPortrait.png','keyboard-return.json') + @(1..7 | ForEach-Object { 'Candidate'+$_+'.png'; 'Candidate'+$_+'.json' }))
{
    $file = Get-Item -LiteralPath (Join-Path $directory $name)
    if ($file.LastWriteTimeUtc -lt $started) { throw ('새 검증 자료 누락: ' + $name) }
    Copy-Item -LiteralPath $file.FullName -Destination $report -Force
}
$result = Get-Content (Join-Path $report 'results.json') -Raw | ConvertFrom-Json
$keyboard = Get-Content (Join-Path $report 'keyboard-return.json') -Raw | ConvertFrom-Json
if (!$keyboard.passed) { throw '패널 종료 직후 키보드 이동 복귀 실패' }
if (!$result.passed -or $result.checks.Count -lt 61) { throw '프리셋 기능 검사 실패 또는 누락' }
if (Select-String -LiteralPath $log -Pattern 'Failed to compile Material|Fatal error:|Assertion failed:|Ensure condition failed:' -Quiet) { throw '카메라 검증 중 엔진 오류' }
[pscustomobject]@{passed=$true;date=(Get-Date).ToString('s');executable_sha256=(Get-FileHash $executable).Hash;checks=$result.checks.Count;captures=15} | ConvertTo-Json | Set-Content (Join-Path $report 'execution.json') -Encoding utf8
Write-Output '사용자 카메라 프리셋·참고 구도·가로세로 패널 검증 통과'
