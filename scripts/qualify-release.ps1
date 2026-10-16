param(
    [ValidateRange(1, 100)][int]$StressRuns = 5,
    [ValidateRange(1, 20)][int]$BenchmarkRuns = 2,
    [ValidateRange(10000, 3600000)][int]$StepTimeoutMs = 900000,
    [switch]$RequireQualified
)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$repository = Split-Path $PSScriptRoot -Parent
Import-Module (Join-Path $PSScriptRoot 'release\BackUpTime.Qualification.psm1')
Import-Module (Join-Path $repository 'deployment\BackUpTime.Package.psm1')
$runId = [Guid]::NewGuid().ToString('N')
$root = New-QualificationDirectory $repository ('build/qualification/release-' + $runId)
$pins = New-Object BackUpTime.Deployment.PathPins
$started = [DateTime]::UtcNow.ToString('o')
$before = Get-QualificationSource
$runs = New-Object Collections.Generic.List[object]
$errors = New-Object Collections.Generic.List[string]
$binaries = New-Object Collections.Generic.List[object]
$nested = New-Object Collections.Generic.List[object]
$identity = [Security.Principal.WindowsIdentity]::GetCurrent()
try { $callerSid = $identity.User.Value } finally { $identity.Dispose() }

function Step([string]$Name, [string]$Script, [hashtable]$Parameters = @{}) {
    Write-Output "Running $Name"
    try {
        $run = Invoke-QualificationStep $root $Name (Join-Path $PSScriptRoot $Script) $Parameters $StepTimeoutMs
        $runs.Add($run)
        if ($run.exit_code -ne 0 -or $run.timed_out -or $run.unexpected_children -or -not $run.all_processes_exited) {
            $errors.Add("$Name native execution failed; see its log and accounting")
        }
    } catch { $errors.Add("${Name}: $($_.Exception.Message)") }
}
function Snapshot([string]$From, [string]$Name) {
    $bytes = [BackUpTime.Deployment.PathPins]::Read($From, 268435456)
    $path = Get-QualificationPath $root $Name
    [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($path))
    [BackUpTime.Deployment.PathPins]::WriteNew($path, $bytes)
    return New-QualificationArtifact $root $Name
}
function FindReport([string]$StepName, [string]$Prefix, [string]$DirectoryPattern) {
    $log = Get-QualificationPath $root ($StepName + '.log')
    $lines = @(Get-Content -LiteralPath $log | Where-Object { $_.StartsWith($Prefix, [StringComparison]::Ordinal) })
    if ($lines.Count -ne 1) { throw 'Exactly one nested report is required.' }
    $path = [BackUpTime.Deployment.PathPins]::Ordinary($lines[0].Substring($Prefix.Length))
    $parent = Join-Path $repository 'build\qualification'
    $pattern = '^' + [regex]::Escape($parent) + '\\' + $DirectoryPattern + '\\report\.json$'
    if ($path -cnotmatch $pattern) { throw 'Nested report must belong to the disposable qualification tree.' }
    return $path
}
try {
    $pins.Directory($root)
    Step 'format' 'format.ps1' @{ Check = $true }
    foreach ($configuration in @('Debug', 'Release')) {
        $key = $configuration.ToLowerInvariant()
        Step $key 'test.ps1' @{ Configuration = $configuration; PlatformToolset = 'v143' }
        try {
            foreach ($name in @('BackUp.exe', 'BackUp.Service.exe', 'BackUp.Worker.exe', 'BackUp.Session.exe', 'BackUp.Migrate.exe')) {
                $path = Join-Path $repository "build\x64\$configuration\$name"
                $bytes = [BackUpTime.Deployment.PathPins]::Read($path, 268435456)
                Assert-BackUpTimePe $bytes
                $binaries.Add([pscustomobject]@{ configuration = $configuration; name = $name; bytes = $bytes.Length;
                    sha256 = Get-QualificationHash $bytes; file_version = [Diagnostics.FileVersionInfo]::GetVersionInfo($path).FileVersion })
            }
        } catch { $errors.Add("${key} binary inventory: $($_.Exception.Message)") }
        Step "files-$key" 'qualify-files.ps1' @{ Configuration = $configuration; PlatformToolset = 'v143'; SkipBuild = $true;
            StressRuns = $StressRuns; BenchmarkRuns = $BenchmarkRuns }
        try {
            $path = FindReport "files-$key" 'Report: ' '[a-f0-9]{32}'
            $binary = Join-Path $repository "build\tests\$configuration\regression.exe"
            $hash = Get-QualificationHash ([BackUpTime.Deployment.PathPins]::Read($binary, 268435456))
            $report = Read-FileQualification $path $configuration $StressRuns $BenchmarkRuns $hash
            $directory = [IO.Path]::GetDirectoryName($path)
            $artifacts = @((Snapshot $path "files-$key/report.json"),
                (Snapshot (Join-Path $directory 'measurements.csv') "files-$key/measurements.csv"))
            foreach ($run in $report.runs) {
                # Do not follow an arbitrary producer-supplied log reference.
                foreach ($stream in @('stdout', 'stderr')) {
                    $suffix = if ($stream -eq 'stderr') { '.stderr.log' } else { '.log' }
                    $expected = Join-Path $directory ($run.name + $suffix)
                    if ($run.$stream -cne $expected) { throw 'Nested log substitution.' }
                    $artifacts += Snapshot $expected ("files-$key/" + $run.name + $suffix)
                }
            }
            $nested.Add([pscustomobject]@{ name = "files-$key"; binary_sha256 = $hash; artifacts = $artifacts;
                cache = $report.cache_control; durability = $report.durability; unqualified = $report.unqualified })
        } catch { $errors.Add("files-${key} evidence: $($_.Exception.Message)") }
        Step "probe-$key" 'qualify-service.ps1' @{ Configuration = $configuration; SkipBuild = $true }
        try {
            $path = FindReport "probe-$key" 'Read-only feasibility report: ' 'service-[a-f0-9]{32}'
            $binary = Join-Path $repository "build\tests\$configuration\service_boundary.exe"
            $hash = Get-QualificationHash ([BackUpTime.Deployment.PathPins]::Read($binary, 268435456))
            [void](Read-ProbeQualification $path $configuration $hash $callerSid)
            $nested.Add([pscustomobject]@{ name = "probe-$key"; binary_sha256 = $hash;
                artifacts = @((Snapshot $path "probe-$key/report.json")) })
        } catch { $errors.Add("probe-${key} evidence: $($_.Exception.Message)") }
    }
    Step 'package' 'package.ps1' @{ OutputDirectory = (Join-Path $root 'package'); ExcludeArchive = $true }
    try {
        $package = Read-BackUpTimePackage (Join-Path $root 'package')
        if ($package.Archive -cne 'excluded') { throw 'Local package must explicitly exclude unqualified archive support.' }
        $artifacts = @((New-QualificationArtifact $root 'package/package.json'))
        foreach ($name in $package.Files.Keys) { $artifacts += New-QualificationArtifact $root ('package/' + $name.Replace('\', '/')) }
        $nested.Add([pscustomobject]@{ name = 'package'; archive = 'excluded'; build = $package.Build; artifacts = $artifacts })
    } catch { $errors.Add("package evidence: $($_.Exception.Message)") }
} catch { $errors.Add("qualification orchestration: $($_.Exception.Message)") }
finally {
    try {
        # Recheck every retained snapshot immediately before publishing the index.
        foreach ($item in $nested) { foreach ($artifact in $item.artifacts) {
            if (-not (Test-QualificationArtifact $root $artifact)) { $errors.Add("Changed nested evidence: $($artifact.name)") }
        } }
        $after = Get-QualificationSource
        $decision = Get-QualificationDecision $root $runs.ToArray() $before $after $errors.ToArray()
        $report = [ordered]@{ schema_version = 1; run_id = $runId; started_utc = $started; completed_utc = [DateTime]::UtcNow.ToString('o');
            os_version = [Environment]::OSVersion.VersionString; powershell = $PSVersionTable.PSVersion.ToString();
            platform = 'x64'; requested_toolset = 'v143'; stress_runs = $StressRuns; benchmark_runs = $BenchmarkRuns;
            source_before = $before; source_after = $after; binaries = $binaries.ToArray(); runs = $runs.ToArray(); evidence = $nested.ToArray();
            decision = $decision; evidence_limits = 'Hashes detect changed bytes; they are not publisher authentication. Local runs do not qualify real accounts/providers, archive ABI or a matched performance baseline.' }
        Write-QualificationJson (Join-Path $root 'report.json') $report
        Write-Output "Release evidence: $root\report.json"
        Write-Output "Status: $($decision.status); local checks passed: $($decision.local_passed)"
    } finally { $pins.Dispose() }
}
Assert-QualificationDecision $decision -RequireQualified:$RequireQualified
exit 0
