# Reconstruct the runtime from the pinned official release without installation.
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$repository = Split-Path $PSScriptRoot -Parent
$manifest = Get-Content -LiteralPath (Join-Path $repository '7zip/provenance.json') -Raw | ConvertFrom-Json
$root = Join-Path $repository ('build/vendor/restore-7zip-' + [Guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory($root)
foreach ($kind in @('installer', 'extractor')) {
    $url = $manifest.($kind + '_url')
    if ($url -cnotmatch '^https://github\.com/ip7z/7zip/releases/download/26\.05/[a-zA-Z0-9.-]+$') { throw 'Only the pinned official release is accepted.' }
    $path = Join-Path $root ($kind + '.exe')
    & curl.exe --fail --location --proto '=https' --proto-redir '=https' $url -o $path
    if ($LASTEXITCODE -ne 0) { throw "Official download failed: $kind" }
    if ((Get-FileHash -LiteralPath $path).Hash.ToLowerInvariant() -cne $manifest.($kind + '_sha256')) { throw "Official download hash mismatch: $kind" }
}
& (Join-Path $root 'extractor.exe') x (Join-Path $root 'installer.exe') '7z.dll' '7z.exe' ("-o" + (Join-Path $root 'extracted')) -y
if ($LASTEXITCODE -ne 0) { throw 'Official archive extraction failed.' }
foreach ($name in @('7z.dll', '7z.exe')) {
    $record = @($manifest.files | Where-Object path -CEQ "7zip/runtime/x64/$name")
    $path = Join-Path $root "extracted/$name"
    if ($record.Count -ne 1 -or (Get-FileHash -LiteralPath $path).Hash.ToLowerInvariant() -cne $record[0].sha256) { throw "Extracted runtime hash mismatch: $name" }
}
foreach ($name in @('7z.dll', '7z.exe')) {
    Copy-Item -LiteralPath (Join-Path $root "extracted/$name") -Destination (Join-Path $repository "7zip/runtime/x64/$name")
}
& (Join-Path $PSScriptRoot 'check-7zip.ps1')
