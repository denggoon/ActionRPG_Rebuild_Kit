# 실제 패키지의 물가 색상·파일 호환·화면 변화를 확인한다.
param([string] $PackageDirectory='D:/Portfolio/UnrealProjects/MMO/Saved/WaterFoamPackage/Windows')
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$report=Join-Path $root 'Docs/WaterInteraction/ColorControls/Verification'
$log=Join-Path $root 'Saved/WaterFoamRuntime.log'
$started=[DateTime]::UtcNow
$exe=Join-Path $PackageDirectory 'MMO/Binaries/Win64/MMO.exe'
$taskProcess=Start-Process -FilePath $exe -ArgumentList ('-VerifyTODColors -VerifyWaterFoam -windowed -ResX=1600 -ResY=900 -nosound -unattended -abslog="'+$log+'"') -WindowStyle Hidden -PassThru
while (!$taskProcess.WaitForExit(1000))
{
    if ([DateTime]::UtcNow-$started -gt [TimeSpan]::FromMinutes(3))
    {
        Stop-Process -Id $taskProcess.Id
        throw '수면 색상 검사 시간 초과'
    }
}
New-Item -ItemType Directory -Path $report -Force | Out-Null
foreach ($pair in @(@{Source='TODColorVerification/results.json';Name='results.json'},@{Source='WaterFoamVerification/runtime.json';Name='runtime.json'}))
{
    $file=Get-Item -LiteralPath (Join-Path $PackageDirectory ('MMO/Saved/'+$pair.Source))
    Copy-Item -LiteralPath $file.FullName -Destination (Join-Path $report $pair.Name) -Force
    if ($taskProcess.ExitCode -ne 0 -or $file.LastWriteTimeUtc -lt $started -or !(Get-Content -LiteralPath $file.FullName -Raw | ConvertFrom-Json).passed)
    {
        throw ('수면 색상 검사 실패: '+$pair.Name)
    }
}
foreach ($name in @('Original','Neutral','Blue','Picker'))
{
    $file=Get-Item -LiteralPath (Join-Path $PackageDirectory ('MMO/Saved/WaterFoamVerification/'+$name+'.png'))
    if ($file.LastWriteTimeUtc -lt $started)
    {
        throw '새 화면 누락'
    }
    Copy-Item -LiteralPath $file.FullName -Destination $report -Force
}
if (Select-String -LiteralPath $log -Pattern 'Fatal error:|Assertion failed:|Ensure condition failed:|Failed to compile Material' -Quiet)
{
    throw '수면 색상 실행 중 엔진·재질 오류'
}
[pscustomobject]@{passed=$true;executable_sha256=(Get-FileHash -LiteralPath $exe).Hash;verified_at=[DateTimeOffset]::Now.ToString('o');captures=4} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $report 'execution.json') -Encoding utf8
Write-Output '수면 전용 색상·조명·반사 및 파일 호환 검사 통과'
