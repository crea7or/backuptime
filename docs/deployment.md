# Deployment and cutover

Phase 8 engineering supplies an explicit elevated installer and release-package
builder. Real Windows service/account/task qualification remains pending in plans
49 and 57. Live commands require `-Apply -DisposableVm`; omitting `-Apply` prints
the workflow without changing services, tasks, accounts, credentials or files.
Do not use live commands on the development host or advertise production readiness.

## Package

Build Release/x64, then create a new package directory with an existing parent:

```powershell
scripts/build.ps1 -Configuration Release
scripts/package.ps1 -OutputDirectory C:\fixtures\package -ArchiveDll C:\qualified\7z.dll
```

Supply an actual x64 DLL implementing the bundled COM ABI. The builder checks PE
architecture; ABI/provider qualification is a separate required gate. Historical
Debug/Release DLLs are x86 and are rejected. For a VM fixture without archive
support, explicitly use `-ExcludeArchive` instead of `-ArchiveDll`. Archive actions
then fail safely when no qualified DLL is installed. A stale installed DLL is
quarantined in the deployment journal when the replacement package excludes it.

The manifest binds hashes, sizes, protocol and exact executable resource versions.
All five executables have matching deployment versions. Selected package contents
are read through no-follow handles into bounded buffers before replacement; only
the fixed component list is installed. Bilingual resources and the installer
sources are included. Help sources remain in this repository; compiled help and
archive ABI packaging still require release qualification. Hashes establish byte
integrity, not publisher authenticity: an administrator must select a trusted
package. There is no arbitrary-executable installer command on the service pipe.

## Explicit installation and migration

Use elevated **64-bit Windows PowerShell 5.1** in a disposable Windows 10+ VM.
The installer fixes paths using Windows special folders, never user-supplied roots:

- Program Files / CEZEO software / BackUpTime: protected binaries, users read/run.
- ProgramData / CEZEO software / BackUpTime: private service configuration, state,
  deployment and migration evidence. No general user access.

Existing unrelated, linked, hard-linked or insecure objects fail closed; the
installer does not take ownership of another application's tree. Directory pins
remain held through replacement. A protected exclusive `deployment.lock`
serializes installers; `execution-owner.lock` excludes the service and offline
migration from executing concurrently. The installer releases the latter only for
the migration/export child that acquires it itself. A durable pending marker keeps
SCM startup from admitting work during an incomplete replacement.

Before cutover, disable every old scheduler and old startup registration, and wait
for its workers to finish. Close all BackUp UI instances. The installer refuses
detected BackUp processes, workers and current-user/machine legacy Run entries.
Other users' unloaded hives, renamed legacy executables and externally configured
launchers require explicit operator verification; an unmanaged historical binary
cannot honor the new execution gate. `-ConfirmLegacyCutover` acknowledges that
precondition. The installer never kills unrelated processes or edits other users'
profiles silently.

An initial installation requires either selected owner-bound imports or an
explicit clean-install choice:

```powershell
deployment/install.ps1 Install -Package C:\fixtures\package -Imports C:\fixtures\sources.json -ConfirmLegacyCutover
# Inspect the plan first; only in the selected disposable VM:
deployment/install.ps1 Install -Package C:\fixtures\package -Imports C:\fixtures\sources.json -ConfirmLegacyCutover -Apply -DisposableVm
```

`sources.json` has exactly one selected collection per owner:

```json
{"sources":[{"owner_sid":"S-1-5-21-1001","path":"C:\\fixtures\\legacy.json","confirm_owner":true}]}
```

Use actual account SIDs, not the synthetic example. Alternatively select
`-NoLegacyData`. Imports are validated/published atomically and remain disabled;
see [migration](migration.md). The installer never changes backup payloads.
Original JSON bytes, hash-bound receipts, previous package/configuration/store and
cutover intent remain private under UUID journal directories. Complete candidate
packages are staged and verified before replacement. Checkpoints are
flushed; failed temporary output remains evidence. No automatic destructive retry
or partial-import splitting occurs.

SCM registration uses the quoted absolute installed service path, LocalService,
a restricted service SID and only change-notify/impersonation token privileges.
Data ACLs grant the service SID rather than adding a shared LocalService write
ACE. Runtime files remain writable by the broker; activation policy and binaries
grant it read access only. Rollback journals/packages are administrators/System
only. The runtime root grants creation without delete-child/ACL takeover rights,
so the broker cannot replace an admin-owned metadata subtree and poison a future
elevated rollback. Installer files have explicit administrator ownership and
protected ACLs from creation, without requiring audit/SACL privileges. The service
is disabled during replacement. Three bounded restart delays
replace arbitrary recovery commands; startup still requires an active compatible
marker. Machine power grants default to empty; no shutdown privilege is silently
provisioned. Qualification must establish actual broker/task/profile/network/EFS
rights, including shared-account object-owner behavior, before release.

## Owner enrollment and user startup

Enrollment uses a fixed protected on-demand task per owner, no triggers or battery,
idle or network conditions, parallel workers, no execution time limit, and the
least-privilege run level. Its only action is the installed worker with a broker
ticket placeholder. Owners can read/run their task, but cannot change its action;
the broker can read/run tasks, but cannot change principals. Existing task/folder
owners and ACLs are checked before update/removal.

```powershell
$credential = Get-Credential 'DOMAIN\backupuser'
deployment/install.ps1 Enroll -OwnerSid S-1-5-21-1001 -Credential $credential -Apply -DisposableVm
```

The credential account must resolve to the selected SID. The password exists only
in memory while passed to Task Scheduler, which owns unattended credential storage;
it is never a command-line argument, JSON field or journal value. Windows must
grant the required batch-logon rights; enrollment failures leave deployment stopped
and pending. Do not substitute S4U: it lacks required network/EFS access. Explicit
`-LogonMode Interactive` uses no password and requires owner sign-in. Account types,
password changes, domain policy and logged-off access remain VM qualification cases.
See Microsoft's [registration flags and logon modes](https://learn.microsoft.com/en-us/windows/win32/taskschd/taskfolder-registertaskdefinition).

Service automatic startup and each user's desktop startup are separate. Existing
per-user UI preferences apply to the client; a disconnected UI never starts a
local scheduler. Start `BackUp.Session.exe` in the owner's signed-in session when
interactive actions are needed. It can be launched by that owner's own startup
policy; the elevated installer does not write foreign-user HKCU keys. Without an
agent, interactive actions fail at their bounded deadline rather than invoking UI
in session 0. Review enrollment, paths, network, EFS, process/session and power
requirements before explicitly enabling imported schedules.

## Upgrade, interrupted cutover and removal

```powershell
deployment/install.ps1 Upgrade -Package C:\fixtures\next-package -ConfirmLegacyCutover -Apply -DisposableVm
deployment/install.ps1 Rollback -RollbackId 11111111-1111-1111-1111-111111111111 -Apply -DisposableVm
deployment/install.ps1 Uninstall -Apply -DisposableVm
```

Upgrade stops service admission, cancels/joins its workers, checks task/process
quiescence (including a bounded wait for session agents to exit on disconnect),
takes execution ownership, snapshots, replaces, checks the stopped
store, publishes activation, then starts and verifies an authenticated build hello.
Clients clear cached rows and refuse mutation on mismatched builds. Queued or
uncertain accepted work prevents offline activation; recovery never replays it.
The read-only store check can create the store's lock/lease files on first use,
but never commits schedule/job state or starts an executor.

On failure retain all evidence and inspect the reported native error. The service
is stopped/disabled; the marker is pending. Explicit `-RecoverPending` allows a
new deployment attempt after reconciliation. It **cannot be combined with imports**:
first reconcile the original migration with `BackUp.Migrate --stage` and its saved
deployment UUID, or inspect its exact receipts. Reimporting under a fresh ID could
duplicate schedules. Complete retained bundles are reusable only with the same ID,
source bytes and owner selection. Preflight state is rechecked under the installer
lock so concurrent deployments cannot act on a stale marker.

An interrupted replacement can contain complete files from different builds.
Recovery preserves those bytes separately as `interrupted-package`, without
calling them a usable rollback package. Candidate/recovery packages must match
digests in the protected marker/intent; untrusted ACLs, access failures and links
fail closed. A complete recovery package is carried forward before publishing the
next pending ID, so another interruption cannot sever the retained tool chain.
Rollback/removal can export through that verified retained tool when the installed
package is incomplete. Partial manifests never authorize execution.

Rollback first exports the latest owner-scoped compatible configurations, including
unenrolled imported owners. `-RollbackId` selects that deployment journal's
`previous-package`. All original hashes/versions are checked before restore. Restore
never replaces current coordinator/job state or resurrects accepted work; retain
the previous store snapshot for deliberate offline reconciliation. Rollback leaves
SCM disabled and the marker rolled back. It never starts the monolith or automatically
reenables exported schedules. Review/exported configurations before any explicit
legacy recovery. A journal without a previous package cannot supply a binary rollback.

Uninstall exports owners, removes only verified product tasks and SCM registration,
and marks the deployment removed. Binary rollback material, ProgramData, migration
snapshots, original AppData/registry preferences and all backup data are retained.
A partially removed deployment requires `Uninstall -RecoverPending`; already absent
verified registrations may then be reconciled. No recursive product/data deletion
is part of this workflow. The updater still only downloads/presents its result;
replace-and-restart requires the explicit elevated installer.

## Validation boundary

`scripts/test-deployment.ps1` injects every workflow operation and failure boundary,
tests task specifications/native COM property assignment, protected-task ACL
rejection, private-helper resolution, dry-run/VM gates and manifest corruption.
Native disposable fixtures cover pinned directories, immutable/atomic files,
hard links, junctions, bounds and exclusive locks. Host tests cover marker restart
decisions and cross-process execution-gate exclusion; client tests cover build
mismatch. No test on the development host installs a service/task/account, grants
machine rights, stores credentials or changes startup. Exception injection is not
OS power-loss qualification. Real boot/logoff/upgrade/crash/SCM/account/provider
and archive-DLL tests remain in plans 49/57.
