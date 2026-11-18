# 검증된 패키지를 배포하고 사용자 저장 데이터는 유지한다.
param([string] $PackageDirectory = '')
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
if ([string]::IsNullOrWhiteSpace($PackageDirectory))
{
    $PackageDirectory = Join-Path $projectRoot 'Saved/QuestPackage/Windows'
}
$archive = [System.IO.Path]::GetFullPath($PackageDirectory)
$deployment = [System.IO.Path]::GetFullPath('D:/Portfolio/UnrealProjects/Build/MMO_Unreal/Windows')
$reportRoot = Join-Path $projectRoot 'Docs/Porting/MainSet14'
foreach ($name in @('Training','Dodge','Targeting','DirectionalDamage','Quest','QuestRestore','IdleReturn','AmbientNpcs','ConsoleInput','EnhancedInput'))
{
    $verification = Get-Content -LiteralPath (Join-Path $reportRoot ('Verification/' + $name + 'Verification.json')) -Raw | ConvertFrom-Json
    if (-not $verification.passed)
    {
        throw ('검증 실패: ' + $name)
    }
    if ($name -eq 'AmbientNpcs' -and $verification.checks -lt 196)
    {
        throw '주민 재질 및 인사 시간 검사가 포함되지 않아 배포할 수 없음'
    }
}
$gameExecutableHash = (Get-FileHash -LiteralPath (Join-Path $archive 'MMO/Binaries/Win64/MMO.exe')).Hash
foreach ($name in @('ConsoleInput','EnhancedInput'))
{
    $receipt = Get-Content -LiteralPath (Join-Path $reportRoot ('Verification/' + $name + 'Execution.json')) -Raw | ConvertFrom-Json
    if (-not $receipt.passed -or $receipt.executable_sha256 -ne $gameExecutableHash)
    {
        throw ('현재 실행 파일의 입력 검증 기록이 없음: ' + $name)
    }
}
New-Item -ItemType Directory -Path $deployment -Force | Out-Null
& robocopy $archive $deployment /E /XD Saved /R:1 /W:1 /NFL /NDL /NJH /NJS *> (Join-Path $projectRoot 'Saved/Logs/MainSet14Deployment.log')
if ($LASTEXITCODE -gt 7)
{
    throw '패키지 복사 실패'
}
$deploymentRoot = Split-Path -Parent $deployment
& (Join-Path $PSScriptRoot 'sync_package_documents.ps1') -ArchiveDirectory (Split-Path -Parent $archive) -DeploymentDirectory $deploymentRoot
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
        throw ('배포 파일 일치 확인 실패: ' + $relative)
    }
    $files += [pscustomobject]@{ file = $relative; sha256 = $expected; bytes = $file.Length }
}
foreach ($name in @('README.md','IMPLEMENTATION_PROMPTS.md'))
{
    $source = if ($name -eq 'README.md') { Join-Path $projectRoot 'Docs/Updates/README.md' } else { Join-Path $projectRoot 'Docs/IMPLEMENTATION_PROMPTS.md' }
    if ((Get-FileHash -LiteralPath $source).Hash -ne (Get-FileHash -LiteralPath (Join-Path $deploymentRoot $name)).Hash)
    {
        throw ('문서 동기화 실패: ' + $name)
    }
}
[pscustomobject]@{ map = '/Game/Levels/MainSet14_MMO'; matched_files = $files.Count; files = $files } | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $reportRoot 'deployment.json') -Encoding utf8
Write-Output ('배포 및 파일 일치 확인 완료: ' + $files.Count + '개')
exit 0


