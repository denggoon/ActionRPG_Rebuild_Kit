# 같은 패키지의 지도·카메라·수면 검증을 확인하고 배포한다.
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$archive = Join-Path $projectRoot 'Saved/MapPackage'
$source = Join-Path $archive 'Windows'
$destination = 'D:/Portfolio/UnrealProjects/Build/MMO_Unreal/Windows'
$report = Join-Path $projectRoot 'Docs/WorldMap/Verification'
$executable = Join-Path $source 'MMO/Binaries/Win64/MMO.exe'
$hash = (Get-FileHash -LiteralPath $executable).Hash
foreach ($receiptPath in @('Docs/WorldMap/Verification/execution.json','Docs/CameraPresets/Verification/execution.json','Docs/WaterInteraction/Verification/execution.json'))
{
    $receipt = Get-Content -LiteralPath (Join-Path $projectRoot $receiptPath) -Raw | ConvertFrom-Json
    if (-not $receipt.passed -or $receipt.executable_sha256 -ne $hash) { throw ('현재 패키지의 검증이 아닙니다: ' + $receiptPath) }
}
$regression = Get-Content -LiteralPath (Join-Path $projectRoot 'Docs/WorldMap/Regression/execution.json') -Raw | ConvertFrom-Json
if (!$regression.map_compatibility_passed -or $regression.executable_sha256 -ne $hash) { throw '지도 도움말·촬영 입력 확인 기록 없음' }
foreach ($logName in @('MapPackageBuild.log','MapVerificationBuild.log'))
{
    if (-not (Select-String -LiteralPath (Join-Path $projectRoot ('Saved/' + $logName)) -SimpleMatch 'BUILD SUCCESSFUL' -Quiet)) { throw ('패키지 빌드 성공 기록 없음: ' + $logName) }
}
$failures = Select-String -LiteralPath (Join-Path $projectRoot 'Saved/MapPackageBuild.log') -Pattern 'Failed to compile Material' | Where-Object { $_.Line -match 'UI[\\/]Maps|M_Minimap|M_MapWater' }
if ($failures) { throw '지도 재질 컴파일 실패' }
if (Get-Process MMO -ErrorAction SilentlyContinue) { throw '실행 중인 MMO가 있습니다.' }
$files = @()
foreach ($file in Get-ChildItem -LiteralPath $source -Recurse -File)
{
    $relative = [IO.Path]::GetRelativePath($source, $file.FullName)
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
Write-Output ('미니맵·월드맵 패키지 배포 완료: ' + $files.Count + '개 파일')
