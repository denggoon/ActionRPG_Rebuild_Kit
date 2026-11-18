# 검증한 날씨 패키지를 배포하고 사용자 저장 데이터는 보존한다.
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$archive = Join-Path $projectRoot 'Saved/WeatherPackage'
$source = Join-Path $archive 'Windows'
$destination = 'D:/Portfolio/UnrealProjects/Build/MMO_Unreal/Windows'
$report = Join-Path $projectRoot 'Docs/Environment/Weather/Verification'
$executable = Join-Path $source 'MMO/Binaries/Win64/MMO.exe'
$hash = (Get-FileHash -LiteralPath $executable).Hash
foreach ($receiptPath in @((Join-Path $report 'execution.json'), (Join-Path $projectRoot 'Docs/Environment/TODColorVerification/execution.json'), (Join-Path $report 'TODRegression/execution.json')))
{
    $receipt = Get-Content -LiteralPath $receiptPath -Raw | ConvertFrom-Json
    if (-not $receipt.passed -or $receipt.executable_sha256 -ne $hash)
    {
        throw ('검증한 실행 파일과 일치하지 않습니다: ' + $receiptPath)
    }
}
foreach ($name in @('results.json','runtime.json','image_checks.json'))
{
    $receipt = Get-Content -LiteralPath (Join-Path $report ('TODRegression/' + $name)) -Raw | ConvertFrom-Json
    if (-not $receipt.passed) { throw ('TOD 회귀 검사가 실패했습니다: ' + $name) }
}
if (-not (Select-String -LiteralPath (Join-Path $projectRoot 'Saved/WeatherPackageBuild.log') -SimpleMatch 'BUILD SUCCESSFUL' -Quiet))
{
    throw '날씨 패키지 빌드 성공 기록이 없습니다.'
}
if (Get-Process MMO -ErrorAction SilentlyContinue)
{
    throw '실행 중인 MMO를 종료한 뒤 배포해야 합니다.'
}
$files = @()
foreach ($file in Get-ChildItem -LiteralPath $source -Recurse -File)
{
    $relative = [IO.Path]::GetRelativePath($source, $file.FullName)
    if ($relative -match '(^|[\\/])Saved([\\/]|$)') { continue }
    $target = Join-Path $destination $relative
    New-Item -ItemType Directory -Path (Split-Path -Parent $target) -Force | Out-Null
    Copy-Item -LiteralPath $file.FullName -Destination $target -Force
    $fileHash = (Get-FileHash -LiteralPath $file.FullName).Hash
    if ($fileHash -ne (Get-FileHash -LiteralPath $target).Hash) { throw ('배포 파일 내용이 다릅니다: ' + $relative) }
    $files += [pscustomobject]@{path=$relative;sha256=$fileHash}
}
$files | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath (Join-Path $report 'deployed-files.json') -Encoding utf8
& (Join-Path $PSScriptRoot 'sync_package_documents.ps1') -ArchiveDirectory $archive -DeploymentDirectory 'D:/Portfolio/UnrealProjects/Build/MMO_Unreal'
[pscustomobject]@{passed=$true;date=(Get-Date).ToString('s');files=$files.Count;executable_sha256=$hash} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $report 'deployment.json') -Encoding utf8
Write-Output ('날씨 패키지 배포 완료: ' + $files.Count + '개 파일')
