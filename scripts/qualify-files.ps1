param(
    [ValidateSet('Debug', 'Release')][string]$Configuration = 'Release',
    [string]$PlatformToolset = 'v143',
    [ValidateRange(0, 100)][int]$StressRuns = 5,
    [ValidateRange(0, 20)][int]$BenchmarkRuns = 1,
    [switch]$SkipBuild
)
$ErrorActionPreference = 'Stop'
$startedUtc = [DateTime]::UtcNow.ToString('o')
$repoPath = Split-Path $PSScriptRoot -Parent
if (-not $SkipBuild) {
    & (Join-Path $PSScriptRoot 'test.ps1') -Configuration $Configuration -PlatformToolset $PlatformToolset
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}
$binaryPath = Join-Path $repoPath "build\tests\$Configuration\regression.exe"
if (-not (Test-Path -LiteralPath $binaryPath)) { throw 'Build the regression executable first.' }
$runId = [Guid]::NewGuid().ToString('N')
$outputPath = Join-Path $repoPath "build\qualification\$runId"
[IO.Directory]::CreateDirectory($outputPath) | Out-Null
$workingPath = Join-Path $repoPath "build\x64\$Configuration"
$results = New-Object Collections.Generic.List[object]
$measurements = New-Object Collections.Generic.List[object]

function Invoke-Fixture([string]$Name, [string[]]$Arguments, [int]$ExpectedExit = 0) {
    $logPath = Join-Path $outputPath "$Name.log"
    $errorPath = Join-Path $outputPath "$Name.stderr.log"
    $process = Start-Process -FilePath $binaryPath -ArgumentList $Arguments -WorkingDirectory $workingPath `
        -WindowStyle Hidden -RedirectStandardOutput $logPath -RedirectStandardError $errorPath -PassThru
    try {
        # Windows PowerShell may otherwise discard the native handle before
        # ExitCode is cached when a short-lived child completes.
        $retainedProcessHandle = $process.Handle
        if (-not $process.WaitForExit(120000)) {
            # Only the disposable child created by this invocation is terminated.
            $process.Kill()
            $process.WaitForExit()
            $exitCode = 124
        } else { $exitCode = $process.ExitCode }
        if ($null -eq $exitCode) { $exitCode = -1 }
    } finally { $process.Dispose() }
    $passed = $exitCode -eq $ExpectedExit
    if ($Name -eq 'unsafe-crash-id') {
        $passed = $passed -and ((Get-Content -LiteralPath $errorPath -Raw) -match 'unsafe crash fixture id')
    }
    $results.Add([pscustomobject]@{ name = $Name; exit_code = $exitCode; expected_exit = $ExpectedExit; passed = $passed;
        stdout = $logPath; stderr = $errorPath })
    Write-Output "$Name exit $exitCode (expected $ExpectedExit)"
    if ($Name.StartsWith('benchmark-') -and $passed) {
        $beforeRows = $measurements.Count
        $headers = @('layout', 'phase', 'elapsed_us', 'retained_records', 'metadata_reads', 'record_bytes',
            'peak_guard_handles', 'peak_copy_stream_handles', 'sampled_process_handles', 'sampled_private_bytes', 'sampled_working_set')
        foreach ($line in Get-Content -LiteralPath $logPath) {
            if ($line.StartsWith('filebench,')) {
                $row = $line.Substring(10) | ConvertFrom-Csv -Header $headers
                foreach ($column in $headers[2..($headers.Count - 1)]) { $row.$column = [int64]$row.$column }
                $row | Add-Member -NotePropertyName run -NotePropertyValue $Name
                $measurements.Add($row)
            }
        }
        if ($measurements.Count - $beforeRows -ne 16) {
            $results[$results.Count - 1].passed = $false
            Write-Output "$Name did not emit all 16 benchmark rows"
        }
    }
}

for ($run = 1; $run -le $StressRuns; $run++) { Invoke-Fixture "stress-$run" @('--file-stress') }
for ($run = 1; $run -le $BenchmarkRuns; $run++) { Invoke-Fixture "benchmark-$run" @('--file-benchmark') }
Invoke-Fixture 'crash-stage' @('--crash-stage', $runId) 77
Invoke-Fixture 'crash-recovery' @('--check-crash', $runId)
Invoke-Fixture 'unsafe-crash-id' @('--crash-stage', '../outside') 1
$failures = @($results | Where-Object { -not $_.passed }).Count
$report = [ordered]@{
    started_utc = $startedUtc; completed_utc = [DateTime]::UtcNow.ToString('o'); run_id = $runId; configuration = $Configuration
    requested_toolset = $PlatformToolset; build_performed = -not $SkipBuild
    binary_sha256 = (Get-FileHash -LiteralPath $binaryPath -Algorithm SHA256).Hash
    windows_version = [Environment]::OSVersion.VersionString
    datasets = 'fresh local disposable fixtures under build/tests; source data recently created'
    cache_control = 'none; initial is not cold; unchanged and prune are warm'
    durability = 'native staged copy includes flush; process-loss recovery is not power-loss qualification'
    memory_sampling_ms = 5; measurements = @($measurements.ToArray()); runs = @($results.ToArray()); failed_runs = $failures
    unqualified = @('other Windows 10+ builds', 'compatible real x64 7z.dll', 'SMB/removable/cloud providers',
        'real EFS/ACL/sparse round trips', 'physical disk-full/disconnect', 'power loss', 'VSS writers',
        'identity of transient filesystem observers')
}
$report | ConvertTo-Json -Depth 7 | Set-Content -LiteralPath (Join-Path $outputPath 'report.json') -Encoding UTF8
if ($measurements.Count) { $measurements.ToArray() | Export-Csv -LiteralPath (Join-Path $outputPath 'measurements.csv') -NoTypeInformation }
Write-Output "Report: $outputPath\report.json"
if ($failures) { exit 1 }
exit 0
