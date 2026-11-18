# 원본 프로젝트를 요구하지 않는 외부 환경용 빌드·시험장 생성 진입점이다.
param(
    [string] $EngineRoot = 'C:/Program Files/Epic Games/UE_5.8',
    [switch] $Package
)
$ErrorActionPreference = 'Stop'
$kit = Split-Path -Parent $PSScriptRoot
$project = Join-Path $kit 'Project/MMO.uproject'
if (!(Test-Path -LiteralPath (Join-Path $kit 'Manifest.json')))
{
    throw '재구축 키트 관리 표식이 없습니다.'
}
$builder = Join-Path $EngineRoot 'Engine/Build/BatchFiles/Build.bat'
$editor = Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
if (!(Test-Path -LiteralPath $builder) -or !(Test-Path -LiteralPath $editor))
{
    throw 'Unreal Engine 5.8 설치 경로를 -EngineRoot로 지정하세요.'
}
& $builder MMOEditor Win64 Development "-Project=$project" -WaitMutex
if ($LASTEXITCODE -ne 0) { throw '독립 프로젝트 에디터 컴파일 실패' }
$bootstrapReport = Join-Path $kit 'Project/Saved/RebuildBootstrap.json'
if (!(Test-Path -LiteralPath $bootstrapReport))
{
    & $editor $project -run=pythonscript "-script=$PSScriptRoot/bootstrap_mock.py" -unattended -nullrhi -nosound
    if ($LASTEXITCODE -ne 0) { throw '시험장 생성 실패' }
}
if ($Package)
{
    & (Join-Path $EngineRoot 'Engine/Build/BatchFiles/RunUAT.bat') BuildCookRun "-project=$project" -noP4 -platform=Win64 -clientconfig=Development -build -cook -stage -pak -iostore -archive "-archivedirectory=$kit/Output" -utf8output -unattended
    if ($LASTEXITCODE -ne 0) { throw '독립 패키징 실패' }
}
