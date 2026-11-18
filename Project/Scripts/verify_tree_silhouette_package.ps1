param([string] $PackageDirectory = 'D:/Portfolio/UnrealProjects/MMO/Saved/TreeSilhouettePackage/Windows', [string] $PythonExecutable = 'C:/Users/jwchung/.cache/codex-runtimes/codex-primary-runtime/dependencies/python/python.exe', [switch] $ReuseCapture)
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$exe = Join-Path $PackageDirectory 'MMO/Binaries/Win64/MMO.exe'
$directory = Join-Path $PackageDirectory 'MMO/Saved/TreeSilhouetteVerification'
$report = Join-Path $projectRoot 'Docs/CameraOcclusion/TreeVerification'
$log = Join-Path $projectRoot 'Saved/TreeSilhouetteRuntime.log'
$started = [DateTime]::UtcNow
if (!$ReuseCapture)
{
$taskProcess = Start-Process -FilePath $exe -ArgumentList ('-VerifyTreeSilhouette -windowed -ResX=1600 -ResY=900 -unattended -nosound -abslog="' + $log + '"') -WindowStyle Hidden -PassThru
while (-not $taskProcess.WaitForExit(1000))
{
    if ([DateTime]::UtcNow - $started -gt [TimeSpan]::FromMinutes(3))
    {
        Stop-Process -Id $taskProcess.Id
        throw '나무 실루엣 검사 시간 초과'
    }
}
 }
else
{
    $started = [DateTime]::UtcNow.AddMinutes(-15)
    if ((Get-Item -LiteralPath (Join-Path $directory 'results.json')).LastWriteTimeUtc -lt (Get-Item -LiteralPath $exe).LastWriteTimeUtc) { throw '실행 파일 갱신 전의 캡처는 재사용할 수 없습니다.' }
}
New-Item -ItemType Directory -Path $report -Force | Out-Null
$file = Get-Item -LiteralPath (Join-Path $directory 'results.json')
if ($file.LastWriteTimeUtc -lt $started) { throw '새 나무 검사 결과 없음' }
Copy-Item -LiteralPath $file.FullName -Destination $report -Force
$result = Get-Content -LiteralPath $file.FullName -Raw | ConvertFrom-Json
if (!$result.passed) { throw '나무 실루엣 판정 검사 실패' }
foreach ($index in 0..5)
{
    foreach ($state in @('On','Off'))
    {
        $file = Get-Item -LiteralPath (Join-Path $directory ($state + '-' + $index + '.png'))
        if ($file.LastWriteTimeUtc -lt $started) { throw '새 나무 화면 누락' }
        Copy-Item -LiteralPath $file.FullName -Destination $report -Force
    }
}
& $PythonExecutable (Join-Path $PSScriptRoot 'verify_tree_silhouette_pixels.py')
if ($LASTEXITCODE -ne 0) { throw '나무 실루엣 실제 픽셀 검사 실패' }
if (Select-String -LiteralPath $log -Pattern 'Fatal error:|Assertion failed:|Ensure condition failed:|Failed to compile Material' -Quiet) { throw '나무 실루엣 실행 오류' }
[pscustomobject]@{passed=$true;date=(Get-Date).ToString('s');executable_sha256=(Get-FileHash -LiteralPath $exe).Hash;checks=$result.checks.Count;captures=12;tree_instances=$result.cached_tree_instances} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $report 'execution.json') -Encoding utf8
Write-Output '나무 실루엣 판정·실제 화면 검사 통과'
