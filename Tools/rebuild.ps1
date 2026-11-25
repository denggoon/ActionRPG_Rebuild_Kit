# 여성 후보 키트를 받은 PC에서 첫 빌드와 시험장 생성을 수행한다.
param(
    [string] $EngineRoot = 'C:/Program Files/Epic Games/UE_5.8',
    [string] $Blender = 'C:/Program Files/Blender Foundation/Blender 5.2/blender.exe',
    [switch] $Package
)

$ErrorActionPreference = 'Stop'
$kit = Split-Path -Parent $PSScriptRoot
$projectDirectory = Join-Path $kit 'Project'
$project = Join-Path $projectDirectory 'ActionRPG.uproject'
$manifest = Get-Content -LiteralPath (Join-Path $kit 'Manifest.json') -Raw | ConvertFrom-Json
$light = $manifest.format -eq 'MMO_REBUILD_KIT_LIGHT'
if (!$light -and $manifest.format -ne 'MMO_REBUILD_KIT_FEMALE_PILOT') { throw '재구축 후보 키트에서 실행하세요.' }

$editor = Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
$builder = Join-Path $EngineRoot 'Engine/Build/BatchFiles/Build.bat'
$automation = Join-Path $EngineRoot 'Engine/Build/BatchFiles/RunUAT.bat'
$engineVersion = Join-Path $EngineRoot 'Engine/Build/Build.version'
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
$sdkIncludes = Join-Path ${env:ProgramFiles(x86)} 'Windows Kits/10/Include'
$missing = @()
if (!$IsWindows -or $PSVersionTable.PSVersion.Major -lt 7) { $missing += 'Windows 및 PowerShell 7 필요' }
if (!(Test-Path -LiteralPath $editor) -or !(Test-Path -LiteralPath $builder) -or !(Test-Path -LiteralPath $engineVersion))
{
    $missing += 'Unreal Engine 5.8을 설치하고 -EngineRoot를 지정하세요.'
}
else
{
    $version = Get-Content -LiteralPath $engineVersion -Raw | ConvertFrom-Json
    if ($version.MajorVersion -ne 5 -or $version.MinorVersion -ne 8) { $missing += '이 후보에는 Unreal Engine 5.8이 필요합니다.' }
}
if ($Package -and !(Test-Path -LiteralPath $automation)) { $missing += 'Unreal AutomationTool이 필요합니다.' }
if (!(Test-Path -LiteralPath $vswhere) -or !(& $vswhere -latest -products '*' -version '[17.0,18.0)' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath))
{
    $missing += 'Visual Studio 2022와 MSVC x64 C++ 빌드 도구가 필요합니다.'
}
if (!(Get-ChildItem -LiteralPath $sdkIncludes -Directory -ErrorAction SilentlyContinue | Where-Object { Test-Path -LiteralPath (Join-Path $_.FullName 'um/Windows.h') }))
{
    $missing += '호환 Windows SDK가 필요합니다.'
}
if (!(Test-Path -LiteralPath $Blender -PathType Leaf))
{
    $missing += 'Blender 5.2.1 이상을 설치하고 -Blender로 blender.exe를 지정하세요.'
}
else
{
    $versionLine = & $Blender --version | Select-Object -First 1
    if ($LASTEXITCODE -ne 0 -or $versionLine -notmatch '^Blender\s+([0-9]+\.[0-9]+\.[0-9]+)\b')
    {
        $missing += 'Blender 버전을 확인할 수 없습니다. -Blender에 blender.exe 경로를 지정하세요.'
    }
    elseif ([version]$Matches[1] -lt [version]'5.2.1')
    {
        $missing += 'Blender 5.2.1 이상이 필요합니다.'
    }
}
if ($missing.Count) { throw ("필수 프로그램이 준비되기 전에는 프로젝트를 재구축할 수 없습니다.`n" + ($missing -join "`n")) }

$parts = Join-Path $projectDirectory 'Scripts/Characters/FemaleMannequinParts.json'
& $Blender --background --factory-startup --python-exit-code 1 --python (Join-Path $PSScriptRoot 'GenerateFemaleGeometry.py') -- $parts
if ($LASTEXITCODE -ne 0 -or !(Test-Path -LiteralPath $parts)) { throw 'Blender에서 여성 파츠 생성 실패' }
if ((Get-FileHash -LiteralPath $parts).Hash -ne $manifest.female_parts_sha256) { throw '생성 파츠의 해시가 기준과 다릅니다.' }
if ($light)
{
    $atlas = Join-Path $projectDirectory 'Scripts/Characters/MannequinParts'
    & $Blender --background --factory-startup --python-exit-code 1 --python (Join-Path $PSScriptRoot 'GenerateAtlasGeometry.py') -- (Join-Path $kit 'Specification/JointFrames.json') $atlas
    if ($LASTEXITCODE -ne 0) { throw 'Blender에서 남성·주민 파츠 생성 실패' }
    foreach ($entry in $manifest.atlas_mesh_sha256.PSObject.Properties)
    {
        $part = Join-Path $atlas ($entry.Name + '.meshbin')
        if (!(Test-Path -LiteralPath $part) -or (Get-FileHash -LiteralPath $part).Hash -ne $entry.Value)
        {
            throw ('생성된 마네킹 파츠의 해시가 기준과 다릅니다. ' + $entry.Name)
        }
    }
}

& $builder ActionRPGEditor Win64 Development "-Project=$project" -WaitMutex
if ($LASTEXITCODE -ne 0) { throw '여성 후보 에디터 컴파일 실패' }

$generator = if ($light) { 'GenerateLightAssets.py' } else { 'GenerateFemale.py' }
$reportName = if ($light) { 'GeneratedKitArt.json' } else { 'GeneratedFemale.json' }
$modelReport = Join-Path $projectDirectory ('Saved/' + $reportName)
if (Test-Path -LiteralPath $modelReport) { Remove-Item -LiteralPath $modelReport }
& $editor $project -run=pythonscript "-script=$PSScriptRoot/$generator" -unattended -nullrhi -nosound
if ($LASTEXITCODE -ne 0 -or !(Test-Path -LiteralPath $modelReport)) { throw '언리얼 그래픽 에셋 생성 실패' }

$bootstrapReport = Join-Path $projectDirectory 'Saved/RebuildBootstrap.json'
if (!(Test-Path -LiteralPath $bootstrapReport) -or !(Test-Path -LiteralPath (Join-Path $projectDirectory 'Content/Levels/RebuildSandbox.umap')))
{
    & $editor $project -run=pythonscript "-script=$PSScriptRoot/bootstrap_mock.py" -unattended -nullrhi -nosound
    if ($LASTEXITCODE -ne 0 -or !(Test-Path -LiteralPath $bootstrapReport)) { throw '시험장 생성 실패' }
}

if ($Package)
{
    & $automation BuildCookRun "-project=$project" -noP4 -platform=Win64 -clientconfig=Development -build -cook -stage -pak -iostore -archive "-archivedirectory=$kit/Output" -utf8output -unattended
    if ($LASTEXITCODE -ne 0) { throw '독립 패키징 실패' }
}
