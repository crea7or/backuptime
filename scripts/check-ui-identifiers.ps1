param([string]$RepositoryPath = (Split-Path $PSScriptRoot -Parent))
$ErrorActionPreference = 'Stop'
$patterns = @(
    '\b(?:GetDlgItem|SubclassDlgItem|EnableMenuItem)\s*\(\s*(?:0x[0-9a-fA-F]+|[0-9]+)\s*[,)]',
    '\bSetTimer\s*\(\s*[0-9]+\s*,',
    '\b(?:command_id|control_id)\s*==\s*(?:0x[0-9a-fA-F]+|[0-9]+)\b',
    '\bid\s*==\s*(?:0x[0-9a-fA-F]+|[0-9]{3,})\b',
    '\bAppendMenu\s*\([^\n]*,\s*[0-9]+\s*,',
    '\bCreate\s*\([^\n]*,\s*&[A-Za-z_][A-Za-z_0-9]*\s*,\s*[0-9]+\s*\)',
    '\b(?:GetString|GetMenu|ShowMenu|GetCombobox|GetArray|Warning|Question|Text)\(\s*(?:0x[0-9a-fA-F]+|[0-9]+)\s*[,)]',
    '\b0x[0-9a-fA-F]{4}\s*,\s*(?:IDC_|IDOK|IDCANCEL)'
)
$sourcePaths = @()
Push-Location $RepositoryPath
try {
    $sourcePaths = @(& rg --files --no-ignore -g '*.cpp' -g '*.h' -g '!build/**' -g '!7zip/**' -g '!.git/**' -g '!picojson.h')
    if ($LASTEXITCODE -ne 0) { throw 'UI identifier source inventory failed.' }
} finally { Pop-Location }
foreach ($relativePath in $sourcePaths) {
    $file = Get-Item -LiteralPath (Join-Path $RepositoryPath $relativePath)
    $line = 0
    foreach ($text in [IO.File]::ReadAllLines($file.FullName)) {
        $line++
        if ($text.TrimStart().StartsWith('//')) { continue }
        foreach ($pattern in $patterns) {
            if ($text -match $pattern) { throw "Numeric UI identifier: $($file.FullName):$line" }
        }
    }
}
Write-Output 'UI identifier audit passed.'
