param(
    [ValidateSet('Debug', 'Release')][string]$Configuration = 'Debug',
    [switch]$SkipBuild,
    [switch]$RequireQualified
)
$ErrorActionPreference = 'Stop'
$repoPath = Split-Path $PSScriptRoot -Parent
& (Join-Path $PSScriptRoot 'test-service-boundaries.ps1') -Configuration $Configuration -SkipBuild:$SkipBuild
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
$binary = Join-Path $repoPath "build\tests\$Configuration\service_boundary.exe"
$raw = & $binary --probe
if ($LASTEXITCODE -ne 0) { throw 'Native service feasibility probe failed.' }
$probe = $raw | ConvertFrom-Json
if ($probe.schema_version -ne 1 -or -not $probe.caller_sid) { throw 'Invalid native probe report.' }
$directory = Join-Path $repoPath ('build\qualification\service-' + [Guid]::NewGuid().ToString('N'))
if (Test-Path -LiteralPath $directory) { throw 'Qualification output already exists.' }
New-Item -ItemType Directory -Path $directory -ErrorAction Stop | Out-Null
$report = [ordered]@{
    schema_version = 1
    observed_at_utc = [DateTime]::UtcNow.ToString('o')
    configuration = $Configuration
    binary_sha256 = (Get-FileHash -LiteralPath $binary -Algorithm SHA256).Hash
    os_version = [Environment]::OSVersion.Version.ToString()
    native_probe = $probe
    qualification_status = 'pending_disposable_vm'
    pending_gates = @('two_distinct_ordinary_accounts', 'elevated_and_filtered_administrator',
        'localservice_and_service_sid_broker', 'enrolled_task_acl', 'logged_off_owner_launch',
        'network_efs_hkcu_profile', 'scm_start_stop_recovery', 'real_device_events')
}
$path = Join-Path $directory 'report.json'
[IO.File]::WriteAllText($path, ($report | ConvertTo-Json -Depth 8))
Write-Output "Read-only feasibility report: $path"
Write-Output 'VM qualification remains pending; current-token/pipe/API checks do not establish unattended service operation.'
if ($RequireQualified) { throw 'Phase 1 qualification gate is pending; see plans/49-phase-1-windows-qualification.md.' }
