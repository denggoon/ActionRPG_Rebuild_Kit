# 검증한 화산 충돌 패키지를 배포하고 기존 사용자 저장 데이터는 보존한다.
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$archiveRoot = Join-Path $projectRoot 'Saved/VolcanoCollisionPackage'
$archive = [IO.Path]::GetFullPath((Join-Path $archiveRoot 'Windows'))
$deploymentRoot = [IO.Path]::GetFullPath('D:/Portfolio/UnrealProjects/Build/MMO_Unreal')
$deployment = Join-Path $deploymentRoot 'Windows'
$report = Join-Path $projectRoot 'Docs/Porting/MainSet31/VolcanoCollision'
$executable = Join-Path $archive 'MMO/Binaries/Win64/MMO.exe'
$hash = (Get-FileHash -LiteralPath $executable).Hash
foreach ($case in @(@{File='Package/execution.json'; Routes=8},@{File='Package/Village/execution.json'; Routes=5}))
{
    $receipt = Get-Content -LiteralPath (Join-Path $report $case.File) -Raw | ConvertFrom-Json
    if (!$receipt.passed -or $receipt.routes -ne $case.Routes -or $receipt.executable_sha256 -ne $hash)
    {
        throw ('현재 실행 파일의 이동 검증 기록이 다릅니다: ' + $case.File)
    }
}
foreach ($name in @('verification.json','rail-verification.json'))
{
    $result = Get-Content -LiteralPath (Join-Path $report $name) -Raw | ConvertFrom-Json
    if (!$result.passed)
    {
        throw ('충돌 검사 미통과: ' + $name)
    }
}
$running = @(Get-Process MMO -ErrorAction SilentlyContinue | Where-Object { $_.Path -and $_.Path.StartsWith($deployment,[StringComparison]::OrdinalIgnoreCase) })
if ($running.Count -gt 0)
{
    throw '배포 게임이 실행 중이므로 교체하지 않았습니다.'
}
New-Item -ItemType Directory -Path $deployment -Force | Out-Null
& robocopy $archive $deployment /E /XD Saved /R:1 /W:1 /NFL /NDL /NJH /NJS *> (Join-Path $projectRoot 'Saved/VolcanoCollisionDeployment.log')
if ($LASTEXITCODE -gt 7)
{
    throw '패키지 복사 실패'
}
& (Join-Path $PSScriptRoot 'sync_package_documents.ps1') -ArchiveDirectory $archiveRoot -DeploymentDirectory $deploymentRoot
$files = @()
foreach ($file in (Get-ChildItem -LiteralPath $archive -Recurse -File))
{
    $relative = $file.FullName.Substring($archive.Length+1)
    if ($relative -match '(^|[\\/])Saved([\\/]|$)')
    {
        continue
    }
    $expected = (Get-FileHash -LiteralPath $file.FullName).Hash
    if ($expected -ne (Get-FileHash -LiteralPath (Join-Path $deployment $relative)).Hash)
    {
        throw ('배포 파일 불일치: ' + $relative)
    }
    $files += [pscustomobject]@{file=$relative;sha256=$expected;bytes=$file.Length}
}
[pscustomobject]@{passed=$true;verified_at=[DateTimeOffset]::Now.ToString('o');executable_sha256=$hash;volcano_routes=8;village_routes=5;files=$files} | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $report 'deployment.json') -Encoding utf8
Write-Output ('화산 충돌 패키지 배포 및 해시 확인 완료: ' + $files.Count + '개')
