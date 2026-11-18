# 검증된 충돌 수정 패키지를 배포하고 기존 사용자 저장 파일은 유지한다.
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$archiveRoot = Join-Path $projectRoot 'Saved/Main31CollisionPackage'
$archive = [IO.Path]::GetFullPath((Join-Path $archiveRoot 'Windows'))
$deploymentRoot = [IO.Path]::GetFullPath('D:/Portfolio/UnrealProjects/Build/MMO_Unreal')
$deployment = Join-Path $deploymentRoot 'Windows'
$report = Join-Path $projectRoot 'Docs/Porting/MainSet31/CollisionAudit'
$executable = Join-Path $archive 'MMO/Binaries/Win64/MMO.exe'
$receipt = Get-Content -LiteralPath (Join-Path $report 'Package/execution.json') -Raw | ConvertFrom-Json
$actualCapsule = Get-Content -LiteralPath (Join-Path $report 'Repaired/ActualCapsule/verification.json') -Raw | ConvertFrom-Json
if (!$receipt.passed -or !$actualCapsule.passed -or $receipt.routes -ne 5 -or $receipt.executable_sha256 -ne (Get-FileHash -LiteralPath $executable).Hash)
{
    throw '현재 패키지의 충돌·실제 이동 검증 기록이 일치하지 않습니다.'
}
$running = @(Get-Process MMO -ErrorAction SilentlyContinue | Where-Object { $_.Path -and $_.Path.StartsWith($deployment, [StringComparison]::OrdinalIgnoreCase) })
if ($running.Count -gt 0)
{
    throw '기존 배포 게임이 실행 중이므로 교체하지 않았습니다.'
}
New-Item -ItemType Directory -Path $deployment -Force | Out-Null
& robocopy $archive $deployment /E /XD Saved /R:1 /W:1 /NFL /NDL /NJH /NJS *> (Join-Path $projectRoot 'Saved/Main31CollisionDeployment.log')
if ($LASTEXITCODE -gt 7)
{
    throw '패키지 복사 실패'
}
& (Join-Path $PSScriptRoot 'sync_package_documents.ps1') -ArchiveDirectory $archiveRoot -DeploymentDirectory $deploymentRoot
$files = @()
foreach ($file in (Get-ChildItem -LiteralPath $archive -Recurse -File))
{
    $relative = $file.FullName.Substring($archive.Length + 1)
    if ($relative -match '(^|[\\/])Saved([\\/]|$)')
    {
        continue
    }
    $target = Join-Path $deployment $relative
    $expected = (Get-FileHash -LiteralPath $file.FullName).Hash
    if ($expected -ne (Get-FileHash -LiteralPath $target).Hash)
    {
        throw ('배포 파일 불일치: ' + $relative)
    }
    $files += [pscustomobject]@{file=$relative;sha256=$expected;bytes=$file.Length}
}
[pscustomobject]@{passed=$true;verified_at=[DateTimeOffset]::Now.ToString('o');executable_sha256=$receipt.executable_sha256;routes=5;files=$files} | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $report 'deployment.json') -Encoding utf8
Write-Output ('충돌 수정 배포 및 해시 확인 완료: ' + $files.Count + '개')
