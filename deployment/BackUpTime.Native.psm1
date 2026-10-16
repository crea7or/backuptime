Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
Import-Module (Join-Path $PSScriptRoot 'BackUpTime.Package.psm1')
Import-Module (Join-Path $PSScriptRoot 'BackUpTime.Deployment.psm1')
$script:systemSid = 'S-1-5-18'
$script:adminSid = 'S-1-5-32-544'
$script:serviceSid = 'S-1-5-80-19151803-2434453642-3304086091-1395590036-3349813560'
$script:utf8 = New-Object Text.UTF8Encoding($false, $true)

function Assert-ProductAcl([string]$Path, [bool]$Private) {
    $pins = New-Object BackUpTime.Deployment.PathPins
    try {
        if ([IO.Directory]::Exists($Path)) { $pins.Directory($Path) } else { $pins.File($Path) }
        $acl = Get-Acl -LiteralPath $Path
        $allowed = @($script:systemSid, $script:adminSid, $script:serviceSid)
        # Runtime-created objects have the broker account as owner, with the
        # service SID as their inherited access entry. No shared-account ACE added.
        if ($acl.GetOwner([Security.Principal.SecurityIdentifier]).Value -notin ($allowed + 'S-1-5-19')) { throw 'Untrusted product object owner.' }
        $write = [int64]([Security.AccessControl.FileSystemRights]::Write -bor [Security.AccessControl.FileSystemRights]::Delete -bor
            [Security.AccessControl.FileSystemRights]::DeleteSubdirectoriesAndFiles -bor [Security.AccessControl.FileSystemRights]::ChangePermissions -bor
            [Security.AccessControl.FileSystemRights]::TakeOwnership)
        foreach ($rule in $acl.GetAccessRules($true, $true, [Security.Principal.SecurityIdentifier])) {
            if ($rule.AccessControlType -eq 'Allow' -and $rule.IdentityReference.Value -notin $allowed -and
                ($Private -or (([int64]$rule.FileSystemRights -band $write) -ne 0))) { throw 'Untrusted product access entry.' }
        }
    } finally { $pins.Dispose() }
}

function New-ProductDirectoryAcl([ValidateSet('Binary', 'Parent', 'RuntimeRoot', 'Deployment', 'Journal')][string]$Role) {
    $acl = New-Object Security.AccessControl.DirectorySecurity
    $inherit = [Security.AccessControl.InheritanceFlags]'ContainerInherit, ObjectInherit'
    $acl.SetAccessRuleProtection($true, $false)
    $acl.SetOwner((New-Object Security.Principal.SecurityIdentifier($script:adminSid)))
    foreach ($sid in @($script:systemSid, $script:adminSid)) {
        $acl.AddAccessRule((New-Object Security.AccessControl.FileSystemAccessRule((New-Object Security.Principal.SecurityIdentifier($sid)),
            'FullControl', $inherit, 'None', 'Allow')))
    }
    $service = New-Object Security.Principal.SecurityIdentifier($script:serviceSid)
    if ($Role -ne 'Journal') {
        if ($Role -eq 'RuntimeRoot') {
            # Service can create its runtime children, but cannot delete/replace
            # admin-owned deployment or policy nodes in the root.
            $acl.AddAccessRule((New-Object Security.AccessControl.FileSystemAccessRule($service, 'ReadAndExecute, Write', 'None', 'None', 'Allow')))
            $acl.AddAccessRule((New-Object Security.AccessControl.FileSystemAccessRule($service, 'FullControl', 'ObjectInherit', 'InheritOnly', 'Allow')))
            $acl.AddAccessRule((New-Object Security.AccessControl.FileSystemAccessRule($service, 'Modify', 'ContainerInherit', 'InheritOnly', 'Allow')))
        } else {
            $acl.AddAccessRule((New-Object Security.AccessControl.FileSystemAccessRule($service, 'ReadAndExecute', $inherit, 'None', 'Allow')))
        }
    }
    if ($Role -eq 'Binary') {
        $acl.AddAccessRule((New-Object Security.AccessControl.FileSystemAccessRule((New-Object Security.Principal.SecurityIdentifier('S-1-5-11')),
            'ReadAndExecute', $inherit, 'None', 'Allow')))
    }
    return $acl
}
function Assert-ProductRoleAcl([string]$Path, [string]$Role) {
    Assert-ProductAcl $Path ($Role -ne 'Binary')
    $acl = Get-Acl -LiteralPath $Path
    if ($acl.GetOwner([Security.Principal.SecurityIdentifier]).Value -notin @($script:systemSid, $script:adminSid)) { throw 'Untrusted installation metadata owner.' }
    foreach ($rule in $acl.GetAccessRules($true, $true, [Security.Principal.SecurityIdentifier])) {
        if ($rule.AccessControlType -ne 'Allow' -or $rule.IdentityReference.Value -ne $script:serviceSid) { continue }
        $mask = [int64]$rule.FileSystemRights
        $inheritOnly = ($rule.PropagationFlags -band [Security.AccessControl.PropagationFlags]::InheritOnly) -ne 0
        $forbidden = if ($Role -eq 'RuntimeRoot' -and $inheritOnly) { 0L }
            elseif ($Role -eq 'RuntimeRoot') { 0x000d0040L } # delete, delete-child, write-DAC, write-owner
            else { 0x000d0156L } # additionally write-data/append/EA/attributes
        if ($Role -eq 'Journal' -or ($mask -band $forbidden)) { throw 'Service can modify privileged installation metadata.' }
    }
}
function New-ProductDirectory([string]$Path, [bool]$Private, [string]$Role = '') {
    if (-not $Role) { $Role = if ($Private) { 'Journal' } else { 'Binary' } }
    if ([BackUpTime.Deployment.PathPins]::Exists($Path)) { Assert-ProductRoleAcl $Path $Role; return }
    $parent = [IO.Path]::GetDirectoryName($Path)
    $pins = New-Object BackUpTime.Deployment.PathPins
    try {
        $pins.Directory($parent)
        $acl = New-ProductDirectoryAcl $Role
        [void][IO.Directory]::CreateDirectory($Path, $acl)
        Assert-ProductRoleAcl $Path $Role
    } finally { $pins.Dispose() }
}

function Read-ProductJson([string]$Path, [int]$Maximum = 16777216) {
    Assert-ProductAcl $Path $true
    $bytes = [BackUpTime.Deployment.PathPins]::Read($Path, $Maximum)
    $script:utf8.GetString($bytes) | ConvertFrom-Json
}
function New-ProductFileAcl([ValidateSet('Journal', 'Policy', 'Binary', 'Runtime')][string]$Role) {
    $sddl = 'O:BAD:P(A;;FA;;;SY)(A;;FA;;;BA)'
    if ($Role -eq 'Runtime') { $sddl += "(A;;FA;;;$script:serviceSid)" }
    elseif ($Role -eq 'Policy') { $sddl += "(A;;FR;;;$script:serviceSid)" }
    elseif ($Role -eq 'Binary') { $sddl += "(A;;FRFX;;;$script:serviceSid)(A;;FRFX;;;AU)" }
    $security = New-Object Security.AccessControl.FileSecurity
    $security.SetSecurityDescriptorSddlForm($sddl,
        ([Security.AccessControl.AccessControlSections]::Owner -bor [Security.AccessControl.AccessControlSections]::Access))
    return $security
}
function Write-ProductFile([string]$Path, [byte[]]$Bytes) {
    [BackUpTime.Deployment.PathPins]::WriteNew($Path, $Bytes, (New-ProductFileAcl Journal))
}
function Publish-ProductJson([string]$Path, $Value) {
    if ([IO.File]::Exists($Path)) { Assert-ProductAcl $Path $true }
    $bytes = $script:utf8.GetBytes(($Value | ConvertTo-Json -Depth 32 -Compress))
    $policy = [IO.Path]::GetFileName($Path) -cin @('service.json', 'current.json')
    $role = if ($policy) { 'Policy' } else { 'Journal' }
    if ([BackUpTime.Deployment.PathPins]::Exists($Path)) { Assert-ProductRoleAcl $Path $(if ($policy) { 'Deployment' } else { 'Journal' }) }
    [BackUpTime.Deployment.PathPins]::Publish($Path, $bytes, (New-ProductFileAcl $role))
}
function Write-ProductPackage([string]$Directory, $Package) {
    New-ProductDirectory $Directory $true
    New-ProductDirectory (Join-Path $Directory 'Languages') $true
    New-ProductDirectory (Join-Path $Directory 'deployment') $true
    foreach ($name in $Package.Files.Keys) { Write-ProductFile (Join-Path $Directory $name) $Package.Files[$name] }
    Write-ProductFile (Join-Path $Directory 'package.json') $Package.Manifest
    $verified = Read-BackUpTimePackage $Directory
    if ($verified.Hash -cne $Package.Hash) { throw 'Staged package changed.' }
}
function Select-RecoveryPackage($Candidates, [scriptblock]$Read) {
    $errors = New-Object Collections.Generic.List[string]
    foreach ($candidate in $Candidates) {
        try {
            if (@($candidate.Hashes).Count -eq 0 -or @($candidate.Hashes | Where-Object { $_ -cnotmatch '^[0-9a-f]{64}$' }).Count) { throw 'Invalid trusted recovery digest.' }
            $package = & $Read $candidate
            if ($package.Hash -cnotin @($candidate.Hashes)) { throw 'Recovery package differs from its protected journal digest.' }
            return $package
        } catch {
            $exception = $_.Exception
            while ($exception.InnerException) { $exception = $exception.InnerException }
            if (($exception -is [ComponentModel.Win32Exception] -and $exception.NativeErrorCode -notin @(2, 3)) -or
                $exception.Message -match 'Untrusted|Linked or unexpected|Invalid trusted recovery') { throw }
            $errors.Add($exception.Message)
        }
    }
    throw ('No complete retained recovery package; preserve evidence and reconcile offline. ' + ($errors -join ' / '))
}
function Read-RecoveryPackage($Candidates) {
    Select-RecoveryPackage $Candidates {
        param($Candidate)
        $role = if ($Candidate.Private) { 'Journal' } else { 'Binary' }
        foreach ($directory in @($Candidate.Directory, (Join-Path $Candidate.Directory 'Languages'), (Join-Path $Candidate.Directory 'deployment'))) {
            Assert-ProductRoleAcl $directory $role
        }
        $package = Read-BackUpTimePackage $Candidate.Directory
        foreach ($name in @($package.Files.Keys) + @('package.json')) { Assert-ProductRoleAcl (Join-Path $Candidate.Directory $name) $role }
        $package
    }
}
function Invoke-ProductSc([string[]]$Arguments) {
    & (Join-Path ([Environment]::SystemDirectory) 'sc.exe') @Arguments | Out-Null
    if ($LASTEXITCODE -ne 0) { throw "SCM operation failed ($LASTEXITCODE)." }
}
function Assert-ProductBinaries([string]$Root) {
    $allowed = @('BackUp.exe', 'BackUp.Service.exe', 'BackUp.Worker.exe', 'BackUp.Session.exe', 'BackUp.Migrate.exe', '7z.dll', 'package.json',
        'Languages\English.language', 'Languages\Russian.language', 'deployment\install.ps1', 'deployment\BackUpTime.Deployment.psm1',
        'deployment\BackUpTime.Native.psm1', 'deployment\BackUpTime.Package.psm1', 'deployment\ProtectedIo.cs', 'deployment\ServiceRegistration.cs')
    foreach ($relative in @('', 'Languages', 'deployment')) {
        $directory = if ($relative) { Join-Path $Root $relative } else { $Root }
        if (-not [IO.Directory]::Exists($directory)) { continue }
        Assert-ProductRoleAcl $directory 'Binary'
        $pins = New-Object BackUpTime.Deployment.PathPins
        try {
            $pins.Directory($directory)
            $entries = @([IO.Directory]::EnumerateFileSystemEntries($directory))
            if ($entries.Count -gt 128) { throw 'Unexpected installed binary directory size.' }
            foreach ($entry in $entries) {
                $name = if ($relative) { Join-Path $relative ([IO.Path]::GetFileName($entry)) } else { [IO.Path]::GetFileName($entry) }
                if ($name -in @('Languages', 'deployment') -and [IO.Directory]::Exists($entry)) { Assert-ProductRoleAcl $entry 'Binary' }
                elseif ($name -cin $allowed -or $name -cmatch '\.[0-9a-f-]{36}\.tmp$') { Assert-ProductRoleAcl $entry 'Binary' }
                else { throw 'Unexpected installed executable content; refusing adoption or deletion.' }
            }
        } finally { $pins.Dispose() }
    }
}
function Get-ProductService([string]$BinaryRoot) {
    $service = Get-CimInstance -ClassName Win32_Service -Filter "Name='BackUpTime'"
    if ($service -and ($service.PathName -cne ('"' + (Join-Path $BinaryRoot 'BackUp.Service.exe') + '"') -or
        $service.StartName -notin @('NT AUTHORITY\LocalService', 'LocalService'))) { throw 'Existing SCM identity/path does not belong to this deployment.' }
    $service
}
function Stop-ProductService([string]$BinaryRoot) {
    if (Get-ProductService $BinaryRoot) {
        Invoke-ProductSc @('config', 'BackUpTime', 'start=', 'disabled')
        $service = Get-Service -Name BackUpTime
        if ($service.Status -ne 'Stopped') { $service.Stop(); $service.WaitForStatus('Stopped', [TimeSpan]::FromSeconds(90)) }
    }
}
function Assert-LegacyStopped {
    if (@(Get-Process -Name BackUp -ErrorAction SilentlyContinue).Count) { throw 'Close all legacy/current UI instances before cutover.' }
    foreach ($key in @('HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Run', 'HKLM:\SOFTWARE\WOW6432Node\Microsoft\Windows\CurrentVersion\Run',
        'HKCU:\SOFTWARE\Microsoft\Windows\CurrentVersion\Run')) {
        if (Test-Path -LiteralPath $key) {
            foreach ($value in (Get-ItemProperty -LiteralPath $key).PSObject.Properties) {
                if ($value.Name -notlike 'PS*' -and [string]$value.Value -match '(?i)BackUp(Time)?\.exe') { throw 'Remove the selected legacy startup registration before cutover.' }
            }
        }
    }
}

function Test-MissingTask($Failure) {
    $exception = $Failure.Exception
    while ($exception.InnerException) { $exception = $exception.InnerException }
    return (($exception.HResult -band 0xffff) -in @(2, 3))
}
function Get-OwnerTaskFolder([bool]$Create) {
    $scheduler = New-Object -ComObject 'Schedule.Service'
    $scheduler.Connect()
    $folder = $scheduler.GetFolder('\')
    $folderSddl = "O:BAD:P(A;;FA;;;SY)(A;;FA;;;BA)(A;;GRGX;;;$script:serviceSid)"
    foreach ($name in @('CEZEO', 'BackUpTime')) {
        try { $next = $folder.GetFolder($name) } catch {
            if (-not $Create -or -not (Test-MissingTask $_)) { throw }
            $next = $folder.CreateFolder($name, $folderSddl)
        }
        # Refuse unrelated/insecure folders; never silently take ownership.
        Assert-TaskDescriptor ($next.GetSecurityDescriptor(5))
        $folder = $next
    }
    [pscustomobject]@{ Scheduler = $scheduler; Folder = $folder }
}
function Assert-TaskDescriptor([string]$Sddl) {
    $descriptor = New-Object Security.AccessControl.RawSecurityDescriptor($Sddl)
    if ($descriptor.Owner.Value -notin @($script:systemSid, $script:adminSid) -or -not $descriptor.DiscretionaryAcl -or
        -not ($descriptor.ControlFlags -band [Security.AccessControl.ControlFlags]::DiscretionaryAclProtected)) { throw 'Unprotected task ownership.' }
    $write = 0x10000000L -bor 0x40000000L -bor 0x02000000L -bor 0x000d0116L
    foreach ($ace in $descriptor.DiscretionaryAcl) {
        if ($ace.AceType -ne [Security.AccessControl.AceType]::AccessAllowed -and $ace.AceType -ne [Security.AccessControl.AceType]::AccessDenied) { throw 'Unsupported task ACE.' }
        if ($ace.AceType -eq [Security.AccessControl.AceType]::AccessAllowed -and
            $ace.SecurityIdentifier.Value -notin @($script:systemSid, $script:adminSid) -and ($ace.AccessMask -band $write)) { throw 'Writable owner task.' }
    }
}
function Assert-OwnerTask($Task, [string]$Owner, [string]$BinaryRoot) {
    $definition = $Task.Definition
    Assert-DeploymentOwner $Owner
    Assert-TaskDescriptor ($Task.GetSecurityDescriptor(5))
    $sid = if ($definition.Principal.UserId -like 'S-1-*') { $definition.Principal.UserId }
        else { (New-Object Security.Principal.NTAccount($definition.Principal.UserId)).Translate([Security.Principal.SecurityIdentifier]).Value }
    if ($sid -ne $Owner -or $definition.Principal.RunLevel -ne 0 -or $definition.Actions.Count -ne 1 -or $definition.Triggers.Count -ne 0 -or
        $definition.Actions.Item(1).Path -cne (Join-Path $BinaryRoot 'BackUp.Worker.exe') -or
        $definition.Actions.Item(1).Arguments -cne '--ticket $(Arg0)' -or $definition.Actions.Item(1).WorkingDirectory -cne $BinaryRoot) { throw 'Unexpected owner task definition.' }
}
function Set-OwnerTaskDefinition($Definition, $Spec) {
    $Definition.Principal.UserId = $Spec.OwnerSid
    $Definition.Principal.RunLevel = 0 # TASK_RUNLEVEL_LUA
    $logon = if ($Spec.LogonMode -eq 'Password') { 1 } else { 3 } # PASSWORD / INTERACTIVE_TOKEN
    $Definition.Principal.LogonType = $logon
    $Definition.Settings.Enabled = $true
    $Definition.Settings.AllowDemandStart = $true
    $Definition.Settings.DisallowStartIfOnBatteries = $false
    $Definition.Settings.StopIfGoingOnBatteries = $false
    $Definition.Settings.RunOnlyIfIdle = $false
    $Definition.Settings.RunOnlyIfNetworkAvailable = $false
    $Definition.Settings.MultipleInstances = 0 # TASK_INSTANCES_PARALLEL
    $Definition.Settings.ExecutionTimeLimit = 'PT0S'
    $action = $Definition.Actions.Create(0) # TASK_ACTION_EXEC
    $action.Path = $Spec.Executable; $action.Arguments = $Spec.Arguments; $action.WorkingDirectory = $Spec.Directory
    return $logon
}
function Register-ProductOwner([string]$Owner, [string]$Mode, [PSCredential]$Credential, [string]$BinaryRoot) {
    $spec = New-BackUpTimeOwnerTask $Owner $BinaryRoot $Mode $script:serviceSid
    $tasks = Get-OwnerTaskFolder $true
    try { $old = $tasks.Folder.GetTask($Owner); Assert-OwnerTask $old $Owner $BinaryRoot }
    catch { if (-not (Test-MissingTask $_)) { throw } }
    $definition = $tasks.Scheduler.NewTask(0)
    $logon = Set-OwnerTaskDefinition $definition $spec
    $password = $null
    try {
        if ($Mode -eq 'Password') {
            if (-not $Credential) { throw 'Password enrollment requires an in-memory PSCredential.' }
            $account = New-Object Security.Principal.NTAccount($Credential.UserName)
            if ($account.Translate([Security.Principal.SecurityIdentifier]).Value -ne $Owner) { throw 'Credential account does not match the selected owner SID.' }
            $password = $Credential.GetNetworkCredential().Password
        } elseif ($Credential) { throw 'Interactive enrollment does not accept a password.' }
        # CREATE_OR_UPDATE | DONT_ADD_PRINCIPAL_ACE | IGNORE_REGISTRATION_TRIGGERS
        $registered = $tasks.Folder.RegisterTaskDefinition($Owner, $definition, (6 -bor 16 -bor 32), $Owner, $password, $logon, $spec.Security)
        Assert-OwnerTask $registered $Owner $BinaryRoot
    } finally { $password = $null }
}

function New-BackUpTimeNativeBackend([hashtable]$Settings) {
    # Settings contain no serialized password. Credential objects stay in memory.
    $binaryRoot = Join-Path ([Environment]::GetFolderPath('ProgramFiles')) 'CEZEO software\BackUpTime'
    $dataRoot = Join-Path ([Environment]::GetFolderPath('CommonApplicationData')) 'CEZEO software\BackUpTime'
    $state = @{ Package = $null; Current = $null; Previous = $null; Pins = $null; Config = $null; Operation = $null; RecoveryPackage = $null }
    $backend = @{}
    $backend.AssertElevation = {
        $identity = [Security.Principal.WindowsIdentity]::GetCurrent()
        try {
            if (-not [Environment]::Is64BitProcess -or [Environment]::OSVersion.Version.Major -lt 10 -or
                -not (New-Object Security.Principal.WindowsPrincipal($identity)).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) {
                throw 'Use an elevated x64 Windows 10+ PowerShell process.'
            }
        } finally { $identity.Dispose() }
    }
    $backend.Preflight = {
        if ($Settings.Operation -in @('Install', 'Upgrade')) { $state.Package = Read-BackUpTimePackage $Settings.Package }
        foreach ($path in @($binaryRoot, $dataRoot)) {
            if ([IO.Directory]::Exists($path)) { Assert-ProductAcl $path ($path -eq $dataRoot) }
        }
        if ([IO.Directory]::Exists($binaryRoot)) { Assert-ProductBinaries $binaryRoot }
        $service = Get-ProductService $binaryRoot
        if ($Settings.Operation -eq 'Install' -and $service) { throw 'Already installed; use Upgrade.' }
        if ($Settings.Operation -ne 'Install' -and -not $service -and -not ($Settings.Operation -eq 'Uninstall' -and $Settings.RecoverPending)) { throw 'No managed service to change.' }
        if ([IO.File]::Exists((Join-Path $dataRoot 'deployment\current.json'))) {
            $state.Previous = [BackUpTime.Deployment.PathPins]::Read((Join-Path $dataRoot 'deployment\current.json'), 65536)
            $state.Current = Read-ProductJson (Join-Path $dataRoot 'deployment\current.json') 65536
            if ($state.Current.status -ne 'active' -and -not $Settings.RecoverPending) { throw 'Incomplete deployment requires explicit -RecoverPending and retained evidence.' }
            if ($state.Current.status -eq 'active') {
                $installed = Read-BackUpTimePackage $binaryRoot
                if ($installed.Hash -cne $state.Current.package_sha256 -or $installed.Build -cne $state.Current.build -or
                    $state.Current.protocol_version -ne 1 -or $state.Current.schema_version -ne 1) { throw 'Active deployment integrity/compatibility mismatch.' }
            }
            if ($state.Current.deployment_id -cnotmatch '^[0-9a-f]{8}(-[0-9a-f]{4}){3}-[0-9a-f]{12}$') { throw 'Invalid retained deployment identity.' }
            if ($state.Current.status -eq 'pending' -and $Settings.RecoverPending) {
                $journal = Join-Path $dataRoot "deployment\$($state.Current.deployment_id)"
                $candidates = @([pscustomobject]@{ Directory = Join-Path $journal 'candidate-package'; Hashes = @($state.Current.package_sha256); Private = $true })
                $installedHashes = @($state.Current.package_sha256)
                $intentPath = Join-Path $journal 'intent.json'
                if ([IO.File]::Exists($intentPath)) {
                    $intent = Read-ProductJson $intentPath 65536
                    if ($intent.PSObject.Properties['recovery_package_sha256'] -and $intent.recovery_package_sha256) {
                        $candidates += [pscustomobject]@{ Directory = Join-Path $journal 'recovery-package'; Hashes = @($intent.recovery_package_sha256); Private = $true }
                    }
                }
                $previousPath = Join-Path $journal 'previous-current.json'
                if ([IO.File]::Exists($previousPath)) { $installedHashes += (Read-ProductJson $previousPath 65536).package_sha256 }
                $candidates += [pscustomobject]@{ Directory = $binaryRoot; Hashes = $installedHashes; Private = $false }
                try { $state.RecoveryPackage = Read-RecoveryPackage $candidates }
                catch { if ($Settings.Operation -ne 'Install' -or $service -or $_.Exception.Message -notlike 'No complete retained recovery package;*') { throw } }
                # Enroll cannot repair an interrupted binary replacement.
                if ($Settings.Operation -eq 'Enroll') { [void](Read-BackUpTimePackage $binaryRoot) }
            }
        } elseif ($Settings.Operation -ne 'Install') { throw 'Unmanaged installation; refusing implicit adoption.' }
        if ($Settings.Operation -eq 'Enroll') {
            Assert-DeploymentOwner $Settings.OwnerSid
            if ($Settings.LogonMode -eq 'Password' -and -not $Settings.Credential) { throw 'Password enrollment requires PSCredential.' }
        }
        if ($Settings.Operation -eq 'Rollback') {
            if ($Settings.RollbackId -cnotmatch '^[0-9a-f]{8}(-[0-9a-f]{4}){3}-[0-9a-f]{12}$') { throw 'Select a retained rollback deployment UUID.' }
            $journal = Join-Path $dataRoot "deployment\$($Settings.RollbackId)"
            Assert-ProductRoleAcl $journal 'Journal'
            $previous = Join-Path $journal 'previous-current.json'
            Assert-ProductRoleAcl $previous 'Journal'
            $marker = Read-ProductJson $previous 65536
            $state.Package = Read-RecoveryPackage @([pscustomobject]@{ Directory = Join-Path $journal 'previous-package'; Hashes = @($marker.package_sha256); Private = $true })
        }
        if ($Settings.Operation -in @('Install', 'Upgrade')) { Assert-LegacyStopped }
    }
    $backend.AcquireDeploymentLock = {
        foreach ($root in @($binaryRoot, $dataRoot)) {
            $parentRole = if ($root -eq $dataRoot) { 'Parent' } else { 'Binary' }
            $rootRole = if ($root -eq $dataRoot) { 'RuntimeRoot' } else { 'Binary' }
            New-ProductDirectory ([IO.Path]::GetDirectoryName($root)) ($root -eq $dataRoot) $parentRole
            New-ProductDirectory $root ($root -eq $dataRoot) $rootRole
        }
        New-ProductDirectory (Join-Path $dataRoot 'deployment') $true 'Deployment'
        $state.Pins = New-Object BackUpTime.Deployment.PathPins
        $state.Pins.Directory($binaryRoot); $state.Pins.Directory($dataRoot)
        $path = Join-Path $dataRoot 'deployment.lock'
        if ([IO.File]::Exists($path)) { Assert-ProductRoleAcl $path 'Journal' }
        $lease = [BackUpTime.Deployment.PathPins]::Exclusive($path, (New-ProductFileAcl Journal))
        try {
            $currentPath = Join-Path $dataRoot 'deployment\current.json'
            $current = if ([IO.File]::Exists($currentPath)) { [BackUpTime.Deployment.PathPins]::Read($currentPath, 65536) } else { $null }
            if ([bool]$current -ne [bool]$state.Previous -or ($current -and
                (Get-BackUpTimeHash $current) -cne (Get-BackUpTimeHash $state.Previous))) { throw 'Deployment changed during preflight; no cutover was started.' }
            [void](Get-ProductService $binaryRoot)
            return $lease
        } catch { $lease.Dispose(); throw }
    }
    $backend.BeginPending = {
        param($Operation, $Options)
        $id = [Guid]::NewGuid().ToString('D')
        $directory = Join-Path $dataRoot "deployment\$id"
        New-ProductDirectory $directory $true
        $context = [pscustomobject]@{ Id = $id; Directory = $directory; Operation = $Operation }
        $state.Operation = $Operation
        if ($state.Previous) { Write-ProductFile (Join-Path $directory 'previous-current.json') $state.Previous }
        # Carry a complete recovery tool forward BEFORE publishing the next
        # pending ID, so a second interruption cannot lose the original chain.
        if ($state.RecoveryPackage) { Write-ProductPackage (Join-Path $directory 'recovery-package') $state.RecoveryPackage }
        $recoveryHash = if ($state.RecoveryPackage) { $state.RecoveryPackage.Hash } else { '' }
        Publish-ProductJson (Join-Path $directory 'intent.json') ([ordered]@{ schema_version = 1; deployment_id = $id; operation = $Operation; recovery_package_sha256 = $recoveryHash })
        $build = if ($state.Package) { $state.Package.Build } else { $state.Current.build }
        $hash = if ($state.Package) { $state.Package.Hash } else { $state.Current.package_sha256 }
        Publish-ProductJson (Join-Path $dataRoot 'deployment\current.json') ([ordered]@{ schema_version = 1; protocol_version = 1;
            deployment_id = $id; status = 'pending'; build = $build; package_sha256 = $hash })
        $context
    }
    $backend.StopService = { Stop-ProductService $binaryRoot }
    $backend.EnsureStopped = { Stop-ProductService $binaryRoot }
    $backend.QuiesceOwners = {
        if ([IO.File]::Exists((Join-Path $dataRoot 'service.json'))) {
            Assert-ProductRoleAcl (Join-Path $dataRoot 'service.json') 'Deployment'
            $state.Config = Read-ProductJson (Join-Path $dataRoot 'service.json') 262144
            foreach ($owner in @($state.Config.owners)) {
                Assert-DeploymentOwner $owner.owner_sid
                $tasks = Get-OwnerTaskFolder $false
                try { $task = $tasks.Folder.GetTask($owner.owner_sid) }
                catch { if ($Settings.Operation -eq 'Uninstall' -and $Settings.RecoverPending -and (Test-MissingTask $_)) { continue }; throw }
                Assert-OwnerTask $task $owner.owner_sid $binaryRoot
                if ($task.GetInstances(0).Count -ne 0) { throw 'Owner worker still running; retain pending deployment and wait for verified termination.' }
            }
        } else { $state.Config = [pscustomobject]@{ schema_version = 1; broker_sid = 'S-1-5-19'; owners = @(); power_grants = @() } }
        # Session agents exit on authenticated pipe disconnect. Wait for these
        # known images to release their sections; never retry binary replacement
        # or terminate an unrelated process to hide a sharing failure.
        $remaining = @(Get-CimInstance Win32_Process -Filter "Name='BackUp.Worker.exe' OR Name='BackUp.Session.exe'")
        $deadline = [DateTime]::UtcNow.AddSeconds(10)
        foreach ($running in $remaining) {
            $expected = Join-Path $binaryRoot $running.Name
            if ($running.ExecutablePath -cne $expected) { throw 'Unverified worker/session process remains; no forced termination is permitted.' }
            $process = $null
            try {
                try { $process = [Diagnostics.Process]::GetProcessById([int]$running.ProcessId) }
                catch [ArgumentException] { continue } # Already exited after the snapshot.
                $timeout = [Math]::Max(0, [int]($deadline - [DateTime]::UtcNow).TotalMilliseconds)
                if (-not $process.WaitForExit($timeout)) { throw 'Owner worker/session did not finish within the quiescence deadline.' }
            } finally { if ($process) { $process.Dispose() } }
        }
    }
    $backend.AcquireExecutionOwner = {
        $path = Join-Path $dataRoot 'execution-owner.lock'
        if ([IO.File]::Exists($path)) { Assert-ProductAcl $path $true }
        [BackUpTime.Deployment.PathPins]::Exclusive($path, (New-ProductFileAcl Runtime))
    }
    $backend.Snapshot = {
        param($Context)
        foreach ($item in @('service.json', 'state\coordinator.json')) {
            $path = Join-Path $dataRoot $item
            if ([IO.File]::Exists($path)) {
                Assert-ProductAcl $path $true
                Write-ProductFile (Join-Path $Context.Directory ([IO.Path]::GetFileName($item))) ([BackUpTime.Deployment.PathPins]::Read($path, 16777216))
            }
        }
        $old = $null
        try { if ([IO.File]::Exists((Join-Path $binaryRoot 'package.json'))) { $old = Read-BackUpTimePackage $binaryRoot } }
        catch { if (-not $state.RecoveryPackage) { throw } }
        if ($old) {
            $snapshot = Join-Path $Context.Directory 'previous-package'
            Write-ProductPackage $snapshot $old
        } elseif ($state.RecoveryPackage) {
            # A crash can leave a mix of old/new atomic files. Preserve each
            # installed byte and manifest; never label this a valid rollback package.
            $snapshot = Join-Path $Context.Directory 'interrupted-package'
            New-ProductDirectory $snapshot $true
            New-ProductDirectory (Join-Path $snapshot 'Languages') $true
            New-ProductDirectory (Join-Path $snapshot 'deployment') $true
            $files = @()
            foreach ($name in @($state.RecoveryPackage.Files.Keys) + @('package.json', '7z.dll') | Select-Object -Unique) {
                $path = Join-Path $binaryRoot $name
                if ([BackUpTime.Deployment.PathPins]::Exists($path)) {
                    Assert-ProductAcl $path $false
                    $bytes = [BackUpTime.Deployment.PathPins]::Read($path, 268435456)
                    Write-ProductFile (Join-Path $snapshot $name) $bytes
                    $files += [ordered]@{ name = $name; size = $bytes.Length; sha256 = Get-BackUpTimeHash $bytes }
                }
            }
            Publish-ProductJson (Join-Path $Context.Directory 'recovery-source.json') ([ordered]@{ deployment_id = $state.Current.deployment_id; files = $files })
        } elseif ($Settings.Operation -ne 'Install') { throw 'Missing verified previous/candidate package; refusing replacement.' }
    }
    $backend.StagePackage = {
        param($Context)
        Write-ProductPackage (Join-Path $Context.Directory 'candidate-package') $state.Package
    }
    $backend.ConfigureDisabled = {
        [BackUpTime.Deployment.ServiceRegistration]::ConfigureDisabled((Join-Path $binaryRoot 'BackUp.Service.exe'))
        Invoke-ProductSc @('sidtype', 'BackUpTime', 'restricted')
        Invoke-ProductSc @('privs', 'BackUpTime', 'SeChangeNotifyPrivilege/SeImpersonatePrivilege')
        Invoke-ProductSc @('sdset', 'BackUpTime', 'D:P(A;;GA;;;SY)(A;;GA;;;BA)(A;;CCLCRC;;;AU)')
        # Three bounded restart attempts; no recovery command or reboot action.
        Invoke-ProductSc @('failure', 'BackUpTime', 'reset=', '86400', 'actions=', 'restart/5000/restart/15000/restart/60000')
        Invoke-ProductSc @('failureflag', 'BackUpTime', '0')
        Publish-ProductJson (Join-Path $dataRoot 'service.json') $state.Config
    }
    $backend.InstallBinaries = {
        param($Context)
        New-ProductDirectory (Join-Path $binaryRoot 'Languages') $false
        New-ProductDirectory (Join-Path $binaryRoot 'deployment') $false
        foreach ($name in $state.Package.Files.Keys) {
            $path = Join-Path $binaryRoot $name
            if ([IO.File]::Exists($path)) { Assert-ProductAcl $path $false }
            [BackUpTime.Deployment.PathPins]::Publish($path, $state.Package.Files[$name], (New-ProductFileAcl Binary))
        }
        if (-not $state.Package.Files.ContainsKey('7z.dll') -and [IO.File]::Exists((Join-Path $binaryRoot '7z.dll'))) {
            Assert-ProductAcl (Join-Path $binaryRoot '7z.dll') $false
            [IO.File]::Move((Join-Path $binaryRoot '7z.dll'), (Join-Path $Context.Directory 'excluded-7z.dll'))
        }
        [BackUpTime.Deployment.PathPins]::Publish((Join-Path $binaryRoot 'package.json'), $state.Package.Manifest, (New-ProductFileAcl Binary))
        [void](Read-BackUpTimePackage $binaryRoot)
    }
    $backend.StageImports = {
        param($Context)
        # CLI validates owner selection and original bytes; disabled atomic import.
        & (Join-Path $binaryRoot 'BackUp.Migrate.exe') --stage $Settings.Imports --deployment-id $Context.Id
        if ($LASTEXITCODE -ne 0) { throw 'Migration outcome requires explicit reconciliation; retain its bundle.' }
    }
    $backend.CheckStore = {
        & (Join-Path $binaryRoot 'BackUp.Migrate.exe') --check-store
        if ($LASTEXITCODE -ne 0) { throw 'Offline store validation failed; service stays disabled.' }
    }
    $backend.CheckLegacyStopped = { Assert-LegacyStopped }
    $backend.PublishActive = {
        param($Context)
        $package = Read-BackUpTimePackage $binaryRoot
        Publish-ProductJson (Join-Path $dataRoot 'deployment\current.json') ([ordered]@{ schema_version = 1; protocol_version = 1;
            deployment_id = $Context.Id; status = 'active'; build = $package.Build; package_sha256 = $package.Hash })
    }
    $backend.StartService = {
        Invoke-ProductSc @('config', 'BackUpTime', 'start=', 'auto')
        $service = Get-Service BackUpTime
        $service.Start(); $service.WaitForStatus('Running', [TimeSpan]::FromSeconds(90))
        & (Join-Path $binaryRoot 'BackUp.Migrate.exe') --probe
        if ($LASTEXITCODE -ne 0) { throw 'Authenticated build probe failed; deployment will stop the service.' }
    }
    $backend.EnrollOwner = {
        Register-ProductOwner $Settings.OwnerSid $Settings.LogonMode $Settings.Credential $binaryRoot
        if ($Settings.OwnerSid -notin @($state.Config.owners | ForEach-Object { $_.owner_sid })) {
            $state.Config.owners = @($state.Config.owners) + [pscustomobject]@{ owner_sid = $Settings.OwnerSid }
        }
        Publish-ProductJson (Join-Path $dataRoot 'service.json') $state.Config
    }
    $backend.ExportOwners = {
        param($Context)
        $tool = Join-Path $binaryRoot 'BackUp.Migrate.exe'
        try { [void](Read-BackUpTimePackage $binaryRoot) }
        catch {
            if (-not $state.RecoveryPackage) { throw }
            $tool = Join-Path $Context.Directory 'recovery-package\BackUp.Migrate.exe'
            # Reverify the complete retained candidate before executing its tool.
            $verified = Read-BackUpTimePackage ([IO.Path]::GetDirectoryName($tool))
            if ($verified.Hash -cne $state.RecoveryPackage.Hash) { throw 'Recovery tool differs from its protected journal digest.' }
        }
        $owners = @($state.Config.owners | ForEach-Object { $_.owner_sid })
        $storePath = Join-Path $dataRoot 'state\coordinator.json'
        if ([IO.File]::Exists($storePath)) {
            $store = Read-ProductJson $storePath
            # Enumerate authoritative persisted owners, including unenrolled imports.
            foreach ($schedule in @($store.schedules)) { $owners += [string]$schedule.schedule.identity.owner_sid }
        }
        foreach ($owner in @($owners | Select-Object -Unique)) {
            Assert-DeploymentOwner $owner
            & $tool --offline-export --owner $owner --confirm-owner --journal $Context.Directory
            if ($LASTEXITCODE -ne 0) { throw 'Owner export failed; no rollback/removal is allowed.' }
        }
    }
    $backend.RestoreBinaries = {
        param($Context)
        & $backend.InstallBinaries $Context
        $configPath = Join-Path $dataRoot "deployment\$($Settings.RollbackId)\service.json"
        if ([IO.File]::Exists($configPath)) {
            $config = Read-ProductJson $configPath 262144
            Publish-ProductJson (Join-Path $dataRoot 'service.json') $config
        }
        # Do not replace coordinator state: accepted jobs must never be resurrected.
    }
    $backend.RemoveRegistration = {
        foreach ($owner in @($state.Config.owners)) {
            $tasks = Get-OwnerTaskFolder $false
            try { $task = $tasks.Folder.GetTask($owner.owner_sid) }
            catch { if ($Settings.RecoverPending -and (Test-MissingTask $_)) { continue }; throw }
            Assert-OwnerTask $task $owner.owner_sid $binaryRoot
            if ($task.GetInstances(0).Count) { throw 'Owner task still running.' }
            $tasks.Folder.DeleteTask($owner.owner_sid, 0)
        }
        if (Get-ProductService $binaryRoot) { Invoke-ProductSc @('delete', 'BackUpTime') }
    }
    foreach ($name in @('MarkRolledBack', 'MarkRemoved')) {
        $backend[$name] = {
            param($Context)
            $status = if ($Context.Operation -eq 'Uninstall') { 'removed' } else { 'rolled_back' }
            Publish-ProductJson (Join-Path $dataRoot 'deployment\current.json') ([ordered]@{ schema_version = 1; protocol_version = 1;
                deployment_id = $Context.Id; status = $status; build = $state.Current.build; package_sha256 = $state.Current.package_sha256 })
        }
    }
    $backend.RecordFailure = {
        param($Context, $Stage, $Message, $Cleanup)
        # Never serialize Settings: it can contain a PSCredential or user paths.
        Publish-ProductJson (Join-Path $Context.Directory 'failure.json') ([ordered]@{ deployment_id = $Context.Id; stage = $Stage;
            status = 'pending'; detail = 'Operation failed; inspect retained native diagnostics and snapshots.'; stop_failed = [bool]$Cleanup })
        $marker = Read-ProductJson (Join-Path $dataRoot 'deployment\current.json') 65536
        $marker.status = 'pending'
        Publish-ProductJson (Join-Path $dataRoot 'deployment\current.json') $marker
    }
    $backend.Complete = {
        param($Context)
        Publish-ProductJson (Join-Path $Context.Directory 'complete.json') ([ordered]@{ deployment_id = $Context.Id; operation = $Context.Operation; status = 'complete' })
    }
    # Bind callbacks to this module's private helpers and inject per-run state.
    # GetNewClosure alone would lose private command resolution in its new module.
    $shared = @{ State = $state; Settings = $Settings; BinaryRoot = $binaryRoot; DataRoot = $dataRoot; Backend = $backend }
    $invokeHook = $ExecutionContext.SessionState.Module.NewBoundScriptBlock({
        param($Hook, $Shared, $Arguments)
        $state = $Shared.State; $Settings = $Shared.Settings; $binaryRoot = $Shared.BinaryRoot; $dataRoot = $Shared.DataRoot; $backend = $Shared.Backend
        & $Hook @Arguments
    })
    foreach ($key in @($backend.Keys)) {
        $hook = $backend[$key]
        $backend[$key] = { & $invokeHook $hook $shared $args }.GetNewClosure()
    }
    # Wrapper lifetime owns all directory pins even on preflight/lock failures.
    [pscustomobject]@{ Backend = $backend; State = $state }
}

Export-ModuleMember -Function New-BackUpTimeNativeBackend, Assert-ProductAcl
