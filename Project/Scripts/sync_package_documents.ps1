# 보관본 문서를 프로젝트·패키지·배포 폴더에 같은 내용으로 복사한다.
param(
    [string] $ArchiveDirectory = '',
    [string] $DeploymentDirectory = ''
)
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
& node (Join-Path $PSScriptRoot 'generate_explanations_html.mjs')
if ($LASTEXITCODE -ne 0)
{
    throw '구현 설명 HTML을 생성하지 못했습니다.'
}
$documents = @(
    @{Source='Docs/Updates/README.md'; Name='README.md'},
    @{Source='Docs/IMPLEMENTATION_PROMPTS.md'; Name='IMPLEMENTATION_PROMPTS.md'},
    @{Source='Docs/Explanations/explanations.html'; Name='explanations.html'}
)
# 문서 원본을 먼저 확인해 원본 누락 상태에서 일부 문서만 갱신하지 않는다.
foreach ($document in $documents)
{
    $source = Join-Path $projectRoot $document.Source
    if (!(Test-Path -LiteralPath $source -PathType Leaf) -or (Get-Item -LiteralPath $source).Length -eq 0)
    {
        throw ('문서 보관본이 없거나 비어 있습니다: ' + $document.Source)
    }
}
$destinations = @($projectRoot)
foreach ($directory in @($ArchiveDirectory, $DeploymentDirectory))
{
    if (![string]::IsNullOrWhiteSpace($directory))
    {
        $destinations += [IO.Path]::GetFullPath($directory)
    }
}
foreach ($directory in ($destinations | Select-Object -Unique))
{
    New-Item -ItemType Directory -Path $directory -Force | Out-Null
    foreach ($document in $documents)
    {
        $source = Join-Path $projectRoot $document.Source
        $target = Join-Path $directory $document.Name
        # 뷰어가 파일을 매핑한 경우에도 원본 내용을 먼저 완성한 뒤 교체한다.
        $temporary = Join-Path $directory ('.document-sync-' + [guid]::NewGuid().ToString('N') + '.tmp')
        Copy-Item -LiteralPath $source -Destination $temporary -Force
        [IO.File]::Move($temporary, $target, $true)
        if ((Get-FileHash -LiteralPath $source).Hash -ne (Get-FileHash -LiteralPath $target).Hash)
        {
            throw ('문서 복사 결과가 다릅니다: ' + $target)
        }
    }
}
Write-Output 'README.md, IMPLEMENTATION_PROMPTS.md, explanations.html 복사 및 내용 확인 완료'
