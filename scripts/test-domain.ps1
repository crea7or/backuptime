param(
    [ValidateSet('Debug', 'Release')][string]$Configuration = 'Debug',
    [string]$PlatformToolset = 'v143',
    [switch]$SkipBuild
)
$ErrorActionPreference = 'Stop'
$repoPath = Split-Path $PSScriptRoot -Parent
if (-not $SkipBuild) {
    $vswherePath = Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Microsoft Visual Studio\Installer\vswhere.exe'
    $msbuildPath = & $vswherePath -latest -products '*' -requires Microsoft.Component.MSBuild -find 'MSBuild\**\Bin\MSBuild.exe' | Select-Object -First 1
    if (-not $msbuildPath) { throw 'MSBuild was not found.' }
    & $msbuildPath (Join-Path $repoPath 'tests\domain_tests.vcxproj') /m /nologo /verbosity:minimal "/p:Configuration=$Configuration" /p:Platform=x64 "/p:PlatformToolset=$PlatformToolset"
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}
& (Join-Path $repoPath "build\tests\$Configuration\domain_tests.exe") (Join-Path $repoPath 'tests\fixtures\domain-legacy.json')
exit $LASTEXITCODE
