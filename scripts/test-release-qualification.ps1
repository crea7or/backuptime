Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$repository = Split-Path $PSScriptRoot -Parent
Import-Module (Join-Path $PSScriptRoot 'release\BackUpTime.Qualification.psm1')
$root = New-QualificationDirectory $repository ('build/tests/qualification-' + [Guid]::NewGuid().ToString('N'))
$script:checks = 0
function Check([bool]$Condition, [string]$Message) {
    if (-not $Condition) { throw "Release qualification regression: $Message (fixtures: $root)" }
    $script:checks++
}
function Reject([scriptblock]$Body, [string]$Message) {
    $rejected = $false
    try { & $Body | Out-Null } catch { $rejected = $true }
    Check $rejected $Message
}
function Clone($Value) { return ($Value | ConvertTo-Json -Depth 30 | ConvertFrom-Json) }
function Store([string]$Name, [string]$Text) {
    [BackUpTime.Deployment.PathPins]::WriteNew((Join-Path $root $Name), [Text.Encoding]::UTF8.GetBytes($Text))
}
Store 'evidence.log' 'native outcome'
$artifact = New-QualificationArtifact $root 'evidence.log'
Check (Test-QualificationArtifact $root $artifact) 'unchanged evidence accepted'
foreach ($name in @('../outside', '/absolute', 'a//b', 'a/./b', 'a/../b', 'C:/outside', 'evidence.log:stream', 'a\b')) {
    Reject { Get-QualificationPath $root $name } "unsafe reference $name rejected"
}
foreach ($property in @('sha256', 'bytes', 'name')) {
    $changed = Clone $artifact
    switch ($property) { 'sha256' { $changed.sha256 = '0' * 64 }; 'bytes' { $changed.bytes++ }; 'name' { $changed.name = 'missing.log' } }
    Check (-not (Test-QualificationArtifact $root $changed)) "changed $property rejected"
}
$changed = Clone $artifact
$changed.bytes = [double]$artifact.bytes
Check (-not (Test-QualificationArtifact $root $changed)) 'floating size rejected'
$changed = Clone $artifact
$changed | Add-Member extra 'untrusted'
Check (-not (Test-QualificationArtifact $root $changed)) 'extra artifact fields rejected'
[IO.File]::WriteAllText((Join-Path $root 'evidence.log'), 'altered bytes')
Check (-not (Test-QualificationArtifact $root $artifact)) 'on-disk evidence substitution rejected'
Store 'original.log' 'hard link evidence'
New-Item -ItemType HardLink -Path (Join-Path $root 'hardlink.log') -Target (Join-Path $root 'original.log') | Out-Null
Reject { New-QualificationArtifact $root 'hardlink.log' } 'hard-linked evidence rejected'
$target = Join-Path $root 'ordinary'
[void][IO.Directory]::CreateDirectory($target)
Store 'ordinary\item.log' 'junction evidence'
New-Item -ItemType Junction -Path (Join-Path $root 'junction') -Target $target | Out-Null
Reject { New-QualificationArtifact $root 'junction/item.log' } 'junction evidence rejected'
Reject { New-QualificationDirectory $root 'junction/outside' } 'directory creation cannot follow a junction'
Check (-not (Test-Path -LiteralPath (Join-Path $target 'outside'))) 'no directory created beyond rejected junction'
$created = New-QualificationDirectory $root 'nested/created'
Check ([IO.Directory]::Exists($created)) 'new nested output creation succeeds'
Reject { New-QualificationDirectory $root 'nested/created' } 'existing output directory rejected'

$source = [pscustomobject]@{ commit = 'a' * 40; build_inputs_sha256 = 'b' * 64; build_input_count = 500; dirty = $false }
$runs = @(foreach ($name in Get-QualificationCatalog) {
    Store ($name + '.log') 'real step output'
    Store ($name + '-bootstrap.log') ''
    [pscustomobject]@{ name = $name; exit_code = 0; timed_out = $false; unexpected_children = $false;
        all_processes_exited = $true; elapsed_ms = 1L; total_processes = 1; peak_job_commit_bytes = 500L;
        artifacts = @((New-QualificationArtifact $root ($name + '.log')), (New-QualificationArtifact $root ($name + '-bootstrap.log'))) }
})
$decision = Get-QualificationDecision $root $runs $source $source
Check ($decision.local_passed -and -not $decision.qualified -and $decision.pending_gates.Count -eq 7 -and
    $decision.status -ceq 'pending_external_qualification') 'local pass retains every external gate'
Assert-QualificationDecision $decision
Check $true 'normal local-pass exit policy succeeds'
Reject { Assert-QualificationDecision $decision -RequireQualified } 'require-qualified rejects missing external evidence'
$forged = [pscustomobject]@{ local_passed = $true; qualified = $true; pending_gates = @() }
Reject { Assert-QualificationDecision $forged -RequireQualified } 'forged external success cannot qualify release'
$failedDecision = Get-QualificationDecision $root $runs[1..7] $source $source
Reject { Assert-QualificationDecision $failedDecision } 'local failures produce failing exit policy'
Check (-not (Get-QualificationDecision $root $runs[1..7] $source $source).local_passed) 'missing required step rejected'
Check (-not (Get-QualificationDecision $root ($runs + $runs[0]) $source $source).local_passed) 'duplicate required step rejected'
Check (-not (Get-QualificationDecision $root $runs $source $source @('invalid nested report')).local_passed) 'semantic evidence failure retained'
foreach ($property in @('exit_code', 'timed_out', 'unexpected_children', 'all_processes_exited', 'elapsed_ms', 'total_processes', 'peak_job_commit_bytes', 'artifacts')) {
    $changedRuns = Clone $runs
    switch ($property) {
        'exit_code' { $changedRuns[0].exit_code = 7 }
        'timed_out' { $changedRuns[0].timed_out = $true }
        'unexpected_children' { $changedRuns[0].unexpected_children = $true }
        'all_processes_exited' { $changedRuns[0].all_processes_exited = $false }
        'elapsed_ms' { $changedRuns[0].elapsed_ms = -1 }
        'total_processes' { $changedRuns[0].total_processes = 0 }
        'peak_job_commit_bytes' { $changedRuns[0].peak_job_commit_bytes = 0 }
        'artifacts' { $changedRuns[0].artifacts = @($changedRuns[0].artifacts[0]) }
    }
    Check (-not (Get-QualificationDecision $root $changedRuns $source $source).local_passed) "invalid $property fails local gate"
}
$changedRuns = Clone $runs
$changedRuns[0].timed_out = 'false'
Check (-not (Get-QualificationDecision $root $changedRuns $source $source).local_passed) 'string boolean rejected'
$changedRuns[0].timed_out = $false
$changedRuns[0].exit_code = $false
Check (-not (Get-QualificationDecision $root $changedRuns $source $source).local_passed) 'boolean exit code rejected'
foreach ($property in @('commit', 'build_inputs_sha256', 'build_input_count')) {
    $changedSource = Clone $source
    if ($property -eq 'build_input_count') { $changedSource.$property++ } else { $changedSource.$property = $changedSource.$property.Replace($changedSource.$property[0], 'c') }
    Check (-not (Get-QualificationDecision $root $runs $source $changedSource).local_passed) "source $property drift rejected"
}
$dirty = Clone $source
$dirty.dirty = $true
Check ((Get-QualificationDecision $root $runs $dirty $dirty).pending_gates -contains 'clean_committed_candidate') 'dirty candidate explicitly pending'

$fileRuns = @('stress-1', 'benchmark-1', 'crash-stage', 'crash-recovery', 'unsafe-crash-id') | ForEach-Object {
    $code = if ($_ -eq 'crash-stage') { 77 } elseif ($_ -eq 'unsafe-crash-id') { 1 } else { 0 }
    [pscustomobject]@{ name = $_; exit_code = $code; expected_exit = $code; passed = $true }
}
$rows = @(foreach ($layout in @('flat', 'deep', 'wide', 'large', 'streams', 'cancellation')) {
    $phases = if ($layout -eq 'cancellation') { @('during-copy') } else { @('initial', 'unchanged', 'prune') }
    foreach ($phase in $phases) {
        [pscustomobject]@{ run = 'benchmark-1'; layout = $layout; phase = $phase; elapsed_us = 10;
            retained_records = 1; metadata_reads = 1; record_bytes = 16; peak_guard_handles = 2; peak_copy_stream_handles = 1;
            sampled_process_handles = 10; sampled_private_bytes = 100; sampled_working_set = 100 }
    }
})
$fileReport = [pscustomobject]@{ configuration = 'Debug'; binary_sha256 = 'c' * 64; failed_runs = 0; requested_toolset = 'v143';
    memory_sampling_ms = 5; run_id = 'd' * 32; runs = @($fileRuns); measurements = $rows }
$counter = 0
function ReadFixture($Value, [int]$Stress = 1, [int]$Benchmark = 1) {
    $script:counter++
    $path = Join-Path $root ("report-$script:counter.json")
    Write-QualificationJson $path $Value
    Read-FileQualification $path 'Debug' $Stress $Benchmark ('c' * 64)
}
Check ((ReadFixture $fileReport).measurements.Count -eq 16) 'complete benchmark matrix accepted'
Reject { ReadFixture $fileReport 0 1 } 'stress cannot be skipped'
Reject { ReadFixture $fileReport 1 0 } 'benchmarks cannot be skipped'
foreach ($case in @('wrong-binary', 'missing-stress', 'wrong-crash-exit', 'fake-expected', 'duplicate-row', 'missing-row', 'negative-metric', 'boolean-metric', 'stream-bound', 'guard-bound', 'missing-sample', 'missing-repeat')) {
    $bad = Clone $fileReport
    switch ($case) {
        'wrong-binary' { $bad.binary_sha256 = 'e' * 64 }
        'missing-stress' { $bad.runs = $bad.runs[1..4] }
        'wrong-crash-exit' { $bad.runs[2].exit_code = 0 }
        'fake-expected' { $bad.runs[2].expected_exit = 0; $bad.runs[2].exit_code = 0 }
        'duplicate-row' { $bad.measurements[1] = Clone $bad.measurements[0] }
        'missing-row' { $bad.measurements = $bad.measurements[1..15] }
        'negative-metric' { $bad.measurements[0].metadata_reads = -1 }
        'boolean-metric' { $bad.measurements[0].record_bytes = $true }
        'stream-bound' { $bad.measurements[0].peak_copy_stream_handles = 2 }
        'guard-bound' { $bad.measurements[0].peak_guard_handles = 16385 }
        'missing-sample' { $bad.measurements[0].sampled_private_bytes = 0 }
    }
    if ($case -eq 'missing-repeat') { Reject { ReadFixture $bad 1 2 } $case }
    else { Reject { ReadFixture $bad } $case }
}
$probe = [pscustomobject]@{ schema_version = 1; configuration = 'Debug'; binary_sha256 = 'c' * 64;
    native_probe = [pscustomobject]@{ caller_sid = 'S-1-5-21-100'; multi_account_qualified = $false; unattended_launch_qualified = $false };
    qualification_status = 'pending_disposable_vm'; pending_gates = @('two_distinct_ordinary_accounts', 'elevated_and_filtered_administrator',
        'localservice_and_service_sid_broker', 'enrolled_task_acl', 'logged_off_owner_launch', 'network_efs_hkcu_profile', 'scm_start_stop_recovery', 'real_device_events') }
function ProbeFixture($Value) {
    $script:counter++
    $path = Join-Path $root ("probe-$script:counter.json")
    Write-QualificationJson $path $Value
    Read-ProbeQualification $path 'Debug' ('c' * 64) 'S-1-5-21-100'
}
Check ((ProbeFixture $probe).qualification_status -ceq 'pending_disposable_vm') 'read-only probe remains pending'
foreach ($case in @('binary', 'identity', 'claimed-qualified', 'string-boolean', 'missing-gate', 'substituted-gate', 'status')) {
    $bad = Clone $probe
    switch ($case) {
        'binary' { $bad.binary_sha256 = 'f' * 64 }
        'identity' { $bad.native_probe.caller_sid = 'S-1-5-21-200' }
        'claimed-qualified' { $bad.native_probe.multi_account_qualified = $true }
        'string-boolean' { $bad.native_probe.unattended_launch_qualified = 'false' }
        'missing-gate' { $bad.pending_gates = $bad.pending_gates[1..7] }
        'substituted-gate' { $bad.pending_gates[0] = $bad.pending_gates[1] }
        'status' { $bad.qualification_status = 'qualified' }
    }
    Reject { ProbeFixture $bad } "probe $case rejected"
}

# Real contained children, always disposable: no service/task/account operations.
$native = [BackUpTime.Qualification.ContainedProcess]::Run('exit 7', $repository, 10000)
Check ($native.ExitCode -eq 7 -and -not $native.TimedOut -and -not $native.UnexpectedChildren -and
    $native.AllProcessesExited -and $native.TotalProcesses -ge 1 -and $native.PeakJobMemoryBytes -gt 0) 'native nonzero exit and accounting preserved'
$childBody = [Convert]::ToBase64String([Text.Encoding]::Unicode.GetBytes('Start-Sleep -Seconds 30'))
$spawn = '$child=Start-Process -FilePath (Join-Path $PSHOME "powershell.exe") -ArgumentList "-NoProfile -NonInteractive -EncodedCommand ' +
    $childBody + '" -WindowStyle Hidden -PassThru; '
$pidPath = Join-Path $root 'child.pid'
$writePid = '[IO.File]::WriteAllText(''' + $pidPath.Replace("'", "''") + ''', [string]$child.Id); '
$native = [BackUpTime.Qualification.ContainedProcess]::Run(($spawn + $writePid + 'Start-Sleep -Seconds 30'), $repository, 3000)
Check ($native.ExitCode -eq 124 -and $native.TimedOut -and $native.AllProcessesExited -and
    $native.TotalProcesses -ge 2) 'timeout terminates the assigned process tree'
Check (Test-Path -LiteralPath $pidPath) 'timeout fixture reached child creation'
$childId = [int][IO.File]::ReadAllText($pidPath)
Check ($null -eq (Get-Process -Id $childId -ErrorAction SilentlyContinue)) 'spawned grandchild actually gone after timeout'
$native = [BackUpTime.Qualification.ContainedProcess]::Run(($spawn + 'exit 0'), $repository, 10000)
Check ($native.ExitCode -eq 0 -and $native.UnexpectedChildren -and $native.AllProcessesExited) 'successful root cannot conceal a surviving child'
for ($repeat = 0; $repeat -lt 10; $repeat++) {
    $native = [BackUpTime.Qualification.ContainedProcess]::Run('exit 0', $repository, 10000)
    Check ($native.ExitCode -eq 0 -and -not $native.UnexpectedChildren -and $native.AllProcessesExited) 'short-lived process accounting drains normally'
}
$quotedScript = Join-Path $root "quoted ' fixture.ps1"
$text = @'
param([string]$Value, [switch]$Enabled, [int]$Number)
if ($Value -cne 'literal '' $() ` text' -or -not $Enabled -or $Number -ne 17) { throw 'Parameter binding changed.' }
Write-Output 'literal parameter verified'
exit 0
'@
[IO.File]::WriteAllText($quotedScript, $text)
$step = Invoke-QualificationStep $root 'literal-parameters' $quotedScript @{ Value = 'literal '' $() ` text'; Enabled = $true; Number = 17 } 10000
Check ($step.exit_code -eq 0 -and -not $step.timed_out -and -not $step.unexpected_children -and $step.all_processes_exited) 'named parameter and switch binding preserves literal input'
Check ((Get-Content -LiteralPath (Join-Path $root 'literal-parameters.log') -Raw) -match 'literal parameter verified') 'script output captured'
foreach ($item in $step.artifacts) { Check (Test-QualificationArtifact $root $item) 'native log hash verified' }
Reject { Invoke-QualificationStep $root 'literal-parameters' $quotedScript } 'existing evidence never overwritten'
$before = Get-QualificationSource
$after = Get-QualificationSource
Check ($before.commit -ceq $after.commit -and $before.build_inputs_sha256 -ceq $after.build_inputs_sha256 -and
    $before.build_input_count -ge 100) 'live build-input fingerprint reproducible'
Write-Output "Release qualification regressions passed: $script:checks checks. Fixtures: $root"
