# 상태 표시 검증을 통과한 패키지를 사용자 저장 파일을 보존하며 배포한다.
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$archiveRoot = Join-Path $root 'Saved/PresetCyclePackage'
$archive = Join-Path $archiveRoot 'Windows'
$destinationRoot = 'D:/Portfolio/UnrealProjects/Build/MMO_Unreal'
$destination = Join-Path $destinationRoot 'Windows'
$report = Join-Path $root 'Docs/InputMigration/PresetCycle'
$hash = (Get-FileHash -LiteralPath (Join-Path $archive 'MMO/Binaries/Win64/MMO.exe')).Hash
foreach ($file in @('Docs/InputMigration/PresetCycle/Verification/execution.json','Docs/HUD/PresetStatus/Verification/execution.json','Docs/CameraPresets/Verification/execution.json'))
{
    $receipt = Get-Content -LiteralPath (Join-Path $root $file) -Raw | ConvertFrom-Json
    if (!$receipt.passed -or $receipt.executable_sha256 -ne $hash)
    {
        throw ('최종 실행 파일의 순환 입력·상태 표시·카메라 검증 기록 불일치: '+$file)
    }
}
$running = @(Get-Process MMO -ErrorAction SilentlyContinue | Where-Object { $_.Path -and $_.Path.StartsWith($destination,[StringComparison]::OrdinalIgnoreCase) })
if ($running.Count -gt 0)
{
    throw '배포 게임이 실행 중이라 교체하지 않았습니다.'
}
New-Item -ItemType Directory -Path $destination,$report -Force | Out-Null
$settingsPath = Join-Path $destination 'CameraSettings.json'
$settingsHash = if (Test-Path -LiteralPath $settingsPath) { (Get-FileHash -LiteralPath $settingsPath).Hash } else { '' }
& robocopy $archive $destination /E /XD Saved /R:1 /W:1 /NFL /NDL /NJH /NJS *> (Join-Path $root 'Saved/PresetCycleDeployment.log')
if ($LASTEXITCODE -gt 7)
{
    throw '패키지 복사 실패'
}
& (Join-Path $PSScriptRoot 'sync_package_documents.ps1') -ArchiveDirectory $archiveRoot -DeploymentDirectory $destinationRoot
$files = @()
foreach ($file in (Get-ChildItem -LiteralPath $archive -Recurse -File))
{
    $relative = $file.FullName.Substring($archive.Length+1)
    if ($relative -match '(^|[\\/])Saved([\\/]|$)')
    {
        continue
    }
    $expected = (Get-FileHash -LiteralPath $file.FullName).Hash
    if ($expected -ne (Get-FileHash -LiteralPath (Join-Path $destination $relative)).Hash)
    {
        throw ('배포 파일 불일치: '+$relative)
    }
    $files += [pscustomobject]@{file=$relative;sha256=$expected;bytes=$file.Length}
}
if ($settingsHash -and $settingsHash -ne (Get-FileHash -LiteralPath $settingsPath).Hash)
{
    throw '기존 CameraSettings.json 보존 확인 실패'
}
[pscustomobject]@{passed=$true;verified_at=[DateTimeOffset]::Now.ToString('o');executable_sha256=$hash;preset_cycle=$true;files=$files} | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $report 'deployment.json') -Encoding utf8
Write-Output ('아트풍·카메라 순환 단축키 배포 및 파일 확인 완료: '+$files.Count+'개')
