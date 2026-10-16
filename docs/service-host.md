# Service host and owner execution

Phase 6 builds three x64 Windows 10+ executables and BackUp.ServiceRuntime:

| Target | Responsibility |
| --- | --- |
| BackUp.Service.exe | SCM entry/control/status, coordinator/store, public and private IPC, volume notifications, validated task dispatch |
| BackUp.Worker.exe | One accepted job in its enrolled owner's process, profile/environment/HKCU/file access, native engine and shared file lease |
| BackUp.Session.exe | One active interactive owner session; bounded message/sound presentation |
| BackUp.ServiceRuntime | Task/ACL/token policy, owner capabilities, session routing, native platform/runtime and testable lifecycle |

Phase 7 turns BackUp.exe into the [MFC service client](service-client.md). The
host phase does not install services/tasks, collect credentials, migrate AppData
or enable startup. Task provisioning and packaging belong to the explicit installer/
enrollment phase; plan 49 and release qualification remain pending. Do not run the
old and new schedulers together on live configuration.

## SCM and store

The service name is BackUpTime and the host uses SERVICE_WIN32_OWN_PROCESS.
ServiceMain registers the extended control handler and initializes COM before
composition. STOP/SHUTDOWN handlers only signal the loop. Pending status includes
checkpoints/wait hints while startup/recovery or cancellation/join/flush runs.
Admission stops before public IPC is drained. Private owner/session IPC remains
available while workers cancel, report outcomes and terminate.

Success requires actual task/process termination and durable outcome publication.
A failed drain/flush never reports a successful stopped service: it leaves pending
failure status and the native host terminates as a crash, retaining uncertain
intents for recovery. Device callback teardown must complete before releasing its
context. Interfaces may appear before a drive letter; notification-triggered and
periodic drive-mask comparisons preserve arrival/removal and cached labels.

The broker must be LocalService plus the enabled and restricted BackUpTime
service SID, or an explicitly configured non-system, non-elevated dedicated
account with that restricted service SID. LocalSystem/NetworkService fallback is
rejected. Provision SERVICE_SID_TYPE_RESTRICTED before qualification; no code here
changes the installed service account/SID type.

Control state is under ProgramData/CEZEO software/BackUpTime. The installer must
protect its directory, service.json, state directory/files, lock, installed
executables and archive DLL against owner/user writes, deletes and DACL changes.
Existing control files are checked before loading. Binary/config pins reject
reparse points, extra file links, untrusted owners/writers and remote install paths.
Mutable state is validated without holding a file pin across its atomic replacement.
The native path policy retains the application's ordinary/MAX_PATH limits.

Known execution owners need directory traverse/read-attribute access to the lease
ancestors, without listing/reading other owners' service data. The host grants
enrolled owners read access to file-actions.lease only; LockFileEx works through
that read handle. They get no write/delete/DACL rights on control state. The
service SID receives pipe server rights and minimum query/synchronize rights on
owner processes, plus query-only token rights; it gets no duplicate/VM-write
rights from this protocol. Clients can query/synchronize the broker process to
pin its SCM identity. None of these runtime helpers run during unit tests.

## Protected enrollment configuration

The installer prepares service.json, owned/protected by an administrator/System/
the trusted broker. It contains no passwords, executable overrides or arbitrary
task names. This is an example of its format, not a command to install it:

```json
{
  "schema_version": 1,
  "broker_sid": "S-1-5-19",
  "owners": [{"owner_sid": "S-1-5-21-1001"}],
  "power_grants": []
}
```

At most 1,024 owners/grants and 256 KiB of configuration are accepted. Strict
types, duplicate/unknown fields, privileged broker/system owners and invalid
identifiers are rejected without partially changing the prior parsed policy.

Each owner's task path is derived as \CEZEO\BackUpTime\<owner SID>. Provision it
explicitly through Task Scheduler/installer under the owner's intended account;
Windows stores unattended credentials, not BackUpTime JSON. Before launch and
recovery the native adapter verifies:

- Exact principal SID, least-privilege run level, one executable action and no
  independent triggers/group principal.
- The protected installed BackUp.Worker.exe, exact arguments --ticket $(Arg0),
  and its installed working directory.
- Enabled demand start, parallel instances, no battery/idle/network admission
  conditions, and explicit PT0S execution limit.
- Protected task ownership/DACL: System/Administrators can maintain it; broker
  service SID and intended users receive read/run access without task mutation.

Password logon is the unattended mode. Interactive-token tasks require an active
matching sign-in and cannot claim logged-off readiness. S4U is recognized but does
not supply unattended owner readiness; file/execute jobs are explicitly rejected
because network/EFS requirements cannot be established by resolving paths as the
broker. Unsupported accounts/logon policies stay blocked until qualified.

Task inspection cannot prove stored credentials are still usable. Run failures
retain their native error when available; an instance which exits without an
authenticated result is recorded as aborted/cancelled, not successful. Missing
tasks or unverified old-instance termination fail startup closed. Recovery stops
validated old instances and proves they ended before marking accepted jobs
interrupted. It launches no replacement/replay of uncertain work.

Public hello and captured list/jobs/log pages can include owner_status. It is
owner scoped (all original owners for an elevated administrator) and contains
ready/error/checked task metadata. Queries read a bounded cache; they do not issue
Task Scheduler lookups on behalf of a UI. The coordinator refreshes metadata,
while actual launches revalidate the task. Ready metadata is not proof of valid
credentials, network access, an archive DLL or VM qualification.

## Worker capability and runtime

Task args contain only a cryptographically random 256-bit hexadecimal capability.
The accepted immutable job, owner/revision/action IDs, device context and lease
path come from the authenticated broker. A process cannot claim two capabilities
or substitute a different process after binding. Every message rechecks primary
owner token, non-elevated context, live pinned process and the installed image's
native path; wire SIDs/PIDs do not supply authority.

The private endpoint is \\.\pipe\BackUpTime.Owner. Worker commands use protocol 1
framing and role=worker with the ticket capability. get_job returns job_schema=3,
the checked job envelope and lease; subscribe reports cancellation; run requests
only a snapshot-bound message/sound/power index and includes an exchange deadline;
update supplies a validated terminal result. Unknown fields/commands, changed
snapshots/results, cancelled late fetches and completed-capability execution fail.
Snapshot payloads are capped at 700 KiB before launch; all wire frames retain the
1 MiB ceiling. Unrepresentable data never gets an unbounded transport allocation
or a claimed successful outcome.

The worker verifies a loaded owner profile/HKU hive and matching USERPROFILE
before creating its runtime. It checks cancellation before runtime creation and
again before engine start, then maintains an independent control loop. Broker
loss cancels the job; no local scheduler or alternate account is selected.
Environment/HKCU/custom folders, UNC/EFS access and filesystem operations resolve
inside that owner process. Mapped network drives are rejected; configure UNC paths.
The existing EFS/content-verification, staged publication, failure-chain and
source/target safety policies remain in the shared engine.

Process actions use an absolute .exe and explicit CreateProcess application name
under the owner token. They use no broker/ShellExecute/elevation/URL/document
fallback, wait for exit, fail on nonzero exit, and contain descendants in a
kill-on-close job object. This is the service execution policy; legacy interactive
execution remains unchanged until cutover. Process actions, power, audio and
presentation backends are mocked in regression tests.

Terminal results preserve per-action native diagnostics and successful backup
progress through the coordinator. Phase 7 adds bounded latest-report heartbeats,
authorized job-page presentation and owner-scoped history in the MFC client; it
does not archive every per-file success.

## Owner-session actions

The session agent must run explicitly in the signed-in owner's active session.
No broker desktop or privileged WTS/CreateProcessAsUser fallback is used. The
broker authenticates the session agent's primary SID, session ID, live image and
active WTS account. It permits one agent per owner/session and at most sixteen
registrations, expiring missing heartbeats.

A message/sound action selects one active matching owner agent. It never fans out.
Stable request IDs let the same agent recover a lost delivery response; foreign
sessions cannot poll, acknowledge or supply another owner's result. The agent
accepts only message/sound definitions, with a maximum 30-second deadline and an
independent cancellation monitor. Task dialogs close on cancel/deadline; sound
acknowledges asynchronous playback admission. Offline, disconnected, expired or
failed presentation returns a failed action and stops the remaining chain.

During graceful shutdown, private clients may exchange with the same verified SCM
process in STOP_PENDING; public clients still require RUNNING. A missing/zero/
mismatched SCM PID fails closed even during draining. Positive SCM behavior and
permission to query real owner sessions remain VM qualification gates.

## Power policy and persistence

Power is disabled by an empty power_grants array. Every grant must name owner_sid,
schedule_id, action_id, positive revision and the SHA-256 digest of the exact
action definition (ActionDigest). An edit/revision/action/owner change cannot
reuse it. Only the accepted snapshot is used, never a supplied command/flags path.

The coordinator's version 3 envelope reads versions 1/2 and records per-job
power_intents. It atomically spends each granted action before calling native
power. The broker rechecks stop/cancellation, request deadline and worker lifetime
after publication. Failure, ambiguous publication, expired requests, worker exit
and replayed intents cannot invoke it. A crash after spending the intent does not
automatically repeat power on recovery.

The native backend temporarily enables an already assigned shutdown privilege;
it never grants that privilege or switches account. Approved shutdown/reboot/
power-off and hibernation are supported; service-desktop logoff and unsupported
operations fail closed. Real power/hibernation is unqualified and never exercised
by these tests.

## Validation boundary

scripts/test-host.ps1 independently builds/runs tests/host/main.cpp.
scripts/test.ps1 -HostOnly selects it through the solution; full suites include it.
All four app/component images are checked for x64 PE32+/subsystem 10.00.

Tests use synthetic owners/mock tasks and effects, current-token native pipes,
disposable native Sync/lease fixtures and owned crash children. They cover strict
task/config/ACL/token rules, capability binding, session routing/cancel/deadlines,
power admission/ledger/crash recovery, profile failure, private-channel draining,
status checkpoints/failures and owner/admin readiness isolation. They do not
install/register/stop real services/tasks or change accounts, credentials,
machine autorun, ProgramData or real backup payloads.

Plan 49 remains pending. Qualify actual protected task registration/credentials/
batch rights, boot/logoff, restricted service-SID ACLs and process/token query
grants, profile/HKCU/environment/EFS/UNC, WTS permissions/session switching,
SCM PID/status transitions, native notification teardown, OS/COM/provider
timeouts and recovery, hardware power behavior and the real x64 7z COM ABI before
deployment/cutover. Local API compilation and synthetic tests do not prove these.

Primary references:
[Task security contexts](https://learn.microsoft.com/en-us/windows/win32/taskschd/security-contexts-for-running-tasks),
[RunEx](https://learn.microsoft.com/en-us/windows/win32/api/taskschd/nf-taskschd-iregisteredtask-runex),
[restricted service SID](https://learn.microsoft.com/en-us/windows/win32/api/winsvc/ns-winsvc-service_sid_info),
[SCM status](https://learn.microsoft.com/en-us/windows/win32/api/winsvc/ns-winsvc-service_status),
[native image paths](https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-queryfullprocessimagenamew).
