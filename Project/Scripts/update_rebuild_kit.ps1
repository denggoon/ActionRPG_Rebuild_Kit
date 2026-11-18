# 빌드와 분리된 자료 생성이다. 원본 에셋은 읽기만 하며 실패를 게임 실패로 바꾸지 않는다.
param(
    [string] $OutputDirectory = 'D:/Portfolio/UnrealProjects/MMO_REBUILD_KIT',
    [string] $ArchiveDirectory = '',
    [string] $EngineRoot = 'C:/Program Files/Epic Games/UE_5.8',
    [string] $ExpectedSourceStamp = '',
    [switch] $ReuseAudit
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$editor = Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
if (!$ReuseAudit)
{
    & $editor (Join-Path $root 'MMO.uproject') -run=pythonscript "-script=$PSScriptRoot/RebuildKit/audit_all.py" -unattended -nullrhi -nosound '-DisablePlugins=Fab,Tripo3DUEBridge' "-abslog=$root/Saved/RebuildKitAudit.log" *> (Join-Path $root 'Saved/RebuildKitAuditConsole.log')
    if ($LASTEXITCODE -ne 0)
    {
        throw '재구축 에셋 조사 실패. 기존 키트와 게임 패키지는 유지됩니다. Saved/RebuildKitAudit.log를 확인하세요.'
    }
}
$arguments = @((Join-Path $PSScriptRoot 'RebuildKit/export_kit.py'), '--output', $OutputDirectory, '--engine-root', $EngineRoot)
if ($ArchiveDirectory)
{
    $arguments += @('--archive', $ArchiveDirectory)
}
if ($ExpectedSourceStamp)
{
    $arguments += @('--expected-stamp', $ExpectedSourceStamp)
}
& python @arguments
if ($LASTEXITCODE -ne 0)
{
    throw '재구축 키트 갱신 실패. 기존 게임 패키지는 변경하지 않았습니다.'
}
Write-Output ('재구축 키트 갱신 완료: ' + $OutputDirectory)
