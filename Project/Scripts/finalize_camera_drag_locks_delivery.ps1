# 우클릭 카메라 축 잠금 검증을 통과한 패키지와 문서를 배포한다.
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$archive = Join-Path $projectRoot 'Saved/CameraDragLocksPackage'
$source = Join-Path $archive 'Windows'
$destination = 'D:/Portfolio/UnrealProjects/Build/MMO_Unreal/Windows'
$report = Join-Path $projectRoot 'Docs/CameraPresets/DragLockVerification'
$exe = Join-Path $source 'MMO/Binaries/Win64/MMO.exe'
$hash = (Get-FileHash -LiteralPath $exe).Hash
$receipt = Get-Content -LiteralPath (Join-Path $report 'execution.json') -Raw | ConvertFrom-Json
if (!$receipt.passed -or $receipt.executable_sha256 -ne $hash) { throw '현재 기본값 패키지 검증 기록 없음' }
$cameraReceipt = Get-Content -LiteralPath (Join-Path $projectRoot 'Docs/CameraPresets/Verification/execution.json') -Raw | ConvertFrom-Json
if (!$cameraReceipt.passed -or $cameraReceipt.executable_sha256 -ne $hash) { throw '현재 패키지 카메라 회귀 검증 기록 없음' }
$mapReceipt = Get-Content -LiteralPath (Join-Path $projectRoot 'Docs/WorldMap/Verification/execution.json') -Raw | ConvertFrom-Json
if (!$mapReceipt.passed -or $mapReceipt.executable_sha256 -ne $hash) { throw '현재 패키지 지도 회귀 검증 기록 없음' }
if (!(Select-String -LiteralPath (Join-Path $projectRoot 'Saved/CameraDragLocksPackageBuild.log') -SimpleMatch 'BUILD SUCCESSFUL' -Quiet)) { throw '패키지 성공 기록 없음' }
if (Get-Process MMO -ErrorAction SilentlyContinue) { throw '실행 중인 MMO가 있습니다.' }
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
$files | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath (Join-Path $report 'drag-lock-deployed-files.json') -Encoding utf8
& (Join-Path $PSScriptRoot 'sync_package_documents.ps1') -ArchiveDirectory $archive -DeploymentDirectory 'D:/Portfolio/UnrealProjects/Build/MMO_Unreal'
[pscustomobject]@{passed=$true;date=(Get-Date).ToString('s');files=$files.Count;executable_sha256=$hash} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $report 'drag-lock-deployment.json') -Encoding utf8
Write-Output '우클릭 카메라 축 잠금 패키지 배포 완료'
