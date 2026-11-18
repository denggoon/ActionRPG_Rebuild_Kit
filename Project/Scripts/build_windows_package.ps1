# -SkipCook은 에셋과 UPROPERTY 등 직렬화 구조가 이전 쿠킹 이후 바뀌지 않았을 때만 사용한다.
param(
    [string] $ArchiveDirectory = '',
    [switch] $SkipCook,
    [switch] $SkipEditorBuild,
    [ValidatePattern('^[A-Za-z0-9_]+$')] [string[]] $DisabledCookPlugins = @()
)

$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$engineRoot = 'C:/Program Files/Epic Games/UE_5.8'
$appLocalDirectory = Join-Path $engineRoot 'Engine/Binaries/ThirdParty/AppLocalDependencies'
$traceDirectory = Join-Path $env:LOCALAPPDATA 'UnrealBuildTool'
$probeName = 'MMO-access-probe-' + [guid]::NewGuid().ToString('N')
$probePath = Join-Path $traceDirectory $probeName
$movedProbePath = $probePath + '.moved'

try
{
    # UBT는 명령줄 로그 설정을 읽기 전에 추적 로그를 백업한다.
    New-Item -ItemType Directory -Path $traceDirectory -Force | Out-Null
    [System.IO.File]::WriteAllText($probePath, 'MMO 빌드 권한 확인')
    [System.IO.File]::Move($probePath, $movedProbePath)
    Remove-Item -LiteralPath $movedProbePath
}
catch
{
    Write-Error "빌드 도구 로그 폴더의 쓰기·이동 권한이 없습니다: $traceDirectory. 이 경로 접근을 허용하는 실행 권한으로 다시 실행하세요. dotnet은 실행하지 않았습니다."
    exit 1
}

if ([string]::IsNullOrWhiteSpace($ArchiveDirectory))
{
    $ArchiveDirectory = Join-Path $projectRoot 'Saved/QuestPackage'
}

$uatArguments = @(
    'BuildCookRun', "-project=$projectRoot/MMO.uproject", '-noP4', '-platform=Win64',
    '-clientconfig=Development', '-build', '-stage', '-pak', '-iostore', '-archive',
    "-archivedirectory=$ArchiveDirectory", "-applocaldirectory=$appLocalDirectory", '-utf8output', '-unattended'
)
# 설치된 편집기 플러그인의 불일치를 프로젝트 설정 변경 없이 이번 쿠킹에만 제외한다.
if ($DisabledCookPlugins.Count -gt 0)
{
    $uatArguments += ('-AdditionalCookerOptions=-DisablePlugins=' + ($DisabledCookPlugins -join ','))
}
if ($SkipEditorBuild)
{
    # 에셋의 직렬화 구조가 같을 때 열린 에디터 모듈을 갱신하지 않고 게임만 빌드한다.
    $uatArguments += '-nocompileeditor'
}
foreach ($runtimeFile in @('msvcp140.dll', 'vcruntime140.dll', 'vcruntime140_1.dll'))
{
    if (-not (Test-Path -LiteralPath (Join-Path $appLocalDirectory ('Win64/x64/Microsoft.VC.CRT/' + $runtimeFile))))
    {
        throw "패키지에 포함할 필수 실행 DLL이 없습니다: $runtimeFile"
    }
}
if ($SkipCook)
{
    $uatArguments += '-skipcook'
}
else
{
    $uatArguments += '-cook'
}

# 엔진 제공 진입점이 자체 .NET SDK를 선택하므로 시스템 SDK를 바꾸지 않는다.
$rebuildSourceStamp = ''
try
{
    $rebuildSourceStamp = & python (Join-Path $PSScriptRoot 'RebuildKit/export_kit.py') --fingerprint
    if ($LASTEXITCODE -ne 0)
    {
        throw '시작 지문 생성 실패'
    }
}
catch
{
    $rebuildSourceStamp = ''
    Write-Warning '재구축용 시작 지문을 기록하지 못했습니다. 게임 빌드는 계속합니다.'
}
& "$engineRoot/Engine/Build/BatchFiles/RunUAT.bat" @uatArguments
$buildExit = $LASTEXITCODE
if ($buildExit -ne 0)
{
    exit $buildExit
}
foreach ($runtimeFile in @('msvcp140.dll', 'vcruntime140.dll', 'vcruntime140_1.dll'))
{
    if (-not (Test-Path -LiteralPath (Join-Path $ArchiveDirectory ('Windows/MMO/Binaries/Win64/' + $runtimeFile))))
    {
        throw "완성된 패키지에 필수 실행 DLL이 누락됐습니다: $runtimeFile"
    }
}
# 빌드에 성공했을 때만 보관본 문서를 복사한다.
& (Join-Path $PSScriptRoot 'sync_package_documents.ps1') -ArchiveDirectory $ArchiveDirectory
# 키트 작성 실패는 완성된 게임 패키지의 성공을 취소하지 않는다.
try
{
    if (!$rebuildSourceStamp)
    {
        throw '빌드 시작 지문이 없어 이번 패키지 키트 생성을 생략합니다.'
    }
    & (Join-Path $PSScriptRoot 'update_rebuild_kit.ps1') -ArchiveDirectory $ArchiveDirectory -EngineRoot $engineRoot -ExpectedSourceStamp $rebuildSourceStamp
}
catch
{
    Write-Warning ('게임 패키지는 완성됐지만 재구축 키트는 갱신하지 못했습니다: ' + $_.Exception.Message)
}
exit 0
