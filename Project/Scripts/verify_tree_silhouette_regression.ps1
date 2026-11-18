param([string] $PackageDirectory = 'D:/Portfolio/UnrealProjects/MMO/Saved/TreeSilhouettePackage/Windows')
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$exe = Join-Path $PackageDirectory 'MMO/Binaries/Win64/MMO.exe'
$saved = Join-Path $PackageDirectory 'MMO/Saved'
$report = Join-Path $projectRoot 'Docs/CameraOcclusion/TreeRegression'
New-Item -ItemType Directory -Path $report -Force | Out-Null
foreach ($name in @('CameraOcclusion','Terrain'))
{
    $started = [DateTime]::UtcNow
    $log = Join-Path $projectRoot ('Saved/TreeRegression-' + $name + '.log')
    $flags = if ($name -eq 'Terrain') { '-CaptureSilhouetteTerrain -SilhouetteRun=TreeTerrain' } else { '-VerifyCameraOcclusion' }
    $taskProcess = Start-Process -FilePath $exe -ArgumentList ($flags + ' -windowed -ResX=1600 -ResY=900 -unattended -nosound -abslog="' + $log + '"') -WindowStyle Hidden -PassThru
    while (-not $taskProcess.WaitForExit(1000))
    {
        if ([DateTime]::UtcNow - $started -gt [TimeSpan]::FromMinutes(3))
        {
            Stop-Process -Id $taskProcess.Id
            throw ('실루엣 회귀 시간 초과: ' + $name)
        }
    }
    if (Select-String -LiteralPath $log -Pattern 'Fatal error:|Assertion failed:|Ensure condition failed:' -Quiet) { throw ('실루엣 회귀 실행 오류: ' + $name) }
    if ($name -eq 'CameraOcclusion')
    {
        $file = Get-Item -LiteralPath (Join-Path $saved 'CameraOcclusionVerification.json')
        $result = Get-Content -LiteralPath $file.FullName -Raw | ConvertFrom-Json
        if (!$result.passed -or $file.LastWriteTimeUtc -lt $started) { throw '기존 가림·실루엣 안정화 검사 실패' }
        Copy-Item -LiteralPath $file.FullName -Destination $report -Force
    }
    else
    {
        $cases = @()
        foreach ($index in 0..31)
        {
            $file = Get-Item -LiteralPath (Join-Path $saved ('TreeTerrain/Case-{0:00}.json' -f $index))
            if ($file.LastWriteTimeUtc -lt $started) { throw '새 지형 구도 결과 없음' }
            $cases += Get-Content -LiteralPath $file.FullName -Raw | ConvertFrom-Json
        }
        if ($cases[5].amount -ne 0 -or $cases[17].amount -ne 0 -or $cases[7].amount -le 0) { throw '기존 지형 오판·정상 가림 회귀' }
        $cases | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $report 'terrain.json') -Encoding utf8
    }
}
[pscustomobject]@{passed=$true;date=(Get-Date).ToString('s');executable_sha256=(Get-FileHash -LiteralPath $exe).Hash;terrain_cases=32} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $report 'execution.json') -Encoding utf8
Write-Output '기존 실루엣 안정화·구조물·지형 회귀 통과'
