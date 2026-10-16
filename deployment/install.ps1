param(
    [Parameter(Mandatory = $true)][ValidateSet('Install', 'Upgrade', 'Enroll', 'Rollback', 'Uninstall')][string]$Operation,
    [string]$Package, [string]$Imports, [switch]$NoLegacyData, [switch]$ConfirmLegacyCutover,
    [string]$OwnerSid, [ValidateSet('Password', 'Interactive')][string]$LogonMode = 'Password',
    [PSCredential]$Credential, [string]$RollbackId, [switch]$RecoverPending,
    [switch]$Apply, [switch]$DisposableVm
)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
Import-Module (Join-Path $PSScriptRoot 'BackUpTime.Deployment.psm1')
if ($Operation -in @('Install', 'Upgrade')) {
    if (-not $Package) { throw 'Select a release package directory.' }
    if ($Imports -and $NoLegacyData) { throw 'Choose imports or a clean installation.' }
} elseif ($Package -or $Imports -or $NoLegacyData -or $ConfirmLegacyCutover) { throw 'Package/import options apply only to installation or upgrade.' }
if ($Operation -ne 'Enroll' -and ($OwnerSid -or $Credential -or $PSBoundParameters.ContainsKey('LogonMode'))) { throw 'Owner enrollment options apply only to Enroll.' }
if ($Operation -eq 'Enroll') { Assert-DeploymentOwner $OwnerSid }
if (($Operation -eq 'Rollback') -ne [bool]$RollbackId) { throw 'Rollback requires its retained deployment ID; other operations cannot use it.' }
$settings = @{ Operation = $Operation; Package = $Package; Imports = $Imports; NoLegacyData = [bool]$NoLegacyData;
    ConfirmLegacyCutover = [bool]$ConfirmLegacyCutover; OwnerSid = $OwnerSid; LogonMode = $LogonMode; Credential = $Credential;
    RollbackId = $RollbackId; RecoverPending = [bool]$RecoverPending }
$steps = @(Get-BackUpTimeDeploymentSteps $Operation $settings)
if (-not $Apply) {
    [pscustomobject]@{ Operation = $Operation; Mode = 'plan only'; Steps = $steps; Qualification = 'plans 49/57 pending; -Apply requires -DisposableVm' }
    return
}
if (-not $DisposableVm) { throw 'Live deployment is restricted to an explicitly selected disposable Windows VM until plans 49/57 qualify release.' }
Import-Module (Join-Path $PSScriptRoot 'BackUpTime.Native.psm1')
$native = New-BackUpTimeNativeBackend $settings
try { Invoke-BackUpTimeDeployment $Operation $native.Backend $settings }
finally { if ($native.State.Pins) { $native.State.Pins.Dispose() } }
