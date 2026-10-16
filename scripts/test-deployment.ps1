param([ValidateSet('Debug', 'Release')][string]$Configuration = 'Debug')
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$repository = Split-Path $PSScriptRoot -Parent
Import-Module (Join-Path $repository 'deployment\BackUpTime.Deployment.psm1') -Force
Import-Module (Join-Path $repository 'deployment\BackUpTime.Package.psm1') -Force
$script:checks = 0
function Check([bool]$Condition, [string]$Message) { $script:checks++; if (-not $Condition) { throw $Message } }
function Refused([scriptblock]$Action, [string]$Message) {
    $refused = $false
    try { & $Action | Out-Null } catch { $refused = $true }
    Check $refused $Message
}
if (-not ('DeploymentTestLease' -as [type])) {
    Add-Type @'
public sealed class DeploymentTestLease : System.IDisposable {
    public bool Disposed;
    public void Dispose() { if (Disposed) throw new System.Exception("double disposal"); Disposed = true; }
}
'@
}
function Fixture([string]$Fail = '') {
    $state = @{ Calls = New-Object Collections.Generic.List[string]; Fail = $Fail; Pending = $false; Started = $false;
        Execution = $null; Deployment = $null; Backup = 'unchanged'; Exports = 0 }
    $assert = ${function:Check}
    $backend = @{}
    $options = @{ ConfirmLegacyCutover = $true; Imports = 'selected.json' }
    $names = @(Get-BackUpTimeDeploymentSteps 'Upgrade' $options) + @(Get-BackUpTimeDeploymentSteps 'Enroll') +
        @(Get-BackUpTimeDeploymentSteps 'Rollback') + @(Get-BackUpTimeDeploymentSteps 'Uninstall') + @('EnsureStopped', 'RecordFailure', 'Complete')
    foreach ($name in @($names | Select-Object -Unique)) {
        $backend[$name] = {
            param($Context, $Options)
            $state.Calls.Add($name)
            if ($state.Fail -eq $name) { throw "injected $name" }
            switch ($name) {
                'AcquireDeploymentLock' { $state.Deployment = New-Object DeploymentTestLease; return $state.Deployment }
                'BeginPending' { $state.Pending = $true; return [pscustomobject]@{ Id = 'fixture'; Operation = $Context } }
                'AcquireExecutionOwner' { $state.Execution = New-Object DeploymentTestLease; return $state.Execution }
                'PublishActive' {
                    & $assert ($state.Pending -and $state.Execution -and -not $state.Execution.Disposed) 'activation requires durable intent and execution ownership'
                    & $assert ($state.Calls.Contains('CheckStore')) 'activation follows validation'
                    $state.Pending = $false
                }
                'StartService' {
                    & $assert (-not $state.Pending -and $state.Execution.Disposed) 'start only after committed activation and gate release'
                    $state.Started = $true
                }
                'InstallBinaries' { & $assert ($state.Pending -and -not $state.Execution.Disposed) 'replacement only while pending and exclusive' }
                'StageImports' { & $assert ($state.Pending -and $state.Execution.Disposed) 'child migration owns gate only after installer release' }
                'ExportOwners' { & $assert ($state.Pending -and $state.Execution.Disposed) 'rollback export obtains its own execution gate'; $state.Exports++ }
                'EnsureStopped' { $state.Started = $false }
                'RecordFailure' { $state.Pending = $true }
            }
        }.GetNewClosure()
    }
    [pscustomobject]@{ Backend = $backend; State = $state }
}
$options = @{ ConfirmLegacyCutover = $true; Imports = 'selected.json' }
$failedCompletion = Fixture 'Complete'
Refused { Invoke-BackUpTimeDeployment Upgrade $failedCompletion.Backend $options } 'completion failure propagates'
Check (-not $failedCompletion.State.Started -and $failedCompletion.State.Pending -and $failedCompletion.State.Deployment.Disposed) 'completion journal failure stops service and retains recovery state'
foreach ($operation in @('Install', 'Upgrade', 'Enroll', 'Rollback', 'Uninstall')) {
    $fixture = Fixture
    $result = Invoke-BackUpTimeDeployment $operation $fixture.Backend $options
    Check ($result.Status -eq 'complete' -and $fixture.State.Deployment.Disposed -and $fixture.State.Execution.Disposed) 'all operation leases released'
    Check ($fixture.State.Backup -eq 'unchanged') 'workflow never deletes backup payloads'
    if ($operation -in @('Rollback', 'Uninstall')) {
        Check (-not $fixture.State.Started -and $fixture.State.Exports -eq 1 -and -not $fixture.State.Calls.Contains('StartService')) 'rollback/removal exports then remains stopped'
    }
    $steps = @(Get-BackUpTimeDeploymentSteps $operation $options) | Where-Object { $_ -ne 'ReleaseExecutionOwner' }
    foreach ($step in $steps) {
        $fixture = Fixture $step
        Refused { Invoke-BackUpTimeDeployment $operation $fixture.Backend $options } "fault at $operation/$step propagates"
        Check (-not $fixture.State.Started) 'failed workflow never leaves a running service'
        if ($fixture.State.Calls.Contains('EnsureStopped')) { Check $fixture.State.Pending 'failure retains pending marker' }
        if ($fixture.State.Deployment) { Check $fixture.State.Deployment.Disposed 'failure releases deployment lock' }
        if ($fixture.State.Execution) { Check $fixture.State.Execution.Disposed 'failure releases execution owner' }
        Check (-not $fixture.State.Calls.Contains('Complete')) 'partial operation never records completion'
    }
}
Refused { Get-BackUpTimeDeploymentSteps Install @{} } 'cutover acknowledgement required'
Refused { Get-BackUpTimeDeploymentSteps Install @{ ConfirmLegacyCutover = $true } } 'missing import/clean choice refused'
Refused { Get-BackUpTimeDeploymentSteps Upgrade @{ ConfirmLegacyCutover = $true; RecoverPending = $true; Imports = 'original.json' } } 'recovery never assigns a new migration ID'
Check (@(Get-BackUpTimeDeploymentSteps Install @{ ConfirmLegacyCutover = $true; NoLegacyData = $true }) -notcontains 'StageImports') 'explicit clean install has no implicit import'
$task = New-BackUpTimeOwnerTask 'S-1-5-21-1001' 'C:\Program Files\CEZEO software\BackUpTime' Password 'S-1-5-80-1234'
Check ($task.LeastPrivilege -and $task.Triggers.Count -eq 0 -and $task.Arguments -ceq '--ticket $(Arg0)' -and $task.Parallel -and
    $task.AllowDemandStart -and $task.ExecutionTimeLimit -eq 'PT0S' -and -not $task.NetworkCondition -and -not $task.BatteryCondition) 'fixed task least privilege and no scheduling conditions'
Check ($task.Security -match '\(A;;GRGX;;;S-1-5-21-1001\)' -and $task.Security -notmatch '\(A;;FA;;;S-1-5-21-1001\)') 'owner cannot edit action'
foreach ($sid in @('S-1-5-18', 'S-1-5-19', 'S-1-5-20', 'S-1-5-32-544', 'S-1-5-80-1', 'invalid')) { Refused { Assert-DeploymentOwner $sid } 'non-user enrollment refused' }

$root = Join-Path $repository ('build\tests\deployment-' + [Guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory($root)
try {
    $path = Join-Path $root 'snapshot.json'
    [BackUpTime.Deployment.PathPins]::WriteNew($path, [Text.Encoding]::UTF8.GetBytes('original'))
    Refused { [BackUpTime.Deployment.PathPins]::WriteNew($path, [byte[]]@(1)) } 'immutable snapshot refuses overwrite'
    Check ([Text.Encoding]::UTF8.GetString([BackUpTime.Deployment.PathPins]::Read($path, 32)) -ceq 'original') 'snapshot unchanged'
    Refused { [BackUpTime.Deployment.PathPins]::Read($path, 2) } 'bounded source read'
    $link = Join-Path $root 'linked.json'
    [void](New-Item -ItemType HardLink -Path $link -Target $path)
    Refused { [BackUpTime.Deployment.PathPins]::Read($link, 32) } 'linked source is never adopted'
    Refused { [BackUpTime.Deployment.PathPins]::Publish($link, [byte[]]@(1)) } 'linked publication target is rejected'
    Check ([IO.File]::ReadAllText($path) -ceq 'original') 'rejected linked output preserves original bytes'
    [IO.File]::Delete($link)
    $junction = Join-Path $root 'junction'
    $target = Join-Path $root 'target'
    [void][IO.Directory]::CreateDirectory($target)
    [void](New-Item -ItemType Junction -Path $junction -Target $target)
    $linkPins = New-Object BackUpTime.Deployment.PathPins
    try { Refused { $linkPins.Directory($junction) } 'junction path rejected before traversal' }
    finally { $linkPins.Dispose(); [IO.Directory]::Delete($junction) }
    $pins = New-Object BackUpTime.Deployment.PathPins
    try {
        $pins.Directory($root)
        Refused { [IO.Directory]::Move($root, ($root + '-moved')) } 'directory remains pinned'
        $lock = [BackUpTime.Deployment.PathPins]::Exclusive((Join-Path $root 'execution-owner.lock'))
        try { Refused { [BackUpTime.Deployment.PathPins]::Exclusive((Join-Path $root 'execution-owner.lock')) } 'native exclusive gate prevents second owner' }
        finally { $lock.Dispose() }
    } finally { $pins.Dispose() }
    [BackUpTime.Deployment.PathPins]::Publish($path, [Text.Encoding]::UTF8.GetBytes('new bytes'))
    Check ([IO.File]::ReadAllText($path) -ceq 'new bytes') 'staged publication replaces exactly one disposable file'
    foreach ($unsafe in @('relative', '\\server\share\file', 'C:\source:stream', 'C:\bad.\file', 'C:\CON\file')) {
        Refused { [BackUpTime.Deployment.PathPins]::Ordinary($unsafe) } "ambiguous deployment path refused: $unsafe"
    }
    $binary = Join-Path $repository "build\x64\$Configuration\BackUp.Migrate.exe"
    Assert-BackUpTimePe ([BackUpTime.Deployment.PathPins]::Read($binary, 268435456))
    $bad = New-Object byte[] 256
    Refused { Assert-BackUpTimePe $bad } 'invalid PE rejected'
    Import-Module (Join-Path $repository 'deployment\BackUpTime.Native.psm1') -Force
    $nativeModule = Get-Module BackUpTime.Native
    foreach ($role in @('Binary', 'Parent', 'RuntimeRoot', 'Deployment', 'Journal')) {
        $acl = & $nativeModule { param($Role); New-ProductDirectoryAcl $Role } $role
        Check ($acl.AreAccessRulesProtected -and $acl.GetOwner([Security.Principal.SecurityIdentifier]).Value -eq 'S-1-5-32-544') 'installation ACL owner and inheritance protected'
        $serviceRules = @($acl.GetAccessRules($true, $true, [Security.Principal.SecurityIdentifier]) | Where-Object {
            $_.IdentityReference.Value -eq 'S-1-5-80-19151803-2434453642-3304086091-1395590036-3349813560' })
        $direct = 0L
        foreach ($rule in $serviceRules) {
            if (-not ($rule.PropagationFlags -band [Security.AccessControl.PropagationFlags]::InheritOnly)) { $direct = $direct -bor [int64]$rule.FileSystemRights }
        }
        if ($role -eq 'Journal') { Check ($serviceRules.Count -eq 0) 'service cannot access/poison elevated rollback journals' }
        elseif ($role -eq 'RuntimeRoot') {
            Check (($direct -band 6) -eq 6 -and ($direct -band 0xd0040) -eq 0) 'runtime root permits creation without deleting privileged children or changing ACLs'
            Check (@($serviceRules | Where-Object { ($_.InheritanceFlags -band [Security.AccessControl.InheritanceFlags]::ObjectInherit) -and
                ($_.PropagationFlags -band [Security.AccessControl.PropagationFlags]::InheritOnly) -and (([int64]$_.FileSystemRights -band 0xf0000) -eq 0xf0000) }).Count -eq 1) 'runtime files retain required service ACL control'
        } else { Check (($direct -band 0xd0156) -eq 0 -and ($direct -band 1)) 'service has read-only access to installed code and activation metadata' }
    }
    $policy = New-Object Security.AccessControl.FileSecurity
    $currentSid = [Security.Principal.WindowsIdentity]::GetCurrent().User.Value
    $policy.SetSecurityDescriptorSddlForm("O:$($currentSid)D:P(A;;FA;;;$currentSid)(A;;FA;;;SY)(A;;FA;;;BA)(A;;FR;;;S-1-5-80-1234)",
        ([Security.AccessControl.AccessControlSections]::Owner -bor [Security.AccessControl.AccessControlSections]::Access))
    $policyPath = Join-Path $root 'admin-policy.json'
    [BackUpTime.Deployment.PathPins]::Publish($policyPath, [Text.Encoding]::UTF8.GetBytes('initial policy'), $policy)
    [BackUpTime.Deployment.PathPins]::Publish($policyPath, [Text.Encoding]::UTF8.GetBytes('replacement policy'), $policy)
    $actualPolicy = Get-Acl -LiteralPath $policyPath
    Check ($actualPolicy.AreAccessRulesProtected -and [IO.File]::ReadAllText($policyPath) -ceq 'replacement policy') 'policy ACL and bytes survive native atomic replacement'
    $foreign = @($actualPolicy.GetAccessRules($true, $true, [Security.Principal.SecurityIdentifier]) | Where-Object { $_.IdentityReference.Value -eq 'S-1-5-80-1234' })
    Check ($foreign.Count -eq 1 -and (([int64]$foreign[0].FileSystemRights -band 0xd0156) -eq 0)) 'published policy never grants service mutation rights'
    $secureLockPath = Join-Path $root 'protected-execution.lock'
    $secureLock = [BackUpTime.Deployment.PathPins]::Exclusive($secureLockPath, $policy)
    try { Refused { [BackUpTime.Deployment.PathPins]::Exclusive($secureLockPath, $policy) } 'protected lock remains exclusive after handle-based ACL enforcement' }
    finally { $secureLock.Dispose() }
    Check ((Get-Acl -LiteralPath $secureLockPath).AreAccessRulesProtected) 'new lock receives protected descriptor without audit privilege'
    foreach ($role in @('Journal', 'Policy', 'Binary', 'Runtime')) {
        $security = & $nativeModule { param($Role); New-ProductFileAcl $Role } $role
        $service = @($security.GetAccessRules($true, $true, [Security.Principal.SecurityIdentifier]) | Where-Object {
            $_.IdentityReference.Value -eq 'S-1-5-80-19151803-2434453642-3304086091-1395590036-3349813560' })
        Check ($security.AreAccessRulesProtected -and $security.GetOwner([Security.Principal.SecurityIdentifier]).Value -eq 'S-1-5-32-544') 'installer-created files have explicit admin ownership'
        if ($role -eq 'Journal') { Check ($service.Count -eq 0) 'private rollback files exclude broker access' }
        elseif ($role -eq 'Runtime') { Check ($service.Count -eq 1 -and (([int64]$service[0].FileSystemRights -band 0xf0000) -eq 0xf0000)) 'runtime gate retains broker handle/control rights' }
        else { Check ($service.Count -eq 1 -and (([int64]$service[0].FileSystemRights -band 0xd0156) -eq 0)) 'policy/code files grant broker read only' }
    }
    $definition = [pscustomobject]@{ Principal = [pscustomobject]@{ UserId = ''; RunLevel = 1; LogonType = 0 };
        Settings = [pscustomobject]@{ Enabled = $false; AllowDemandStart = $false; DisallowStartIfOnBatteries = $true;
            StopIfGoingOnBatteries = $true; RunOnlyIfIdle = $true; RunOnlyIfNetworkAvailable = $true; MultipleInstances = 1; ExecutionTimeLimit = 'PT1H' };
        Actions = [pscustomobject]@{ Action = [pscustomobject]@{ Path = ''; Arguments = ''; WorkingDirectory = '' } } }
    $definition.Actions | Add-Member ScriptMethod Create { param($Type); if ($Type -ne 0) { throw 'unexpected COM action type' }; $this.Action }
    $logon = & $nativeModule { param($Definition, $Spec); Set-OwnerTaskDefinition $Definition $Spec } $definition $task
    Check ($logon -eq 1 -and $definition.Principal.UserId -eq $task.OwnerSid -and $definition.Principal.RunLevel -eq 0 -and
        $definition.Principal.LogonType -eq 1 -and $definition.Actions.Action.Path -ceq $task.Executable -and
        $definition.Actions.Action.Arguments -ceq '--ticket $(Arg0)' -and $definition.Actions.Action.WorkingDirectory -ceq $task.Directory) 'native COM definition uses fixed owner/action and password logon'
    Check ($definition.Settings.Enabled -and $definition.Settings.AllowDemandStart -and -not $definition.Settings.DisallowStartIfOnBatteries -and
        -not $definition.Settings.StopIfGoingOnBatteries -and -not $definition.Settings.RunOnlyIfIdle -and -not $definition.Settings.RunOnlyIfNetworkAvailable -and
        $definition.Settings.MultipleInstances -eq 0 -and $definition.Settings.ExecutionTimeLimit -eq 'PT0S') 'native COM definition clears execution conditions'
    $task.LogonMode = 'Interactive'
    $logon = & $nativeModule { param($Definition, $Spec); Set-OwnerTaskDefinition $Definition $Spec } $definition $task
    Check ($logon -eq 3 -and $definition.Principal.LogonType -eq 3) 'interactive logon remains explicit without S4U substitution'
    & $nativeModule { param($Sddl); Assert-TaskDescriptor $Sddl } $task.Security
    Refused { & $nativeModule { param($Sddl); Assert-TaskDescriptor $Sddl } 'O:BAD:P(A;;FA;;;SY)(A;;FA;;;BA)(A;;GW;;;AU)' } 'untrusted task writers rejected'
    Refused { & $nativeModule { param($Sddl); Assert-TaskDescriptor $Sddl } 'O:BAD:(A;;FA;;;SY)(A;;FA;;;BA)' } 'inheritable task descriptor rejected'
    Refused { Assert-ProductAcl $root $true } 'ordinary current-user directory is not adopted as protected machine data'
    $native = New-BackUpTimeNativeBackend @{ Operation = 'Install'; Package = (Join-Path $root 'missing') }
    $reason = ''
    try { & $native.Backend.Preflight } catch { $reason = $_.Exception.Message }
    Check ($reason -and $reason -notmatch 'not recognized|not found.*command|scope') "native preflight resolves its private helpers: $reason"
    # Entry point without -Apply is guaranteed to avoid native machine hooks.
    $plan = & (Join-Path $repository 'deployment\install.ps1') Install -Package $root -NoLegacyData -ConfirmLegacyCutover
    Check ($plan.Mode -eq 'plan only' -and $plan.Steps -contains 'PublishActive') 'installer defaults to read-only workflow presentation'
    Refused { & (Join-Path $repository 'deployment\install.ps1') Install -Package $root -NoLegacyData -ConfirmLegacyCutover -Apply } 'live operations require explicit disposable-VM gate'
    $packageRoot = Join-Path $root 'package'
    [void][IO.Directory]::CreateDirectory($packageRoot)
    $records = @()
    $members = @('BackUp.exe', 'BackUp.Service.exe', 'BackUp.Worker.exe', 'BackUp.Session.exe', 'BackUp.Migrate.exe',
        'Languages\English.language', 'Languages\Russian.language', 'deployment\install.ps1', 'deployment\BackUpTime.Deployment.psm1',
        'deployment\BackUpTime.Native.psm1', 'deployment\BackUpTime.Package.psm1', 'deployment\ProtectedIo.cs', 'deployment\ServiceRegistration.cs')
    foreach ($name in $members) {
        $source = if ($name -like '*.exe') { Join-Path $repository "build\x64\$Configuration\$name" }
            elseif ($name -like 'Languages\*') { Join-Path $repository "Release\$name" } else { Join-Path $repository $name }
        $bytes = [BackUpTime.Deployment.PathPins]::Read($source, 268435456)
        $destination = Join-Path $packageRoot $name
        [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($destination))
        [BackUpTime.Deployment.PathPins]::WriteNew($destination, $bytes)
        $records += [pscustomobject]@{ name = $name; size = $bytes.Length; sha256 = Get-BackUpTimeHash $bytes }
    }
    $version = [Diagnostics.FileVersionInfo]::GetVersionInfo($binary)
    $build = '{0}.{1}.{2}.{3}' -f $version.FileMajorPart, $version.FileMinorPart, $version.FileBuildPart, $version.FilePrivatePart
    $manifest = [ordered]@{ schema_version = 1; protocol_version = 1; build = $build; archive = 'excluded'; files = $records }
    $manifestPath = Join-Path $packageRoot 'package.json'
    $writeManifest = { [IO.File]::WriteAllText($manifestPath, ($manifest | ConvertTo-Json -Depth 8), (New-Object Text.UTF8Encoding($false))) }
    & $writeManifest
    $package = Read-BackUpTimePackage $packageRoot
    Check ($package.Files.Count -eq 13 -and $package.Build -ceq $build -and $package.Archive -eq 'excluded') 'complete versioned AMD64 package accepted'
    $candidates = @([pscustomobject]@{ Hashes = @('a' * 64) }, [pscustomobject]@{ Hashes = @($package.Hash) })
    $reads = @{ Count = 0 }
    $read = { param($Candidate); $reads.Count++; $package }.GetNewClosure()
    $recovered = & $nativeModule { param($Candidates, $Read); Select-RecoveryPackage $Candidates $Read } $candidates $read
    Check ($recovered.Hash -ceq $package.Hash -and $reads.Count -eq 2) 'recovery selects a complete package only by protected digest'
    $reads.Count = 0
    $denied = { param($Candidate); $reads.Count++; throw (New-Object ComponentModel.Win32Exception(5)) }.GetNewClosure()
    Refused { & $nativeModule { param($Candidates, $Read); Select-RecoveryPackage $Candidates $Read } $candidates $denied } 'recovery does not mask access denied with another candidate'
    Check ($reads.Count -eq 1) 'native access failure never triggers another read'
    $reads.Count = 0
    $unsafe = { param($Candidate); $reads.Count++; throw 'Untrusted product access entry.' }.GetNewClosure()
    Refused { & $nativeModule { param($Candidates, $Read); Select-RecoveryPackage $Candidates $Read } $candidates $unsafe } 'unsafe recovery ACL fails closed'
    Check ($reads.Count -eq 1) 'unsafe ACL never invokes fallback'
    Refused { & $nativeModule { param($Candidates, $Read); Select-RecoveryPackage $Candidates $Read } @($candidates[0]) $read } 'unbound recovery package cannot execute'
    $savedHash = $records[0].sha256
    $records[0].sha256 = 'a' * 64; & $writeManifest
    Refused { Read-BackUpTimePackage $packageRoot } 'corrupt component hash refused before effects'
    $records[0].sha256 = $savedHash
    $manifest.build = '2.0.1.1'; & $writeManifest
    Refused { Read-BackUpTimePackage $packageRoot } 'mixed resource build refused'
    $manifest.build = $build
    $manifest.protocol_version = 2; & $writeManifest
    Refused { Read-BackUpTimePackage $packageRoot } 'unsupported package protocol refused'
    $manifest.protocol_version = 1
    $savedName = $records[12].name
    $records[12].name = '..\outside.exe'; & $writeManifest
    Refused { Read-BackUpTimePackage $packageRoot } 'package path traversal refused'
    $records[12].name = $records[0].name; & $writeManifest
    Refused { Read-BackUpTimePackage $packageRoot } 'duplicate component refused'
    $records[12].name = $savedName
    $candidate = Join-Path $packageRoot 'BackUp.Migrate.exe'
    $original = [IO.File]::ReadAllBytes($candidate)
    $x86 = [byte[]]$original.Clone()
    $offset = [BitConverter]::ToInt32($x86, 0x3c)
    $x86[$offset + 4] = 0x4c; $x86[$offset + 5] = 0x01
    [IO.File]::WriteAllBytes($candidate, $x86)
    $records[4].sha256 = Get-BackUpTimeHash $x86; & $writeManifest
    Refused { Read-BackUpTimePackage $packageRoot } 'rehashed x86 component refused'
    [IO.File]::WriteAllBytes($candidate, $original)
    $records[4].sha256 = Get-BackUpTimeHash $original
    $legacyArchive = [BackUpTime.Deployment.PathPins]::Read((Join-Path $repository 'Release\7z.dll'), 268435456)
    [IO.File]::WriteAllBytes((Join-Path $packageRoot '7z.dll'), $legacyArchive)
    $manifest.archive = 'included'
    $manifest.files = $records + [pscustomobject]@{ name = '7z.dll'; size = $legacyArchive.Length; sha256 = Get-BackUpTimeHash $legacyArchive }
    & $writeManifest
    Refused { Read-BackUpTimePackage $packageRoot } 'historical x86 archive DLL cannot be packaged'
} finally {
    # Fixed generated child, checked containment; never follow an unexpected tree.
    $expected = [IO.Path]::GetFullPath((Join-Path $repository 'build\tests')) + '\'
    if (-not [IO.Path]::GetFullPath($root).StartsWith($expected, [StringComparison]::OrdinalIgnoreCase)) { throw 'Fixture cleanup containment.' }
    if (Test-Path -LiteralPath $root) { Remove-Item -LiteralPath $root -Recurse -Force }
}
Write-Output "Deployment workflow/fault, task specification, native fixture and dry-run tests passed $script:checks checks; SCM/accounts/VM not qualified."
