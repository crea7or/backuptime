Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$script:repository = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
Import-Module (Join-Path $script:repository 'deployment\BackUpTime.Package.psm1')
if (-not ('BackUpTime.Qualification.ContainedProcess' -as [type])) { Add-Type -Path (Join-Path $PSScriptRoot 'QualificationProcess.cs') }

function Get-QualificationHash([byte[]]$Bytes) {
    $hash = [Security.Cryptography.SHA256]::Create()
    try { return ([BitConverter]::ToString($hash.ComputeHash($Bytes))).Replace('-', '').ToLowerInvariant() }
    finally { $hash.Dispose() }
}
function Test-QualificationInteger($Value) {
    return ($null -ne $Value -and $Value.GetType() -in @([byte], [sbyte], [int16], [uint16], [int32], [uint32], [int64], [uint64]))
}
function Get-QualificationPath([string]$Root, [string]$Name) {
    if ($Name -cnotmatch '^[a-zA-Z0-9_./-]+$' -or $Name.StartsWith('/') -or
        @($Name.Split('/') | Where-Object { $_ -in @('', '.', '..') }).Count) { throw 'Unsafe evidence reference.' }
    $base = [BackUpTime.Deployment.PathPins]::Ordinary($Root)
    $path = [BackUpTime.Deployment.PathPins]::Ordinary((Join-Path $base $Name))
    if (-not $path.StartsWith(($base + '\'), [StringComparison]::OrdinalIgnoreCase)) { throw 'Evidence reference escapes its run.' }
    return $path
}
function New-QualificationArtifact([string]$Root, [string]$Name) {
    $path = Get-QualificationPath $Root $Name
    $bytes = [BackUpTime.Deployment.PathPins]::Read($path, 268435456)
    [pscustomobject]@{ name = $Name; bytes = $bytes.Length; sha256 = Get-QualificationHash $bytes }
}
function New-QualificationDirectory([string]$Root, [string]$Name) {
    $path = Get-QualificationPath $Root $Name
    $pins = New-Object BackUpTime.Deployment.PathPins
    try {
        $pins.Directory($Root)
        if ([BackUpTime.Deployment.PathPins]::Exists($path)) { throw 'Qualification directory must be new.' }
        $current = $Root
        foreach ($part in $Name.Split('/')) {
            $current = Join-Path $current $part
            if (-not [BackUpTime.Deployment.PathPins]::Exists($current)) { [void][IO.Directory]::CreateDirectory($current) }
            $pins.Directory($current)
        }
        return $path
    } finally { $pins.Dispose() }
}
function Test-QualificationArtifact([string]$Root, $Artifact) {
    try {
        if (@($Artifact.PSObject.Properties).Count -ne 3 -or $Artifact.sha256 -cnotmatch '^[0-9a-f]{64}$' -or
            -not (Test-QualificationInteger $Artifact.bytes) -or $Artifact.bytes -lt 0) { return $false }
        $actual = New-QualificationArtifact $Root $Artifact.name
        return ($actual.bytes -eq $Artifact.bytes -and $actual.sha256 -ceq $Artifact.sha256)
    } catch { return $false }
}
function Write-QualificationJson([string]$Path, $Value) {
    $bytes = [Text.Encoding]::UTF8.GetBytes(($Value | ConvertTo-Json -Depth 40))
    [BackUpTime.Deployment.PathPins]::WriteNew($Path, $bytes)
}
function Get-QualificationSource([string]$Repository = $script:repository) {
    $commit = & git -C $Repository rev-parse HEAD
    if ($LASTEXITCODE -ne 0 -or $commit -cnotmatch '^[0-9a-f]{40}$') { throw 'Cannot establish source revision.' }
    $paths = @(& git -c core.quotepath=false -C $Repository ls-files --cached --others --exclude-standard)
    if ($LASTEXITCODE -ne 0) { throw 'Cannot inventory build inputs.' }
    $rows = New-Object Collections.Generic.List[string]
    $count = 0
    foreach ($name in @($paths | Sort-Object -Unique)) {
        # Include resources and validation inputs too, rather than guessing which
        # extensions a project or future build hook might consume.
        $bytes = [BackUpTime.Deployment.PathPins]::Read((Join-Path $Repository $name), 268435456)
        $rows.Add($name + "`0" + (Get-QualificationHash $bytes))
        $count++
    }
    if ($count -lt 100) { throw 'Incomplete source inventory.' }
    $status = @(& git -C $Repository status --porcelain)
    if ($LASTEXITCODE -ne 0) { throw 'Cannot establish worktree status.' }
    [pscustomobject]@{ commit = [string]$commit; build_inputs_sha256 = Get-QualificationHash ([Text.Encoding]::UTF8.GetBytes(($rows -join "`n")));
        build_input_count = $count; dirty = ($status.Count -ne 0) }
}
function Get-QualificationCatalog {
    return @('format', 'debug', 'release', 'files-debug', 'files-release', 'package', 'probe-debug', 'probe-release')
}
function Get-QualificationPendingGates {
    return @('plan49_real_owner_admin_tokens_and_logged_off_credentials', 'protected_scm_tasks_pipes_metadata_acl_attempts',
        'boot_logoff_recovery_stop_and_repeated_cutover', 'real_network_efs_profile_device_and_fidelity_providers',
        'compatible_x64_7z_com_byte_roundtrip', 'qualified_matched_performance_baseline', 'reviewed_supported_configuration_matrix')
}
function Invoke-QualificationStep {
    param([string]$Root, [string]$Name, [string]$Script, [hashtable]$Parameters = @{}, [int]$TimeoutMs = 900000)
    if ($Name -cnotmatch '^[a-z0-9-]+$') { throw 'Invalid qualification step.' }
    $scriptPath = [BackUpTime.Deployment.PathPins]::Ordinary($Script)
    $log = Get-QualificationPath $Root ($Name + '.log')
    if ([BackUpTime.Deployment.PathPins]::Exists($log)) { throw 'Qualification log must be new.' }
    $quote = { param([string]$Value); "'" + $Value.Replace("'", "''") + "'" }
    $entries = foreach ($key in @($Parameters.Keys | Sort-Object)) {
        if ($key -cnotmatch '^[a-zA-Z][a-zA-Z0-9]*$') { throw 'Invalid parameter name.' }
        $value = $Parameters[$key]
        $literal = if ($value -is [bool]) { if ($value) { '$true' } else { '$false' } }
            elseif ($value -is [string]) { & $quote $value }
            elseif (Test-QualificationInteger $value) { $value.ToString([Globalization.CultureInfo]::InvariantCulture) }
            else { throw 'Unsupported qualification parameter type.' }
        (& $quote $key) + '=' + $literal
    }
    $parameterLiteral = '@{' + ($entries -join ';') + '}'
    $command = '$ErrorActionPreference="Stop"; $global:LASTEXITCODE=0; try { & ' + (& $quote $scriptPath) +
        ' @stepParameters *> ' + (& $quote $log) + '; exit $LASTEXITCODE } catch { $_ | Out-String | Add-Content -LiteralPath ' +
        (& $quote $log) + '; exit 1 }'
    $command = '$stepParameters=' + $parameterLiteral + ';' + $command
    $started = [DateTime]::UtcNow.ToString('o')
    $result = [BackUpTime.Qualification.ContainedProcess]::Run($command, $script:repository, $TimeoutMs)
    $bootstrap = $Name + '-bootstrap.log'
    [BackUpTime.Deployment.PathPins]::WriteNew((Get-QualificationPath $Root $bootstrap), [Text.Encoding]::UTF8.GetBytes($result.BootstrapOutput))
    $artifacts = @((New-QualificationArtifact $Root $bootstrap))
    if ([BackUpTime.Deployment.PathPins]::Exists($log)) { $artifacts += New-QualificationArtifact $Root ($Name + '.log') }
    [pscustomobject]@{ name = $Name; script = $scriptPath; parameters = $Parameters; started_utc = $started;
        exit_code = $result.ExitCode; timed_out = $result.TimedOut; unexpected_children = $result.UnexpectedChildren;
        all_processes_exited = $result.AllProcessesExited; elapsed_ms = $result.ElapsedMs; total_processes = $result.TotalProcesses;
        peak_job_commit_bytes = $result.PeakJobMemoryBytes; job_user_time_100ns = $result.UserTime100ns; job_kernel_time_100ns = $result.KernelTime100ns;
        artifacts = $artifacts }
}
function Get-QualificationDecision([string]$Root, $Runs, $Before, $After, [string[]]$ValidationErrors = @()) {
    $failures = New-Object Collections.Generic.List[string]
    foreach ($failure in $ValidationErrors) { $failures.Add($failure) }
    $catalog = @(Get-QualificationCatalog)
    foreach ($name in $catalog) {
        $matches = @($Runs | Where-Object { $_.name -ceq $name })
        if ($matches.Count -ne 1) { $failures.Add("$name requires exactly one run"); continue }
        $run = $matches[0]
        try {
            foreach ($metric in @('exit_code', 'elapsed_ms', 'total_processes', 'peak_job_commit_bytes')) {
                if (-not (Test-QualificationInteger $run.$metric)) { throw 'invalid native metric type' }
            }
            if ($run.exit_code -ne 0 -or $run.timed_out -isnot [bool] -or $run.unexpected_children -isnot [bool] -or
                $run.all_processes_exited -isnot [bool] -or $run.timed_out -or $run.unexpected_children -or -not $run.all_processes_exited -or
                $run.elapsed_ms -lt 0 -or $run.total_processes -lt 1 -or $run.peak_job_commit_bytes -le 0) { throw 'native outcome/lifetime' }
            $names = @($run.artifacts | ForEach-Object { $_.name })
            if (@($names | Select-Object -Unique).Count -ne $names.Count -or $names -cnotcontains ($name + '.log') -or
                $names -cnotcontains ($name + '-bootstrap.log')) { throw 'missing/duplicate logs' }
            foreach ($artifact in $run.artifacts) { if (-not (Test-QualificationArtifact $Root $artifact)) { throw 'artifact mismatch' } }
        } catch { $failures.Add("${name}: $($_.Exception.Message)") }
    }
    if (@($Runs | Where-Object { $_.name -cnotin $catalog }).Count) { $failures.Add('unknown run') }
    foreach ($source in @($Before, $After)) {
        if ($source.commit -cnotmatch '^[a-f0-9]{40}$' -or $source.build_inputs_sha256 -cnotmatch '^[a-f0-9]{64}$' -or
            -not (Test-QualificationInteger $source.build_input_count) -or $source.build_input_count -lt 100 -or
            $source.dirty -isnot [bool]) { $failures.Add('invalid source provenance') }
    }
    if ($Before.commit -cne $After.commit -or $Before.build_inputs_sha256 -cne $After.build_inputs_sha256 -or
        $Before.build_input_count -ne $After.build_input_count) { $failures.Add('source changed during qualification') }
    $pending = @(Get-QualificationPendingGates)
    if ($Before.dirty -or $After.dirty) { $pending += 'clean_committed_candidate' }
    [pscustomobject]@{ local_passed = ($failures.Count -eq 0); failures = @($failures.ToArray()); pending_gates = $pending;
        qualified = $false; status = $(if ($failures.Count) { 'failed_local_checks' } else { 'pending_external_qualification' }) }
}
function Read-FileQualification {
    param([string]$Path, [string]$Configuration, [int]$StressRuns, [int]$BenchmarkRuns, [string]$BinarySha256)
    if ($StressRuns -lt 1 -or $BenchmarkRuns -lt 1) { throw 'Release qualification cannot skip stress or benchmarks.' }
    $bytes = [BackUpTime.Deployment.PathPins]::Read($Path, 4194304)
    $report = [Text.Encoding]::UTF8.GetString($bytes).TrimStart([char]0xfeff) | ConvertFrom-Json
    if ($report.configuration -cne $Configuration -or $report.binary_sha256.ToLowerInvariant() -cne $BinarySha256 -or
        $report.failed_runs -ne 0 -or $report.requested_toolset -cne 'v143' -or $report.memory_sampling_ms -ne 5 -or
        $report.run_id -cnotmatch '^[a-f0-9]{32}$') { throw 'File qualification provenance/outcome mismatch.' }
    $expected = @{ 'crash-stage' = 77; 'crash-recovery' = 0; 'unsafe-crash-id' = 1 }
    for ($index = 1; $index -le $StressRuns; $index++) { $expected["stress-$index"] = 0 }
    for ($index = 1; $index -le $BenchmarkRuns; $index++) { $expected["benchmark-$index"] = 0 }
    if (@($report.runs).Count -ne $expected.Count) { throw 'File qualification scenario catalog incomplete.' }
    foreach ($name in $expected.Keys) {
        $run = @($report.runs | Where-Object { $_.name -ceq $name })
        if ($run.Count -ne 1 -or $run[0].passed -isnot [bool] -or -not $run[0].passed -or
            -not (Test-QualificationInteger $run[0].exit_code) -or -not (Test-QualificationInteger $run[0].expected_exit) -or
            $run[0].exit_code -ne $expected[$name] -or $run[0].expected_exit -ne $expected[$name]) { throw 'File scenario failed/missing/duplicated.' }
    }
    $keys = @()
    foreach ($layout in @('flat', 'deep', 'wide', 'large', 'streams')) { foreach ($phase in @('initial', 'unchanged', 'prune')) { $keys += "$layout/$phase" } }
    $keys += 'cancellation/during-copy'
    if (@($report.measurements).Count -ne 16 * $BenchmarkRuns) { throw 'Missing measured benchmark rows.' }
    for ($index = 1; $index -le $BenchmarkRuns; $index++) {
        $rows = @($report.measurements | Where-Object { $_.run -ceq "benchmark-$index" })
        if ($rows.Count -ne 16) { throw 'Missing benchmark sample.' }
        foreach ($key in $keys) {
            $row = @($rows | Where-Object { ($_.layout + '/' + $_.phase) -ceq $key })
            if ($row.Count -ne 1) { throw 'Missing/duplicate benchmark layout/phase.' }
            foreach ($column in @('elapsed_us', 'retained_records', 'metadata_reads', 'record_bytes', 'peak_guard_handles',
                'peak_copy_stream_handles', 'sampled_process_handles', 'sampled_private_bytes', 'sampled_working_set')) {
                if (-not (Test-QualificationInteger $row[0].$column) -or $row[0].$column -lt 0) { throw 'Invalid benchmark metric.' }
            }
            if ($row[0].elapsed_us -le 0 -or $row[0].peak_guard_handles -gt 16384 -or $row[0].peak_copy_stream_handles -gt 1 -or
                $row[0].sampled_private_bytes -le 0 -or $row[0].sampled_working_set -le 0) { throw 'Benchmark resource bound violated.' }
        }
    }
    return $report
}
function Read-ProbeQualification([string]$Path, [string]$Configuration, [string]$BinarySha256, [string]$CallerSid) {
    $raw = [BackUpTime.Deployment.PathPins]::Read($Path, 4194304)
    $report = [Text.Encoding]::UTF8.GetString($raw).TrimStart([char]0xfeff) | ConvertFrom-Json
    $pending = @('two_distinct_ordinary_accounts', 'elevated_and_filtered_administrator', 'localservice_and_service_sid_broker',
        'enrolled_task_acl', 'logged_off_owner_launch', 'network_efs_hkcu_profile', 'scm_start_stop_recovery', 'real_device_events')
    if ($report.schema_version -ne 1 -or $report.configuration -cne $Configuration -or
        $report.binary_sha256.ToLowerInvariant() -cne $BinarySha256 -or $report.native_probe.caller_sid -cne $CallerSid -or
        $report.qualification_status -cne 'pending_disposable_vm' -or
        $report.native_probe.multi_account_qualified -isnot [bool] -or $report.native_probe.multi_account_qualified -or
        $report.native_probe.unattended_launch_qualified -isnot [bool] -or $report.native_probe.unattended_launch_qualified -or
        @($report.pending_gates).Count -ne $pending.Count -or
        @($pending | Where-Object { $_ -cnotin $report.pending_gates }).Count) { throw 'Read-only probe provenance/gates mismatch.' }
    return $report
}
function Assert-QualificationDecision($Decision, [switch]$RequireQualified) {
    if ($Decision.local_passed -isnot [bool] -or -not $Decision.local_passed) { throw ('Local qualification failed: ' + ($Decision.failures -join '; ')) }
    # This harness has no authority to satisfy external gates, even if a caller
    # supplies a forged decision object with qualified=true or no pending list.
    if ($RequireQualified) { throw ('Release qualification pending: ' + ((Get-QualificationPendingGates) -join ', ')) }
}

Export-ModuleMember -Function Get-QualificationHash, Get-QualificationPath, New-QualificationArtifact, Test-QualificationArtifact,
    Write-QualificationJson, Get-QualificationSource, Get-QualificationCatalog, Get-QualificationPendingGates,
    Invoke-QualificationStep, Get-QualificationDecision, Read-FileQualification, Read-ProbeQualification,
    New-QualificationDirectory, Assert-QualificationDecision
