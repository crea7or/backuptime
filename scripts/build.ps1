param(
    [ValidateSet('Debug', 'Release')][string]$Configuration = 'Debug',
    [string]$PlatformToolset = 'v143',
    [switch]$AllowLegacyWarnings
)

$ErrorActionPreference = 'Stop'
$repoPath = Split-Path $PSScriptRoot -Parent
$vswherePath = Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Microsoft Visual Studio\Installer\vswhere.exe'
$msbuildPath = & $vswherePath -latest -products '*' -requires Microsoft.Component.MSBuild -find 'MSBuild\**\Bin\MSBuild.exe' | Select-Object -First 1
if (-not $msbuildPath) { throw 'MSBuild was not found.' }

$arguments = @((Join-Path $repoPath 'BackUp.sln'), '/m', '/nologo', '/verbosity:minimal',
    "/p:Configuration=$Configuration", '/p:Platform=x64', "/p:PlatformToolset=$PlatformToolset")
if ($AllowLegacyWarnings) { $arguments += '/p:AllowLegacyWarnings=true' }
& $msbuildPath @arguments
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

$componentVersion = $null
foreach ($binaryName in @('BackUp.exe', 'BackUp.Service.exe', 'BackUp.Worker.exe', 'BackUp.Session.exe', 'BackUp.Migrate.exe')) {
    $binaryPath = Join-Path $repoPath "build\x64\$Configuration\$binaryName"
    $binary = [IO.File]::ReadAllBytes($binaryPath)
    $peOffset = [BitConverter]::ToInt32($binary, 0x3c)
    if ([BitConverter]::ToUInt16($binary, $peOffset + 4) -ne 0x8664) { throw 'Expected an AMD64 executable.' }
    $optionalOffset = $peOffset + 24
    if ([BitConverter]::ToUInt16($binary, $optionalOffset) -ne 0x20b) { throw 'Expected PE32+.' }
    if ([BitConverter]::ToUInt16($binary, $optionalOffset + 48) -ne 10 -or
        [BitConverter]::ToUInt16($binary, $optionalOffset + 50) -ne 0) { throw 'Expected subsystem version 10.00.' }
    Write-Output "Validated AMD64 PE32+ subsystem 10.00: $binaryPath"
    $version = [Diagnostics.FileVersionInfo]::GetVersionInfo($binaryPath)
    $identity = '{0}.{1}.{2}.{3}' -f $version.FileMajorPart, $version.FileMinorPart, $version.FileBuildPart, $version.FilePrivatePart
    if ($version.FilePrivatePart -ne 1 -or ($componentVersion -and $componentVersion -cne $identity)) { throw 'Component deployment versions differ.' }
    $componentVersion = $identity

}
