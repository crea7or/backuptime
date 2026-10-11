param([switch]$Check, [string]$ClangFormat)
$ErrorActionPreference = 'Stop'
$repoPath = Split-Path $PSScriptRoot -Parent
if (-not $ClangFormat) {
    $command = Get-Command clang-format -ErrorAction SilentlyContinue
    if ($command) { $ClangFormat = $command.Source }
    else {
        $vswherePath = Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Microsoft Visual Studio\Installer\vswhere.exe'
        $ClangFormat = & $vswherePath -latest -products '*' -find 'VC\Tools\Llvm\bin\clang-format.exe' | Select-Object -First 1
    }
}
if (-not $ClangFormat) { throw 'Install clang-format 19 or newer, or pass -ClangFormat.' }
Push-Location $repoPath
try {
    $files = @(git ls-files -- '*.c' '*.cc' '*.cpp' '*.cxx' '*.h' '*.hh' '*.hpp' '*.hxx')
    if ($LASTEXITCODE -ne 0 -or $files.Count -eq 0) { throw 'No tracked C/C++ files found.' }
    $arguments = @('--style=file', '--fallback-style=none')
    if ($Check) { $arguments += @('--dry-run', '--Werror') }
    else { $arguments += '-i' }
    # Version 19 may realign trailing comments after inserting access padding.
    $passes = if ($Check) { 1 } else { 2 }
    for ($pass = 0; $pass -lt $passes; ++$pass) {
        & $ClangFormat @arguments @files
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    }
    Write-Output "Formatting checked/applied to $($files.Count) C/C++ files."
} finally { Pop-Location }
