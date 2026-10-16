param([Parameter(Mandatory = $true)][string]$OutputDirectory, [string]$ArchiveDll, [switch]$ExcludeArchive)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$repository = Split-Path $PSScriptRoot -Parent
Import-Module (Join-Path $repository 'deployment\BackUpTime.Package.psm1') -Force
if ((-not $ArchiveDll -and -not $ExcludeArchive) -or ($ArchiveDll -and $ExcludeArchive)) { throw 'Supply a qualified x64 archive DLL or explicitly exclude archive support.' }
$outputPath = [BackUpTime.Deployment.PathPins]::Ordinary($OutputDirectory)
if ([BackUpTime.Deployment.PathPins]::Exists($outputPath)) { throw 'Package output must be a new directory.' }
$parentPins = New-Object BackUpTime.Deployment.PathPins
try {
    $parentPins.Directory([IO.Path]::GetDirectoryName($outputPath))
    [void][IO.Directory]::CreateDirectory($outputPath)
} finally { $parentPins.Dispose() }
$files = @()
$build = $null
$names = @('BackUp.exe', 'BackUp.Service.exe', 'BackUp.Worker.exe', 'BackUp.Session.exe', 'BackUp.Migrate.exe', 'Languages\English.language', 'Languages\Russian.language')
$names += @('deployment\install.ps1', 'deployment\BackUpTime.Deployment.psm1', 'deployment\BackUpTime.Native.psm1',
    'deployment\BackUpTime.Package.psm1', 'deployment\ProtectedIo.cs', 'deployment\ServiceRegistration.cs')
if ($ArchiveDll) { $names += '7z.dll' }
foreach ($name in $names) {
    $source = if ($name -eq '7z.dll') { $ArchiveDll } elseif ($name -like '*.exe') { Join-Path $repository "build\x64\Release\$name" }
        elseif ($name -like 'deployment\*') { Join-Path $repository $name } else { Join-Path $repository "Release\$name" }
    $bytes = [BackUpTime.Deployment.PathPins]::Read($source, 268435456)
    if ($name -like '*.exe' -or $name -eq '7z.dll') { Assert-BackUpTimePe $bytes }
    if ($name -like '*.exe') {
        $version = [Diagnostics.FileVersionInfo]::GetVersionInfo($source)
        $actual = '{0}.{1}.{2}.{3}' -f $version.FileMajorPart, $version.FileMinorPart, $version.FileBuildPart, $version.FilePrivatePart
        if ($build -and $build -cne $actual) { throw 'Release component versions differ.' }
        $build = $actual
    }
    [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName((Join-Path $outputPath $name)))
    [BackUpTime.Deployment.PathPins]::WriteNew((Join-Path $outputPath $name), $bytes)
    $files += [ordered]@{ name = $name; size = $bytes.Length; sha256 = Get-BackUpTimeHash $bytes }
}
$archive = if ($ArchiveDll) { 'included' } else { 'excluded' }
$manifest = [ordered]@{ schema_version = 1; protocol_version = 1; build = $build; archive = $archive; files = $files }
[BackUpTime.Deployment.PathPins]::WriteNew((Join-Path $outputPath 'package.json'), [Text.Encoding]::UTF8.GetBytes(($manifest | ConvertTo-Json -Depth 8)))
[void](Read-BackUpTimePackage $outputPath)
Write-Output "Validated release package: $outputPath (archive $archive)"
