# 검증한 파일만 배포하고 사용자 설정·기존 업데이트 기록은 보존한다.
param([string] $BuildLog = 'Saved/GraphicsSettingsPackageBuildFinal.log')
$ErrorActionPreference = 'Stop'
$projectDirectory = Split-Path -Parent $PSScriptRoot
$packageDirectory = Join-Path $projectDirectory 'Saved/GraphicsSettingsPackage/Windows'
$destinationDirectory = 'D:/Portfolio/UnrealProjects/Build/MMO_Unreal/Windows'
$receiptPath = Join-Path $projectDirectory 'Docs/Graphics/Verification/package-verification.json'
$receipt = Get-Content -LiteralPath $receiptPath -Raw | ConvertFrom-Json
if (-not $receipt.passed -or $receipt.executable_sha256 -ne (Get-FileHash -LiteralPath (Join-Path $packageDirectory 'MMO/Binaries/Win64/MMO.exe')).Hash)
{
    throw '검증한 패키지와 배포할 실행 파일이 일치하지 않습니다.'
}
if (-not (Select-String -LiteralPath (Join-Path $projectDirectory $BuildLog) -SimpleMatch 'BUILD SUCCESSFUL' -Quiet))
{
    throw '최종 패키지 빌드 성공 기록이 없습니다.'
}
New-Item -ItemType Directory -Path $destinationDirectory -Force | Out-Null
$copied = @()
foreach ($file in Get-ChildItem -LiteralPath $packageDirectory -Recurse -File)
{
    $relative = [System.IO.Path]::GetRelativePath($packageDirectory, $file.FullName)
    if ($relative -match '(^|[\\/])Saved([\\/]|$)')
    {
        continue
    }
    $target = Join-Path $destinationDirectory $relative
    New-Item -ItemType Directory -Path (Split-Path -Parent $target) -Force | Out-Null
    Copy-Item -LiteralPath $file.FullName -Destination $target -Force
    $hash = (Get-FileHash -LiteralPath $file.FullName).Hash
    if ($hash -ne (Get-FileHash -LiteralPath $target).Hash)
    {
        throw ('배포 파일의 내용이 다릅니다: ' + $relative)
    }
    $copied += [pscustomobject]@{path=$relative;sha256=$hash}
}
$notesPath = Join-Path $projectDirectory 'Docs/Updates/README.md'
$heading = '## 추가 — 2026.10.20 기획자용 그래픽 설정'
if (-not (Select-String -LiteralPath $notesPath -SimpleMatch $heading -Quiet))
{
    @"

$heading

- 화면 위쪽 ‘그래픽 설정’에서 색감·명암/카툰·질감/효과의 세부 항목 19개를 조정. 밝기·대비·채도, 색온도·색조, 암부·밝은 부분, 카툰 강도, 서윤 재질 음영·테두리 빛, 빛 번짐·입자·선명도·주변부 어둡기와 수채화 지면 선택 제공.
- 원본·젤다풍·마비노기 모바일풍·트오세풍의 세부 조정값을 각각 유지. 스타일을 왕복하거나 패널을 닫아도 값이 남으며 정상 종료 후 다음 실행에서도 B 조정값 복원.
- A 패키지 기본/B 조정값 비교, 네 스타일 설정의 JSON 내보내기·불러오기, B 전체 초기화와 한 단계 되돌리기 지원. 패키지 기본값 자체는 변경되지 않음.
- 미사용 셰이더 매개변수를 실제 화면에 연결하고 기존 기본 표현은 유지. 원본 스타일의 서윤 전용 카툰 항목과 해당 지형이 없는 레벨의 수채화 지면 항목은 비활성화.
- 비교 중 시각 고정과 기존 TOD 연출 병행. 메시 형상·크기·UV·골격·애니메이션은 유지. UI 완전 제외 모드는 이번 추가 범위에 포함하지 않음.
"@ | Add-Content -LiteralPath $notesPath -Encoding utf8
}
& (Join-Path $PSScriptRoot 'sync_package_documents.ps1') -ArchiveDirectory (Split-Path -Parent $packageDirectory) -DeploymentDirectory 'D:/Portfolio/UnrealProjects/Build/MMO_Unreal'
$copied | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath (Join-Path $projectDirectory 'Docs/Graphics/Verification/deployed-files.json') -Encoding utf8
if ((Get-FileHash -LiteralPath $notesPath).Hash -ne (Get-FileHash -LiteralPath 'D:/Portfolio/UnrealProjects/Build/MMO_Unreal/README.md').Hash)
{
    throw '업데이트 노트가 일치하지 않습니다.'
}
Write-Output ('배포 완료: 검증한 파일 ' + $copied.Count + '개, 업데이트 노트 동기화 완료')
