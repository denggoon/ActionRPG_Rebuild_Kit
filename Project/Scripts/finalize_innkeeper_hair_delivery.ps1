# 실제 패키지 검사와 촬영 결과를 보관하고 외부 공유용 변경 내용을 누적한다.
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$packageRoot = Join-Path $projectRoot 'Saved/InnkeeperHairMaterialPackage/Windows'
$documentationRoot = Join-Path $projectRoot 'Docs/Characters/NPCAnimation/HairRepair'
$captureRoot = Join-Path $documentationRoot 'PackageCaptures'
$geometry = Get-Content -LiteralPath (Join-Path $documentationRoot 'engine-geometry-verification.json') -Raw | ConvertFrom-Json
if (-not $geometry.passed)
{
    throw '원본 형상 비교가 통과하지 않았습니다.'
}
$reports = [ordered]@{}
foreach ($name in @('AmbientNpcs','ConsoleInput','EnhancedInput'))
{
    $report = Get-Content -LiteralPath (Join-Path $packageRoot ('MMO/Saved/' + $name + 'Verification.json')) -Raw | ConvertFrom-Json
    if (-not $report.passed)
    {
        throw ('패키지 검사 실패: ' + $name)
    }
    $reports[$name] = $report
}
New-Item -ItemType Directory -Path $captureRoot -Force | Out-Null
$captures = @()
foreach ($entry in @(@('NpcMaterials','Idle'),@('NpcWaving','Waving'),@('NpcAcknowledging','Acknowledging')))
{
    $source = Join-Path $packageRoot ('MMO/Saved/Screenshots/' + $entry[0] + '/Innkeeper.png')
    $target = Join-Path $captureRoot ($entry[1] + '.png')
    Copy-Item -LiteralPath $source -Destination $target -Force
    $captures += [pscustomobject]@{name=$entry[1];sha256=(Get-FileHash -LiteralPath $target).Hash}
}
$receipt = [pscustomobject]@{
    passed=$true
    executable_sha256=(Get-FileHash -LiteralPath (Join-Path $packageRoot 'MMO/Binaries/Win64/MMO.exe')).Hash
    geometry_preserved=$geometry.passed
    checks=$reports
    captures=$captures
}
$receipt | ConvertTo-Json -Depth 7 | Set-Content -LiteralPath (Join-Path $documentationRoot 'package-verification.json') -Encoding utf8
$engineRecordPath = Join-Path $documentationRoot 'engine-material.json'
$engineRecord = Get-Content -LiteralPath $engineRecordPath -Raw | ConvertFrom-Json
$engineRecord.status = 'verified_in_package'
$engineRecord | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath $engineRecordPath -Encoding utf8
$notesPath = Join-Path $projectRoot 'Docs/Updates/README.md'
$heading = '## 개선 — 2026.10.20 여관주인 머리 색 정리'
if (-not (Select-String -LiteralPath $notesPath -SimpleMatch $heading -Quiet))
{
    @"

$heading

- 여관주인 앞머리·옆머리에 섞인 살색과 이마·귀의 색 번짐을 전용 재질 마스크로 보정.
- 원래 머리 모양과 캐릭터 크기, UV·골격·가중치 및 대기·인사 모션 유지. 원본의 각진 실루엣은 유지.
"@ | Add-Content -LiteralPath $notesPath -Encoding utf8
}
& (Join-Path $PSScriptRoot 'sync_package_documents.ps1') -ArchiveDirectory (Split-Path -Parent $packageRoot)
Write-Output '여관주인 머리 색 보정의 패키지 검증 기록과 업데이트 노트를 저장했습니다.'
