param([ValidateSet('Debug', 'Release')][string]$Configuration = 'Debug')
$ErrorActionPreference = 'Stop'
$repoPath = Split-Path $PSScriptRoot -Parent
$binaryPath = Join-Path $repoPath "build\x64\$Configuration\BackUp.Migrate.exe"
$help = & $binaryPath --help
if ($LASTEXITCODE -ne 0 -or ($help -join "`n") -notlike '*--resume*--offline-export*') { throw 'Migration CLI help failed.' }
$cases = @(
    @{ arguments = @('--unknown'); error = 'unknown migration option' },
    @{ arguments = @('--import'); error = 'missing migration source' },
    @{ arguments = @('--import', 'unused', '--export'); error = 'select one migration mode' },
    @{ arguments = @('--resume', 'unused', '--owner', 'S-1-5-21-1'); error = 'option does not apply to selected migration mode' },
    @{ arguments = @('--stage', 'unused', '--confirm-owner'); error = 'owner confirmation belongs to the preserved request/source manifest' },
    @{ arguments = @('--export', '--deployment-id', 'unused'); error = 'option does not apply to selected migration mode' },
    @{ arguments = @('--import', 'unused', '--owner', 'one', '--owner', 'two'); error = 'missing/duplicate migration option' },
    @{ arguments = @('--probe', '--journal', 'unused'); error = 'option does not apply to selected migration mode' },
    @{ arguments = @('--check-store', '--owner', 'unused'); error = 'option does not apply to selected migration mode' },
    @{ arguments = @('--probe', '--confirm-owner'); error = 'owner confirmation belongs to the preserved request/source manifest' }
)
if ($cases.Count -ne 10) { throw 'Migration CLI test catalog changed.' }
foreach ($case in $cases) {
    $start = New-Object Diagnostics.ProcessStartInfo
    $start.FileName = $binaryPath
    $start.Arguments = $case.arguments -join ' '
    $start.UseShellExecute = $false
    $start.CreateNoWindow = $true
    $start.RedirectStandardOutput = $true
    $start.RedirectStandardError = $true
    $process = [Diagnostics.Process]::Start($start)
    try {
        if (-not $process.WaitForExit(10000)) {
            $process.Kill()
            $process.WaitForExit()
            throw 'Disposable migration argument-check child timed out.'
        }
        if ($process.ExitCode -ne 1 -or $process.StandardError.ReadToEnd() -notlike "*Migration stopped: $($case.error). No automatic retry.*") {
            throw "Migration CLI failed expected argument rejection: $($case.arguments)"
        }
    } finally { $process.Dispose() }
}
Write-Output 'Migration CLI: help and 10 pre-effect argument rejection cases passed; no service queries or machine changes.'
