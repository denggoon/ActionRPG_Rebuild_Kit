# 검증한 패키지를 배포하고 기존 사용자 저장 데이터와 업데이트 기록을 보존한다.
$ErrorActionPreference = 'Stop'
$projectDirectory = Split-Path -Parent $PSScriptRoot
$sourceDirectory = Join-Path $projectDirectory 'Saved/CameraOcclusionPackage/Windows'
$destinationDirectory = 'D:/Portfolio/UnrealProjects/Build/MMO_Unreal/Windows'
$reportDirectory = Join-Path $projectDirectory 'Docs/CameraOcclusion/Verification'
$receipt = Get-Content -LiteralPath (Join-Path $reportDirectory 'package-verification.json') -Raw | ConvertFrom-Json
$executable = Join-Path $sourceDirectory 'MMO/Binaries/Win64/MMO.exe'
if (-not $receipt.passed -or $receipt.executable_sha256 -ne (Get-FileHash -LiteralPath $executable).Hash)
{
    throw '검증한 패키지와 배포 대상이 일치하지 않습니다.'
}
if (-not (Select-String -LiteralPath (Join-Path $projectDirectory 'Saved/CameraOcclusionPackageBuild.log') -SimpleMatch 'BUILD SUCCESSFUL' -Quiet))
{
    throw '패키지 빌드 성공 기록이 없습니다.'
}
New-Item -ItemType Directory -Path $destinationDirectory -Force | Out-Null
$copied = @()
foreach ($file in Get-ChildItem -LiteralPath $sourceDirectory -Recurse -File)
{
    $relative = [IO.Path]::GetRelativePath($sourceDirectory, $file.FullName)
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
        throw ('배포 파일 내용이 다릅니다: ' + $relative)
    }
    $copied += [pscustomobject]@{path=$relative;sha256=$hash}
}
$notesPath = Join-Path $projectDirectory 'Docs/Updates/README.md'
$heading = '## 수정 — 2026.10.22 PC 실루엣 안정화와 설정·조작 UI'
if (-not (Select-String -LiteralPath $notesPath -SimpleMatch $heading -Quiet))
{
    @"

$heading

- PC가 구조물에 가리지 않았는데 노란 점·테두리가 나타나던 실루엣 처리 수정. 실제 구조물 가림에서만 후처리를 적용하고 인스턴스 식생과 근접 접촉을 구분.
- 실루엣 경계 픽셀과 거리별 깊이 오차를 거르고, 짧은 가림·해제의 반복에 표시가 점멸하지 않도록 전환 처리. 추가 정밀 조회는 초당 10회로 제한하며 전역 안티앨리어싱과 TOD 스텐실 설정은 유지.
- 카메라 설정을 상단의 카메라 설정·환경 TOD·그래픽 설정 버튼으로 여는 방식으로 통일. 기존 왼쪽 손잡이를 제거하고 패널 내부 닫기 버튼 제공.
- 세로 화면에도 설정 버튼 세 개를 상단에 표시하고, 방향 전환 버튼은 메뉴 왼쪽에 배치. 가로 방향 전환 버튼은 우측 상단 메뉴 그룹으로 이동.
- 가로 조이스틱을 채팅창 위로 내리고 기존보다 20% 확대. 가로 공격 버튼도 같은 비율로 확대하고 자동전투 버튼과의 간격 조정. 기존 키보드 조작과 스크린샷 모드는 유지.
"@ | Add-Content -LiteralPath $notesPath -Encoding utf8
}

$deployedNotes = 'D:/Portfolio/UnrealProjects/Build/MMO_Unreal/README.md'
& (Join-Path $PSScriptRoot 'sync_package_documents.ps1') -ArchiveDirectory (Split-Path -Parent $sourceDirectory) -DeploymentDirectory 'D:/Portfolio/UnrealProjects/Build/MMO_Unreal'
if ((Get-FileHash -LiteralPath $notesPath).Hash -ne (Get-FileHash -LiteralPath $deployedNotes).Hash)
{
    throw '업데이트 노트 내용이 다릅니다.'
}
$copied | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath (Join-Path $reportDirectory 'deployed-files.json') -Encoding utf8
Write-Output ('배포 완료: ' + $copied.Count + '개 파일, 업데이트 노트 반영')
