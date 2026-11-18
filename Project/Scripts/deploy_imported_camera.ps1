# 첨부 수치와 카메라 회귀 검사를 통과한 패키지만 배포한다.
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$archiveRoot=Join-Path $root 'Saved/ImportedCameraPackage'
$archive=Join-Path $archiveRoot 'Windows'
$destinationRoot='D:/Portfolio/UnrealProjects/Build/MMO_Unreal'
$destination=Join-Path $destinationRoot 'Windows'
$report=Join-Path $root 'Docs/CameraPresets/Imported20261102'
$hash=(Get-FileHash -LiteralPath (Join-Path $archive 'MMO/Binaries/Win64/MMO.exe')).Hash
foreach ($file in @('Docs/CameraPresets/Verification/execution.json','Docs/CameraPresets/DragLockVerification/execution.json'))
{
    $receipt=Get-Content -LiteralPath (Join-Path $root $file) -Raw | ConvertFrom-Json
    if (!$receipt.passed -or $receipt.executable_sha256 -ne $hash)
    {
        throw ('최종 실행 파일의 카메라 검증 기록 불일치: '+$file)
    }
    Copy-Item -LiteralPath (Join-Path $root $file) -Destination (Join-Path $report $(if ($file -like '*DragLock*') { 'drag-execution.json' } else { 'preset-execution.json' })) -Force
}
$running=@(Get-Process MMO -ErrorAction SilentlyContinue | Where-Object { $_.Path -and $_.Path.StartsWith($destination,[StringComparison]::OrdinalIgnoreCase) })
if ($running.Count -gt 0)
{
    throw '배포 게임이 실행 중이라 교체하지 않았습니다.'
}
New-Item -ItemType Directory -Path $destination -Force | Out-Null
& robocopy $archive $destination /E /XD Saved /R:1 /W:1 /NFL /NDL /NJH /NJS *> (Join-Path $root 'Saved/ImportedCameraDeployment.log')
if ($LASTEXITCODE -gt 7)
{
    throw '패키지 복사 실패'
}
& (Join-Path $PSScriptRoot 'sync_package_documents.ps1') -ArchiveDirectory $archiveRoot -DeploymentDirectory $destinationRoot
$files=@()
foreach ($file in (Get-ChildItem -LiteralPath $archive -Recurse -File))
{
    $relative=$file.FullName.Substring($archive.Length+1)
    if ($relative -match '(^|[\\/])Saved([\\/]|$)')
    {
        continue
    }
    $expected=(Get-FileHash -LiteralPath $file.FullName).Hash
    if ($expected -ne (Get-FileHash -LiteralPath (Join-Path $destination $relative)).Hash)
    {
        throw ('배포 파일 불일치: '+$relative)
    }
    $files += [pscustomobject]@{file=$relative;sha256=$expected;bytes=$file.Length}
}
$source=Get-Content -LiteralPath (Join-Path $report 'source.json') -Raw | ConvertFrom-Json
if ($source.sha256 -ne (Get-FileHash -LiteralPath (Join-Path $destination 'CameraSettings.json')).Hash)
{
    throw '전달받은 원본 CameraSettings.json 보존 확인 실패'
}
[pscustomobject]@{passed=$true;verified_at=[DateTimeOffset]::Now.ToString('o');executable_sha256=$hash;preset=$source.preset_name;settings=75;files=$files} | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $report 'deployment.json') -Encoding utf8
Write-Output ('새 기본 카메라 배포 및 파일 확인 완료: '+$files.Count+'개')
