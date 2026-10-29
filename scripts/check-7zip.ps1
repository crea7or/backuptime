Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$repository = Split-Path $PSScriptRoot -Parent
[xml]$project = Get-Content -LiteralPath (Join-Path $repository 'BackUp.vcxproj') -Raw
$namespaces = New-Object Xml.XmlNamespaceManager($project.NameTable)
$namespaces.AddNamespace('m', 'http://schemas.microsoft.com/developer/msbuild/2003')
foreach ($source in $project.SelectNodes('//m:ClCompile[@Include]', $namespaces)) {
    if ($source.Include -match '^7zip[\\/]' -and $source.Include -cne '7zip\seven_zip_archive.cpp') { throw 'Only the application DLL adapter may compile from 7zip; no static engine.' }
}
if ($project.OuterXml -match '(?i)7z\.lib') { throw 'A static 7-Zip library must not be linked into the application.' }
$manifest = Get-Content -LiteralPath (Join-Path $repository '7zip/provenance.json') -Raw | ConvertFrom-Json
if ($manifest.version -cne '26.05' -or $manifest.files.Count -ne 25) { throw 'Unexpected 7-Zip dependency manifest.' }
foreach ($file in $manifest.files) {
    if ($file.path -cnotmatch '^7zip/(sdk|runtime/x64|upstream)/[A-Za-z0-9_./-]+$' -or $file.path.Split('/') -contains '..') { throw 'Invalid vendor path.' }
    $path = Join-Path $repository $file.path
    if ((Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash.ToLowerInvariant() -cne $file.sha256) { throw "7-Zip hash mismatch: $($file.path)" }
}
foreach ($name in @('7z.dll', '7z.exe')) {
    $path = Join-Path $repository "7zip/runtime/x64/$name"
    $bytes = [IO.File]::ReadAllBytes($path)
    $offset = [BitConverter]::ToInt32($bytes, 0x3c)
    if ([BitConverter]::ToUInt16($bytes, 0) -ne 0x5a4d -or [BitConverter]::ToUInt32($bytes, $offset) -ne 0x4550 -or
        [BitConverter]::ToUInt16($bytes, $offset + 4) -ne 0x8664 -or [BitConverter]::ToUInt16($bytes, $offset + 24) -ne 0x20b) { throw '7-Zip must be AMD64 PE32+.' }
    $version = [Diagnostics.FileVersionInfo]::GetVersionInfo($path)
    if ($version.FileMajorPart -ne 26 -or $version.FileMinorPart -ne 5) { throw '7-Zip runtime version mismatch.' }
}
Write-Output 'Official 7-Zip 26.05 hashes/architecture/version and DLL-only engine integration verified.'
