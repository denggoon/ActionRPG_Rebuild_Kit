# 현재 가드 검사와 카메라 회귀를 통과한 파일만 배포한다.
param([string] $ArchiveDirectory = '', [string] $ReportDirectory = '', [string] $BuildLog = '', [int] $MinimumChecks = 30)
$ErrorActionPreference = 'Stop' 
$projectRoot = Split-Path -Parent $PSScriptRoot
$archive = if ($ArchiveDirectory) { $ArchiveDirectory } else { Join-Path $projectRoot 'Saved/MainSet31Package' }
$source = Join-Path $archive 'Windows'
$destination = 'D:/Portfolio/UnrealProjects/Build/MMO_Unreal/Windows'
$report = if ($ReportDirectory) { $ReportDirectory } else { Join-Path $projectRoot 'Docs/Porting/MainSet31/Verification/Guard' }
$buildReceipt = if ($BuildLog) { $BuildLog } else { Join-Path $projectRoot 'Saved/MainSet31PackageBuild.log' }
$exe = Join-Path $source 'MMO/Binaries/Win64/MMO.exe'
$hash = (Get-FileHash -LiteralPath $exe).Hash
$systems = Get-Content -LiteralPath (Join-Path $projectRoot 'Docs/Porting/MainSet31/Verification/systems-execution.json') -Raw | ConvertFrom-Json
if (!$systems.passed -or $systems.executable_sha256 -ne $hash) { throw '새 배경의 환경·지도·조작 검증 기록이 없습니다.' }
$preservation = Get-Content -LiteralPath (Join-Path $projectRoot 'Docs/Porting/MainSet31/file-preservation.json') -Raw | ConvertFrom-Json
if (!$preservation.previous_map_preserved -or $preservation.source_files_changed.Count -ne 0) { throw '원본과 이전 레벨의 보존 검사 실패' }
$receipt = Get-Content -LiteralPath (Join-Path $report 'execution.json') -Raw | ConvertFrom-Json
if (!$receipt.passed -or $receipt.executable_sha256 -ne $hash -or $receipt.checks -lt $MinimumChecks) { throw '현재 가드 패키지 검증 기록 없음' }
$camera = Get-Content -LiteralPath (Join-Path $projectRoot 'Docs/CameraPresets/DragLockVerification/execution.json') -Raw | ConvertFrom-Json
if (!$camera.passed -or $camera.executable_sha256 -ne $hash) { throw '현재 패키지의 카메라 회귀 기록 없음' }
if (!(Select-String -LiteralPath $buildReceipt -SimpleMatch 'BUILD SUCCESSFUL' -Quiet)) { throw '패키지 성공 기록 없음' }
if (Get-Process MMO -ErrorAction SilentlyContinue) { throw '실행 중인 MMO가 있어 배포 파일을 교체할 수 없습니다.' }
$files = @()
foreach ($file in Get-ChildItem -LiteralPath $source -Recurse -File)
{
    $relative = [IO.Path]::GetRelativePath($source,$file.FullName)
    if ($relative -match '(^|[\\/])Saved([\\/]|$)') { continue }
    $target = Join-Path $destination $relative
    New-Item -ItemType Directory -Path (Split-Path -Parent $target) -Force | Out-Null
    Copy-Item -LiteralPath $file.FullName -Destination $target -Force
    $fileHash = (Get-FileHash -LiteralPath $file.FullName).Hash
    if ($fileHash -ne (Get-FileHash -LiteralPath $target).Hash) { throw ('배포 파일 불일치: ' + $relative) }
    $files += [pscustomobject]@{path=$relative;sha256=$fileHash}
}
$files | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath (Join-Path $report 'deployed-files.json') -Encoding utf8
& (Join-Path $PSScriptRoot 'sync_package_documents.ps1') -ArchiveDirectory $archive -DeploymentDirectory 'D:/Portfolio/UnrealProjects/Build/MMO_Unreal'
[pscustomobject]@{passed=$true;date=(Get-Date).ToString('s');files=$files.Count;executable_sha256=$hash} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $report 'deployment.json') -Encoding utf8
Write-Output 'MainSet31 배경 패키지 배포 완료'
