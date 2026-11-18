# 수면과 기존 날씨·색상 검증이 같은 실행 파일을 대상으로 통과했을 때 배포한다.
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$archive = Join-Path $projectRoot 'Saved/WeatherPackage'
$source = Join-Path $archive 'Windows'
$destination = 'D:/Portfolio/UnrealProjects/Build/MMO_Unreal/Windows'
$report = Join-Path $projectRoot 'Docs/WaterInteraction/Verification'
$executable = Join-Path $source 'MMO/Binaries/Win64/MMO.exe'
$hash = (Get-FileHash -LiteralPath $executable).Hash
foreach ($receiptPath in @('Docs/WaterInteraction/Verification/execution.json','Docs/WaterInteraction/FootContact/Verification30/execution.json','Docs/WaterInteraction/FootContact/VerificationRun/execution.json','Docs/Environment/Weather/Verification/execution.json','Docs/Environment/TODColorVerification/execution.json','Docs/Environment/Weather/RainDirection/Verification/execution.json'))
{
    $receipt = Get-Content -LiteralPath (Join-Path $projectRoot $receiptPath) -Raw | ConvertFrom-Json
    if (-not $receipt.passed -or $receipt.executable_sha256 -ne $hash) { throw ('현재 패키지의 검증이 아닙니다: ' + $receiptPath) }
}
$buildLog = Join-Path $projectRoot 'Saved/WaterFootPackageBuild.log'
if (-not (Select-String -LiteralPath $buildLog -SimpleMatch 'BUILD SUCCESSFUL' -Quiet)) { throw '패키지 빌드 성공 기록 없음' }
if (-not (Select-String -LiteralPath (Join-Path $projectRoot 'Saved/WaterFootVerificationBuild.log') -SimpleMatch 'BUILD SUCCESSFUL' -Quiet)) { throw '최종 검증 코드 패키지 갱신 성공 기록 없음' }
$failures = Select-String -LiteralPath $buildLog -Pattern 'Failed to compile Material' | Where-Object { $_.Line -match 'Environment[\\/]Water|Environment[\\/]Weather|M_WaterImpact|M_WaterDroplet|M_Precipitation|M_WeatherFieldProbe|M_RainDirectionProbe' }
if ($failures) { throw '수면 또는 날씨 재질 컴파일 실패' }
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
Write-Output ('수면 반응 패키지 배포 완료: ' + $files.Count + '개 파일')
