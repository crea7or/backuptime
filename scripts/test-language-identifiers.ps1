param([string]$RepositoryPath = (Split-Path $PSScriptRoot -Parent))
$ErrorActionPreference = 'Stop'
$catalog = @{}
foreach ($line in [IO.File]::ReadAllLines((Join-Path $RepositoryPath 'language_ids.h'))) {
    if ($line -match '^#define (LNG_(?!GROUP_|CAPTION_LOW_KEY|INVALID_KEY)\w+) 0x([0-9A-F]{4})$') {
        $id = [Convert]::ToInt32($Matches[2], 16)
        if ($catalog.ContainsKey($id)) { throw "Duplicate language identifier: $($Matches[1])" }
        $catalog[$id] = $Matches[1]
    }
}
if ($catalog.Count -eq 0) { throw 'Empty language identifier catalog.' }
foreach ($configuration in @('Debug', 'Release')) {
    foreach ($language in @('English', 'Russian')) {
        $keys = @{}
        $path = Join-Path $RepositoryPath "$configuration\Languages\$language.language"
        foreach ($line in [IO.File]::ReadAllLines($path)) {
            if ($line -match '^([0-9A-Fa-f]{2})[, ]([0-9A-Fa-f]{2})[.:]') {
                $id = [Convert]::ToInt32($Matches[1] + $Matches[2], 16)
                $keys[$id] = $true
            }
        }
        foreach ($id in $catalog.Keys) {
            if (-not $keys.ContainsKey($id) -and $catalog[$id] -notlike 'LNG_LEGACY_*') {
                throw "Missing localized key $($catalog[$id]) in $path"
            }
        }
        foreach ($id in $keys.Keys) {
            if (-not $catalog.ContainsKey($id)) { throw "Unnamed localized key $id in $path" }
        }
    }
}
Write-Output "Language identifier compatibility: $($catalog.Count) named keys verified across both languages and configurations."
