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
    & $msbuildPath (Join-Path $repoPath 'tests\coordinator_tests.vcxproj') /m /nologo /verbosity:minimal "/p:Configuration=$Configuration" /p:Platform=x64 "/p:PlatformToolset=$PlatformToolset"
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}
$binaryPath = Join-Path $repoPath "build\tests\$Configuration\coordinator_tests.exe"
$binary = [IO.File]::ReadAllBytes($binaryPath)
$peOffset = [BitConverter]::ToInt32($binary, 0x3c)
$optionalOffset = $peOffset + 24
if ([BitConverter]::ToUInt16($binary, $peOffset + 4) -ne 0x8664 -or
    [BitConverter]::ToUInt16($binary, $optionalOffset) -ne 0x20b -or
    [BitConverter]::ToUInt16($binary, $optionalOffset + 48) -ne 10 -or
    [BitConverter]::ToUInt16($binary, $optionalOffset + 50) -ne 0) {
    throw 'Expected an x64 PE32+ coordinator test executable with subsystem 10.00.'
}
Push-Location (Join-Path $repoPath "build\x64\$Configuration")
try { & $binaryPath; $testResult = $LASTEXITCODE } finally { Pop-Location }
exit $testResult
