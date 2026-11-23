# 키트의 실제 실행 파일만 사용하며 원본 프로젝트의 성공 기록을 재사용하지 않는다.
param(
    [string] $PackageDirectory = '',
    [string[]] $Cases = @('Camera','Input','Guard','Graphics'),
    [switch] $Fixed60
)
$ErrorActionPreference = 'Stop'
$kit = Split-Path -Parent $PSScriptRoot
if (!$PackageDirectory) { $PackageDirectory = Join-Path $kit 'Output/Windows' }
$exe = Join-Path $PackageDirectory 'ActionRPG/Binaries/Win64/ActionRPG.exe'
$saved = Join-Path $PackageDirectory 'ActionRPG/Saved'
$report = Join-Path $kit 'Verification'
New-Item -ItemType Directory -Force -Path $report | Out-Null
$definitions = @{
    Camera = @{Flag='VerifyCameraOcclusion'; File='CameraOcclusionVerification.json'}
    Input = @{Flag='VerifyPresetCycle'; File='PresetCycleVerification/results.json'}
    Guard = @{Flag='VerifyGuard'; File='GuardVerification/results.json'}
    Graphics = @{Flag='VerifyGraphicsSettings'; File='GraphicsVerification/Results.json'}
    CameraLibrary = @{Flag='VerifyCameraLibrary'; File='CameraPresetVerification/results.json'}
    Player = @{Flag='VerifyPlayerAppearance'; File='PlayerAppearanceVerification.json'}
    Ambient = @{Flag='VerifyAmbientNpcs'; File='AmbientNpcsVerification.json'}
    Map = @{Flag='VerifyWorldMap'; File='WorldMapVerification/results.json'}
}
foreach ($target in 'Wall', 'Tree', 'Roof', 'Column1', 'Column2')
{
    $tag = 'RebuildOcclusion' + $target
    $definitions['Sandbox' + $target] = @{
        Flag="CaptureRealOcclusion -RealOcclusionTag=$tag"
        File="RealCameraOcclusion/$tag/results.json"
        Captures=5
    }
}
$results = @()
$binaryHash = (Get-FileHash -LiteralPath $exe).Hash
$previousExecution = Join-Path $report 'execution.json'
if (Test-Path -LiteralPath $previousExecution)
{
    $previous = Get-Content -LiteralPath $previousExecution -Raw | ConvertFrom-Json
    if ($previous.executable_sha256 -eq $binaryHash)
    {
        $results += @($previous.cases | Where-Object {$_.name -notin $Cases})
    }
}
foreach ($name in $Cases)
{
    if (!$definitions.ContainsKey($name)) { throw ('알 수 없는 검사: '+$name) }
    $case = $definitions[$name]
    if ($name -eq 'CameraLibrary')
    {
        $fixture = Join-Path $kit 'Specification/CameraExpected.json'
        if (!(Test-Path -LiteralPath $fixture)) { throw '카메라 설정 검증 기준 파일이 없습니다.' }
        $directory = Join-Path $saved 'CameraPresetVerification'
        New-Item -ItemType Directory -Force -Path $directory | Out-Null
        Copy-Item -LiteralPath $fixture -Destination (Join-Path $directory 'Expected.json') -Force
    }
    $started = [DateTime]::UtcNow
    $log = Join-Path $report ($name+'.log')
    $timing = if ($name -eq 'Guard') { ' -RebuildTimingOnly' } else { '' }
    if ($Fixed60) { $timing += ' -UseFixedTimeStep -FPS=60' }
    $task = Start-Process -FilePath $exe -ArgumentList ('-'+$case.Flag+' -windowed -ResX=1600 -ResY=900 -nosound -unattended -abslog="'+$log+'"'+$timing) -WindowStyle Hidden -PassThru
    while (!$task.WaitForExit(1000))
    {
        if ([DateTime]::UtcNow - $started -gt [TimeSpan]::FromMinutes(3))
        {
            Stop-Process -Id $task.Id
            throw ('검사 시간 초과: '+$name)
        }
    }
    $resultPath = Join-Path $saved $case.File
    if (!(Test-Path -LiteralPath $resultPath))
    {
        $results += [pscustomobject]@{name=$name;passed=$false;exit_code=$task.ExitCode;error='결과 파일 누락. 실행 로그를 확인하세요.'}
        continue
    }
    $file = Get-Item -LiteralPath $resultPath
    if ($file.LastWriteTimeUtc -lt $started) { throw ('최신 검사 결과 없음: '+$name) }
    $data = Get-Content -LiteralPath $file.FullName -Raw | ConvertFrom-Json
    Copy-Item -LiteralPath $file.FullName -Destination (Join-Path $report ($name+'.json')) -Force
    $engineError = Select-String -LiteralPath $log -Pattern 'Fatal error:|Assertion failed:|Ensure condition failed:' -Quiet
    $captured = $true
    for ($index = 0; $index -lt $case.Captures; $index++)
    {
        $capture = Join-Path $file.DirectoryName ("Mode-$index.png")
        if (!(Test-Path -LiteralPath $capture) -or (Get-Item -LiteralPath $capture).LastWriteTimeUtc -lt $started)
        {
            $captured = $false
        }
    }
    $results += [pscustomobject]@{name=$name;passed=($data.passed -and $task.ExitCode -eq 0 -and !$engineError -and $captured);exit_code=$task.ExitCode}
}
$summary = [pscustomobject]@{passed=(@($results | Where-Object {!$_.passed}).Count -eq 0);date=[DateTimeOffset]::Now.ToString('o');executable_sha256=(Get-FileHash -LiteralPath $exe).Hash;cases=$results}
$summary | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $report 'execution.json') -Encoding utf8
if (!$summary.passed) { throw '독립 기능 검사 실패. Verification의 항목별 결과를 확인하세요.' }
Write-Output '독립 재구축 패키지 실행 검사 통과'
