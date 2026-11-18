# 에디터가 닫힌 상태에서만 실행해 원본 복귀 구간을 중복 보정하지 않는다.
$ErrorActionPreference = 'Stop'
if (Get-Process UnrealEditor,UnrealEditor-Cmd -ErrorAction SilentlyContinue)
{
    throw '에디터를 닫은 뒤 복귀 구간 원본을 준비해야 합니다.'
}
$projectRoot = Split-Path -Parent $PSScriptRoot
$clips = @('Characters/Seoyoon/Locomotion/Animations/A_Seoyoon_Landing.uasset')
$clips += @('DwarfIdle','DwarfIdleOne','DwarfIdleTwo','Happy','Bashful' | ForEach-Object { 'Characters/Seoyoon/IdleVariations/Animations/A_Seoyoon_' + $_ + '.uasset' })
foreach ($relative in $clips)
{
    $source = Join-Path $projectRoot ('Saved/UprightIdleBackup/' + $relative)
    $target = Join-Path $projectRoot ('Content/' + $relative)
    $backup = Join-Path $projectRoot ('Saved/IdleRecoveryBackup/' + $relative)
    if (-not (Test-Path -LiteralPath $source))
    {
        throw ('복귀 구간 원본이 없습니다: ' + $relative)
    }
    New-Item -ItemType Directory -Path (Split-Path -Parent $backup) -Force | Out-Null
    if (-not (Test-Path -LiteralPath $backup))
    {
        Copy-Item -LiteralPath $target -Destination $backup
    }
    Copy-Item -LiteralPath $source -Destination $target -Force
}
