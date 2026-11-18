# 새 패키지에서 실제 PC의 마을 이동과 효과 메시 비충돌 상태를 검사한다.
param([string] $PackageDirectory = 'D:/Portfolio/UnrealProjects/MMO/Saved/Main31CollisionPackage/Windows', [string] $ReportDirectory = '', [string] $RouteFile = '')
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$exe = Join-Path $PackageDirectory 'MMO/Binaries/Win64/MMO.exe'
$reportDirectory = if ([string]::IsNullOrWhiteSpace($ReportDirectory)) { Join-Path $projectRoot 'Docs/Porting/MainSet31/CollisionAudit/Package' } else { $ReportDirectory }
$expectedRoutes = if ([string]::IsNullOrWhiteSpace($RouteFile)) { 5 } else { (Get-Content -LiteralPath $RouteFile -Raw | ConvertFrom-Json).routes.Count }
$routeArguments = if ([string]::IsNullOrWhiteSpace($RouteFile)) { '' } else { ' -CollisionRoutes="' + $RouteFile + '"' }
$log = Join-Path $projectRoot $(if ($RouteFile) { 'Saved/VolcanoCollisionRuntime.log' } else { 'Saved/Main31CollisionRuntime.log' })
$start = [DateTime]::UtcNow
$taskProcess = Start-Process -FilePath $exe -ArgumentList ('-VerifyMapCollision -windowed -ResX=1600 -ResY=900 -nosound -unattended -abslog="' + $log + '"' + $routeArguments) -WindowStyle Hidden -PassThru
while (!$taskProcess.WaitForExit(1000))
{
    if ([DateTime]::UtcNow - $start -gt [TimeSpan]::FromMinutes(3))
    {
        Stop-Process -Id $taskProcess.Id
        throw '마을 이동 검사 시간 초과'
    }
}
$output = Join-Path $PackageDirectory 'MMO/Saved/MapCollisionVerification'
$file = Get-Item -LiteralPath (Join-Path $output 'results.json')
$result = Get-Content -LiteralPath $file.FullName -Raw | ConvertFrom-Json
New-Item -ItemType Directory -Path $reportDirectory -Force | Out-Null
Copy-Item -LiteralPath $file.FullName -Destination $reportDirectory -Force
if ($taskProcess.ExitCode -ne 0 -or $file.LastWriteTimeUtc -lt $start -or !$result.passed)
{
    throw '패키지 마을 이동 검사 실패. results.json과 실행 로그를 확인하세요.'
}
foreach ($route in 1..$expectedRoutes)
{
    $capture = Get-Item -LiteralPath (Join-Path $output ('Route' + $route + '.png'))
    if ($capture.LastWriteTimeUtc -lt $start)
    {
        throw '새 이동 검사 화면 누락'
    }
    Copy-Item -LiteralPath $capture.FullName -Destination $reportDirectory -Force
}
if (Select-String -LiteralPath $log -Pattern 'Fatal error:|Assertion failed:|Ensure condition failed:|Failed to compile Material' -Quiet)
{
    throw '마을 이동 검사 중 엔진 오류'
}
[pscustomobject]@{passed=$true;executable_sha256=(Get-FileHash -LiteralPath $exe).Hash;verified_at=[DateTimeOffset]::Now.ToString('o');checks=$result.checks.Count;routes=$expectedRoutes} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $reportDirectory 'execution.json') -Encoding utf8
Write-Output ('패키지 실제 PC 이동 검사 통과: ' + $expectedRoutes + '개 경로')
