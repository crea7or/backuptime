param([ValidateSet('Debug', 'Release')][string]$Configuration = 'Debug')
$ErrorActionPreference = 'Stop'
$repoPath = Split-Path $PSScriptRoot -Parent
$lines = & (Join-Path $PSScriptRoot 'qualify-service.ps1') -Configuration $Configuration -SkipBuild
$reportLine = @($lines | Where-Object { $_ -like 'Read-only feasibility report: *' })
if ($reportLine.Count -ne 1) { throw 'Qualification harness did not return exactly one report.' }
$reportPath = $reportLine[0].Substring('Read-only feasibility report: '.Length)
$report = Get-Content -Raw -LiteralPath $reportPath | ConvertFrom-Json
$identity = [Security.Principal.WindowsIdentity]::GetCurrent()
try { $expectedSid = $identity.User.Value }
finally { $identity.Dispose() }
$binary = Join-Path $repoPath "build\tests\$Configuration\service_boundary.exe"
if ($report.schema_version -ne 1 -or $report.native_probe.caller_sid -ne $expectedSid -or
    $report.binary_sha256 -ne (Get-FileHash -LiteralPath $binary -Algorithm SHA256).Hash) {
    throw 'Qualification report lost native identity, schema or executable provenance.'
}
if ($report.qualification_status -ne 'pending_disposable_vm' -or $report.native_probe.multi_account_qualified -ne $false -or
    $report.native_probe.unattended_launch_qualified -ne $false -or $report.pending_gates.Count -ne 8) {
    throw 'Local probe incorrectly claimed Windows service qualification.'
}
$rejected = $false
try { & (Join-Path $PSScriptRoot 'qualify-service.ps1') -Configuration $Configuration -SkipBuild -RequireQualified | Out-Null }
catch {
    if ($_.Exception.Message -notlike 'Phase 1 qualification gate is pending*') { throw }
    $rejected = $true
}
if (-not $rejected) { throw 'Missing VM evidence passed the qualification gate.' }
Write-Output 'Service qualification harness: provenance, pending status and missing-evidence rejection passed.'
