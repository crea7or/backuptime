param(
    [ValidateSet('Debug', 'Release')][string]$Configuration = 'Debug',
    [string]$PlatformToolset = 'v143',
    [switch]$SkipBuild
)
$ErrorActionPreference = 'Stop'
$repoPath = Split-Path $PSScriptRoot -Parent
if (-not $SkipBuild) {
    & (Join-Path $PSScriptRoot 'build.ps1') -Configuration $Configuration -PlatformToolset $PlatformToolset
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}
$binaryPath = Join-Path $repoPath "build\tests\$Configuration\service_boundary.exe"
$binary = [IO.File]::ReadAllBytes($binaryPath)
$peOffset = [BitConverter]::ToInt32($binary, 0x3c)
$optionalOffset = $peOffset + 24
if ([BitConverter]::ToUInt16($binary, $peOffset + 4) -ne 0x8664 -or
    [BitConverter]::ToUInt16($binary, $optionalOffset) -ne 0x20b -or
    [BitConverter]::ToUInt16($binary, $optionalOffset + 48) -ne 10 -or
    [BitConverter]::ToUInt16($binary, $optionalOffset + 50) -ne 0) {
    throw 'Expected an x64 PE32+ service-boundary executable with subsystem 10.00.'
}
& $binaryPath
exit $LASTEXITCODE
