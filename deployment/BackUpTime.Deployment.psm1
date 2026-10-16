Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

function Assert-DeploymentOwner([string]$Sid) {
    $value = New-Object Security.Principal.SecurityIdentifier($Sid)
    if ($value.Value -ne $Sid -or $Sid -in @('S-1-5-18', 'S-1-5-19', 'S-1-5-20') -or
        $Sid -like 'S-1-5-80-*' -or $Sid -like 'S-1-5-32-*') {
        throw 'An explicit user owner SID is required.'
    }
}

function New-BackUpTimeOwnerTask {
    param([string]$OwnerSid, [string]$BinaryDirectory,
        [ValidateSet('Password', 'Interactive')][string]$LogonMode = 'Password', [string]$ServiceSid)
    Assert-DeploymentOwner $OwnerSid
    [void](New-Object Security.Principal.SecurityIdentifier($ServiceSid))
    if ($ServiceSid -notlike 'S-1-5-80-*' -or -not [IO.Path]::IsPathRooted($BinaryDirectory) -or
        $BinaryDirectory.Contains('"')) { throw 'Fixed protected worker directory and service SID are required.' }
    [pscustomobject]@{
        OwnerSid = $OwnerSid
        Name = "\CEZEO\BackUpTime\$OwnerSid"
        Executable = Join-Path $BinaryDirectory 'BackUp.Worker.exe'
        Arguments = '--ticket $(Arg0)'
        Directory = $BinaryDirectory
        LogonMode = $LogonMode
        LeastPrivilege = $true
        Parallel = $true
        AllowDemandStart = $true
        ExecutionTimeLimit = 'PT0S'
        Triggers = @()
        BatteryCondition = $false
        IdleCondition = $false
        NetworkCondition = $false
        # Principal may read/run its fixed task, but cannot alter its action.
        Security = "O:BAD:P(A;;FA;;;SY)(A;;FA;;;BA)(A;;GRGX;;;$ServiceSid)(A;;GRGX;;;$OwnerSid)"
    }
}

function Get-BackUpTimeDeploymentSteps {
    param([ValidateSet('Install', 'Upgrade', 'Enroll', 'Rollback', 'Uninstall')][string]$Operation, [hashtable]$Options = @{})
    if ($Options.ContainsKey('RecoverPending') -and $Options.RecoverPending -and $Options.ContainsKey('Imports') -and $Options.Imports) {
        throw 'Reconcile the preserved migration ID explicitly before recovering deployment; never import again with a new ID.'
    }
    if ($Operation -in @('Install', 'Upgrade')) {
        if (-not $Options.ContainsKey('ConfirmLegacyCutover') -or -not $Options.ConfirmLegacyCutover) {
            throw 'Confirm legacy scheduler and startup cutover explicitly.'
        }
        if ($Operation -eq 'Install' -and -not ($Options.ContainsKey('Imports') -and $Options.Imports) -and
            -not ($Options.ContainsKey('NoLegacyData') -and $Options.NoLegacyData)) {
            throw 'Select owner-bound imports or explicitly choose a clean installation.'
        }
    }
    $steps = @('AssertElevation', 'Preflight', 'AcquireDeploymentLock', 'BeginPending', 'StopService', 'QuiesceOwners',
        'AcquireExecutionOwner', 'Snapshot')
    switch ($Operation) {
        { $_ -in @('Install', 'Upgrade') } {
            $steps += @('StagePackage', 'ConfigureDisabled', 'InstallBinaries')
            if ($Options.ContainsKey('Imports') -and $Options.Imports) { $steps += @('ReleaseExecutionOwner', 'StageImports', 'AcquireExecutionOwner') }
            $steps += @('CheckStore', 'CheckLegacyStopped', 'PublishActive', 'ReleaseExecutionOwner', 'StartService')
        }
        'Enroll' {
            $steps += @('EnrollOwner', 'CheckStore', 'PublishActive', 'ReleaseExecutionOwner', 'StartService')
        }
        'Rollback' {
            $steps += @('ReleaseExecutionOwner', 'ExportOwners', 'AcquireExecutionOwner', 'RestoreBinaries', 'MarkRolledBack')
        }
        'Uninstall' {
            $steps += @('ReleaseExecutionOwner', 'ExportOwners', 'AcquireExecutionOwner', 'RemoveRegistration', 'MarkRemoved')
        }
    }
    $steps
}

function Invoke-BackUpTimeDeployment {
    param([ValidateSet('Install', 'Upgrade', 'Enroll', 'Rollback', 'Uninstall')][string]$Operation,
        [Parameter(Mandatory = $true)][hashtable]$Backend, [hashtable]$Options = @{})
    $steps = @(Get-BackUpTimeDeploymentSteps -Operation $Operation -Options $Options)
    foreach ($name in @($steps + @('EnsureStopped', 'RecordFailure', 'Complete'))) {
        if ($name -ne 'ReleaseExecutionOwner' -and -not $Backend.ContainsKey($name)) { throw "Missing deployment backend: $name" }
    }
    $deployment = $null
    $execution = $null
    $context = $null
    $stage = 'preflight'
    try {
        foreach ($stage in $steps) {
            switch ($stage) {
                'AcquireDeploymentLock' {
                    $deployment = & $Backend[$stage] $Operation $Options
                    if (-not $deployment) { throw 'Deployment lock was not acquired.' }
                }
                'AcquireExecutionOwner' {
                    $execution = & $Backend[$stage] $context
                    if (-not $execution) { throw 'Execution owner was not acquired.' }
                }
                'ReleaseExecutionOwner' {
                    if (-not $execution) { throw 'Execution owner is missing at release.' }
                    $execution.Dispose()
                    $execution = $null
                }
                'BeginPending' {
                    $context = & $Backend[$stage] $Operation $Options
                    if (-not $context) { throw 'Missing durable deployment context.' }
                }
                default { & $Backend[$stage] $context $Options | Out-Null }
            }
        }
        $stage = 'Complete'
        & $Backend.Complete $context | Out-Null
        [pscustomobject]@{ Operation = $Operation; Id = $context.Id; Status = 'complete' }
    } catch {
        $original = $_
        if ($execution) { $execution.Dispose(); $execution = $null }
        if ($context) {
            $cleanup = $null
            try { & $Backend.EnsureStopped $context | Out-Null } catch { $cleanup = $_.Exception.Message }
            try { & $Backend.RecordFailure $context $stage $original.Exception.Message $cleanup | Out-Null }
            catch { Write-Warning 'Deployment failure could not be recorded; retain existing journal and snapshots.' }
            if ($cleanup) { Write-Warning "Deployment remains pending; stopping also failed: $cleanup" }
        }
        throw $original
    } finally {
        if ($execution) { $execution.Dispose() }
        if ($deployment) { $deployment.Dispose() }
    }
}

Export-ModuleMember -Function Assert-DeploymentOwner, New-BackUpTimeOwnerTask, Get-BackUpTimeDeploymentSteps, Invoke-BackUpTimeDeployment
