# Plan 47: UI and Windows service separation

Status: implementation started with phase 1. Plans 48 and 49 split its engineering
work from isolated Windows qualification; plans 50-57 cover phases 2-9. The user
selected harness preparation with VM qualification pending. Phase 1 is not fully
qualified until plan 49 is completed.

Phase 2 engineering (plan 50) is complete at the user's explicit request while
plan 49 stays pending. Headless domain/ownership definitions, the desktop JSON
bridge and UI model adapters pass Debug/Release regression gates. This does not
satisfy phase 1 qualification or authorize service installation, live migration
or cutover. The overall architecture plan remains in progress.

Phase 3 engineering (plan 51) is complete. It extracts the shared native implementation into a
headless engine with explicit runtime/reporting/cancellation boundaries and an
independent native/job regression executable. Desktop compatibility adapters keep
the current scheduler running. Plan 49 remains pending; this does not activate
service execution, cross-process coordination or owner-scoped UI/IPC. Debug and
Release full regressions, the standalone engine build/tests and formatting pass.

Phase 4 engineering (plan 52) is complete: the headless durable coordinator,
bounded owner/job store, timer/device providers, immutable acceptance/one-shot
transitions, surviving-worker reconciliation and cross-process file-action lease
pass Debug/Release full and standalone regression gates. The current desktop
scheduler is not cut over. Plan 49 remains unchanged and pending; owner-process
enrollment/SCM/native notification transport, authorized IPC, UI client and
deployment remain later phases. The overall architecture remains in progress.

Phase 5 engineering (plan 53) adds bounded authenticated local pipe server/client,
strict versioned framing/schema, owner/admin authorization for every command,
atomic durable request receipts, paged snapshots/exports and owner-local journal
cursors. Independent current-token IPC and synthetic-owner tests accompany full
Debug/Release checks. The desktop remains on its existing scheduler. Plan 49 VM
qualification remains unchanged and pending; SCM/enrolled workers (plan 54), UI
client (plan 55), migration/deployment and release qualification remain ahead.
Overall implementation remains in progress.

Phase 6 engineering (plan 54) adds the SCM host, owner task/worker and session
agent components, protected provisioning policy, profile/primary-token/image
validation, cancellation/draining and revision-bound single-use power grants.
No service/task/account was installed, and the legacy desktop scheduler remains
active. Plan 49 is unchanged and pending; real boot/logoff/credential/restricted-
SID/WTS/provider qualification is still required. UI client/report presentation,
installer/enrollment provisioning and migration/cutover remain plans 55-57. The
parent architecture is still in progress, not fully runtime qualified.

Phase 7 engineering (plan 55) replaces production UI-local scheduling with an
asynchronous authorized service client. It preserves legacy JSON for explicit
migration, retains revision-checked editor drafts and adds owner-scoped jobs/
history/filter/live-report presentation. Closing the UI does not affect service
work. No service/task/account was installed. Plan 49 remains pending; installer/
enrollment/migration/cutover and release qualification remain plans 56-57. The
parent architecture remains in progress.

Phase 8 engineering (56/59/60) is complete: owner-bound disabled import/export,
immutable migration snapshots, exact reconciliation, protected fixed-root installer,
least-privilege owner enrollment, execution cutover, build negotiation and retained
rollback/removal evidence. Debug/Release and injected/native fixture regressions
are recorded in the child plans. No machine installation occurred. Plan 49 remains
pending; phase 9 (57) must qualify actual accounts/SCM/providers/archive DLL and
boot/logoff/crash/deployment behavior before release. The parent remains in progress.

Phase 9 local harness work (plan 61) is complete; plan 62 retains real Windows,
archive ABI and qualified-baseline evidence. The user confirmed that a disposable
VM is still unavailable. Plan 49 stays unchanged and pending. Local evidence cannot
complete phase 9 or qualify release on its own.

## Confirmed requirements

- Keep the x64 Windows 10+/VS 2022 v143 baseline and existing backup safety rules.
- Use a Windows service: scheduling and backups continue with the UI closed and
  with no user signed in, provided that owner's unattended execution is enrolled.
- Ordinary users see only their own schedules. An elevated administrator sees all
  schedules and the owner of each. Enforce this in the service, not just the UI.
- Preserve existing readable configuration, action order, filters, Sync mirroring,
  failure-chain behavior, cancellation, bounded workers and file-operation guards.
- Implement in independently validated phases with lowercase commits. Creating
  this plan does not authorize installing a service or migrating live user data.

## Current coupling to remove

`CoreObject` owns models/jobs/persistence together with images, languages and UI
settings. Constructors use global `Core()` for localized names. `Entry` combines
domain data with Edit/GetImage/GetListDispInfo and list observer indices.
`AbstractContainer` combines ownership/JSON with list controls and modal editing.
`CBackUpDlg::OnTimer` drives scheduling, cleanup and updater polling;
`OnDeviceChange` dispatches volume events. Closing the dialog therefore controls
the execution lifetime. Actions and archive/file adapters also call Core logging,
localization and UI error helpers. `CESettings*` uses MFC profiles, HKCU, AppData
and interactive-session paths. `CEUpdaterService` is an updater helper, not an SCM
Windows service; do not confuse it with the proposed execution host.

These boundaries need extraction; moving the existing Core singleton into a
second executable would retain UI dependencies and the wrong user identity.

## Component and project boundaries

Proposed names/paths, to be introduced incrementally:

| Component | Responsibility | Dependencies |
| --- | --- | --- |
| BackUp.Domain / domain/ | Schedule/action/event/folder/filter definitions, validation, stable IDs, clone/JSON adapters, result types | Standard C++; existing JSON adapter |
| BackUp.Engine / engine/ | Execution, job snapshots, filters/traversal, copy/Sync/delete/archive, progress/cancellation | Domain; explicit Windows file/archive/runtime adapters |
| BackUp.Contracts / contracts/ | Versioned commands, DTOs, framing, authorization inputs/results | Domain value types; no windows, UI pointers or model ownership |
| BackUp.Service / service/ | SCM host, scheduler, device source, authorized API, durable state, admission and worker coordination | Domain/Contracts; Windows service/IPC/storage adapters |
| BackUp.Worker / worker/ | Headless execution under the schedule owner's account | Engine/Contracts; no dialogs, shell UI, images or localization files |
| Existing BackUp.exe / ui/ | MFC dialogs, editors, lists, tray, localization/help and user-session notifications | Domain/Contracts/client adapters; no local scheduler or file executor |

The worker executable is part of the logical service component. Separate owner
processes prevent a central service's privileges from becoming backup privileges
for every user. Use static libraries/internal interfaces; retain static Release
CRT/MFC where needed and preserve the archive DLL's existing COM ABI. Temporarily
retaining CString/nonvisual MFC in adapters is acceptable during extraction, but
the final domain/contracts and headless engine must not require CWnd, resources,
AfxGetApp profile storage, modal errors or global UI Core initialization.

## Ownership, authorization and administrator view

1. Persist `owner_sid` as the authoritative immutable account identity, plus stable
   schedule/action IDs and a configuration revision. Resolve a display name from
   the SID; an account rename never transfers ownership. Unresolved/deleted owners
   display the SID and an unavailable-account state to administrators.
2. Authenticate each pipe client using its Windows token. Derive the caller SID
   and enabled administrator/elevation state server-side. Never trust caller-sent
   owner names, SIDs, an `is_admin` flag or a schedule ID as authorization.
3. List/Get/Create/Update/Delete/Run/Cancel/Subscribe/Export all check ownership.
   A normal create assigns the caller SID; a client cannot forge another owner.
   Normal users can manage their own definitions and jobs only. Foreign IDs return
   a non-disclosing denied/not-found result. Ownership transfer is outside v1.
4. An elevated administrator can query/manage all owners; the UI shows an Owner
   column and owner filter, including job/history views. A filtered non-elevated
   admin token receives the ordinary own-schedule view until explicitly elevated.
   Administrative edits/runs retain the original execution owner. Creating a
   schedule on behalf of another owner is a separate authorized command requiring
   that owner's execution enrollment; never silently assign the administrator.
5. Apply the same scope to counts, status, histories, errors, resolved paths,
   progress, notifications and live subscriptions. Never broadcast all records to
   every UI and filter client-side. The service rechecks access on requests and
   subscriptions; reconnect/elevation changes discard stale cached snapshots.
6. Audit administrative changes with acting SID, owner SID, schedule/job ID,
   revision and outcome. Do not log passwords or include other owners' records in
   an ordinary user's diagnostics/export. Administrators' OS-level access remains
   outside application isolation guarantees.

## Execution identity and unattended credentials

Recommended v1: one restricted service broker, with on-demand Task Scheduler
workers registered for each owner. Task Scheduler supplies the owner's execution
context and stores unattended credentials; BackUpTime does not invent a password
store. Use password logon when network/EFS access is required, least-privilege run
level, a protected installed worker path and no calendar/device triggers in these
tasks: BackUp.Service alone decides when a job runs. Explicit enrollment handles
credentials and required batch-logon rights through Windows APIs. Grant only the
broker's required read/run rights to enrolled tasks; it cannot modify principals
or arbitrary task executables. Validate principal, executable and task definition
before launch; authenticate the resulting worker token and job capability.

SCM broker identity should be LocalService plus a service SID and explicit ACLs
for its store, pipes and enrolled tasks. Validate that rights model in the first
Windows spike; use an explicitly configured dedicated account if necessary, not
an automatic LocalSystem fallback. The broker never executes arbitrary user
commands or accesses backup paths using broker privileges. Machine power actions
are a separate administrator-enabled capability.

Do not substitute S4U for password enrollment transparently: S4U does not provide
network/encrypted-file access. Interactive-token enrollment is explicitly marked
"requires sign-in" and does not satisfy unattended readiness. Password changes,
disabled accounts, missing logon rights and unavailable credentials put that
owner's jobs in a clear blocked/failed state; no fallback to another principal.
Qualification must include the actual supported local/domain/Microsoft-account
enrollment combinations before they are advertised.

Use UNC paths rather than relying on an interactive user's mapped drives. Resolve
environment variables, HKCU/custom folders, profiles and EFS in the execution
owner's context. Owner-specific HKCU/profile failures fail closed. Capture device
event context from the service, then apply the existing guarded suffix/path rules
inside the worker. Never expand a user's path as the service account or trust an
unverified expanded path supplied by the UI. Keep the current EFS fallback and
content-verification policies; account changes never weaken them.

## Service scheduling, execution and interactive actions

- One service-owned coordinator serializes schedule mutations/admission, snapshots
  accepted configurations and event context, and owns timers/device notifications.
  UI instances submit commands and receive snapshots; closing one changes no job.
- Keep at most four admitted execution workers globally across all owners. Move
  the single cancellable file-action lease to service coordination: the current
  process-local lease alone cannot serialize multiple worker processes. Release
  grants on verified worker termination; preserve all per-worker native guards.
- Rejected admission retains event ownership for retry. Accepted job intent,
  activation and one-shot removal must be persisted together before acknowledgment
  and execution. Do not promise exactly-once execution for arbitrary process/power
  side effects across crashes. Interrupted jobs become interrupted/unknown; do not
  automatically replay destructive chains. File retries re-enumerate and preflight
  fresh state. Preserve existing minute/weekday matching; no implicit missed-run
  catch-up policy change.
- Timer and device providers are injectable. Evaluate service-side volume
  notifications (CM_Register_Notification or a service device handler) and cached
  removal labels independently of any UI session. Callbacks enqueue events, not
  perform filesystem work or hold coordinator locks across callbacks.
- Copy/Sync/archive/delete/pause execute headlessly. Process actions explicitly
  select owner background execution or an interactive owner-session request;
  legacy ShellExecute/document/URL behavior requires migration review. Launch
  background executables under that owner, never the broker account.
- Message/sound/show-window actions use an authenticated UI agent in the owner's
  session, not an administrator viewing that owner's schedule. Bound requests to
  a job/action/request ID, owner and session; accept only that agent's reply.
  Default to a 30-second unavailable-agent deadline, then fail the action and stop
  the chain. Message acknowledgment preserves the existing success decision;
  sound acknowledges successful start, not completion. Cancellation unblocks waits.
  Multiple sessions select one registered owner agent deterministically; do not
  duplicate a prompt in every session. Offline notification attempts never report
  success silently and cannot hang service shutdown indefinitely.
- Power actions need explicit administrative policy and audited admission, then
  cancellation/failure checks immediately before acting. They cannot be used by
  an ordinary owner's editable schedule to invoke broker privileges.

## IPC, state and UI contracts

Use asynchronous local named pipes with explicit DACLs, remote clients rejected,
bounded connections, payload sizes/queues and cancellation/deadlines. Protect pipe
creation against another process claiming the server name; clients verify the
server belongs to the installed SCM service before sending enrollment material.
Avoid broad generic pipe-write grants that permit creating server instances.
Authorize each command after authentication; temporarily impersonating a client
for identity checks is not the backup execution identity. Revert impersonation
before broker storage/coordination and never leak it onto a reused thread.

Define a versioned length-delimited UTF-8 envelope with command/request ID,
protocol version, expected revision and result/error code. Set a 1 MiB frame
ceiling and bounded paged snapshots/history; reject unknown required versions,
truncated/oversized frames and invalid schema before touching state. Paginate large
configuration exports under a consistent revision instead of unbounded responses.
Use revision checks to reject conflicting edits from two UI instances. Deduplicate
mutating request IDs per authenticated actor across disconnect/retry and restart;
reconnecting must not run a job twice. Define durable retention and expiry errors.

Snapshots/events contain IDs and immutable values, never HWNDs, pointers, list
indices or mutable container references. A bounded event sequence/cursor allows
reconnect; expired cursors trigger an authorized fresh snapshot. Slow UIs cannot
block the scheduler or workers. UI edits remain local drafts until the service
validates and commits the expected revision. Offline UI is visibly disconnected;
it must not start a second local scheduler or claim pending edits were saved.

Put authoritative service state under protected ProgramData/CEZEO software/
BackUpTime. Keep per-user language, window placement, tray and connection
preferences in the existing AppData/profile locations. Store logical schedule and
accepted-job metadata in one versioned, size-bounded atomic state envelope so
activation/one-shot changes cannot tear across independent JSON files. Preserve
existing action JSON keys within that envelope and support explicit legacy JSON
import/export. Reuse verified staged write/flush/close/publication. Phase 5 keeps
bounded owner-bearing audit/change metadata in the same atomic envelope as
mutation receipts/outcomes, so reconnect decisions cannot tear across stores.
Any later detailed archival log store stays separately bounded and authorized.
Never make ProgramData world-readable to support UI access; access flows through
the authorized API.

## Migration, lifetime and deployment

Import explicitly selected legacy data as the authenticated importing owner;
an administrator importing another user's file must explicitly select/confirm its
owner. Preserve original files and a manifest/hash backup, validate the whole
candidate before atomic activation, and mark identity/interactive/network/power
requirements needing setup. Never infer ownership from aliases or arbitrary JSON.
Keep schedules disabled until execution enrollment and migration review succeed.

Use one protected machine-wide execution-owner gate during cutover. Stop legacy
admission, cancel/join old workers, publish the migrated state, then activate the
service. Never run old and new schedulers together. Interrupted migration leaves
the previous readable snapshot intact. Rollback stops/joins service workers and
exports a compatible owner-scoped snapshot; it never starts the monolith merely
because the pipe disconnected. Do not change existing backup files in migration.

SCM start/stop/control handlers return promptly and post work to the coordinator.
Report START_PENDING/STOP_PENDING/checkpoints while loading or cancelling; reject
new admission, cancel workers/interactive requests, join and flush owned state
before STOPPED. UI exit only detaches. UI startup and service startup are separate
settings. Service crashes retain diagnostics and require bounded SCM recovery;
recovery does not automatically repeat uncertain destructive work. An OS-forced
termination remains a crash case, not a successful graceful stop.

Installation/upgrade/uninstall is an explicit elevated operation. Protect binaries,
archive DLL, task definitions and service registration; use an absolute quoted
service binary path. Verify compatible protocol/build before clients submit work.
Upgrades drain admission, stop/join, replace binaries, migrate a staged store and
restart with rollback data retained. Removal preserves backup data and exported
configuration by default. Updater downloads/UI can remain user-side initially;
replace-and-restart belongs to an explicit elevated installer, not a service pipe
command accepting an arbitrary executable path. Package an actual x64 archive DLL.

## Phases and acceptance gates

Implementation tracking: phase 1 engineering is plan 48 and isolated qualification
is plan 49. Phase 2 through phase 9 map to plans 50 through 57 respectively. All
plans are separate files in this folder; their status records actual progress.

| Phase | Implementation scope | Required evidence before lowercase commit |
| --- | --- | --- |
| 1 | Inventory globals/UI calls; Windows identity/enrollment/device/SCM spike; contracts and ownership schema | Two ordinary accounts plus elevated/unelevated admin; offline owner worker launch; broker task/pipe ACLs; supported account matrix; no production install during unit tests |
| 2 | Extract domain models/JSON/clone/validation; move list/edit/image behavior to UI adapters | Existing action/event/schedule/folder/filter/editor suites pass; independent serialization compatibility fixtures; direct copy ownership tests; domain builds without UI initialization |
| 3 | Extract headless engine and explicit logging/progress/cancellation/runtime adapters | Existing native safety suites and archive mocks pass without UI/resources; failures remain structured, staged-output ownership unchanged; headless Debug/Release executable |
| 4 | Durable coordinator and per-owner job state; scheduling/device providers and global admission/lease | Fixed clock/device tests; accepted/rejected/crash boundaries; four-worker and cross-process lease tests; cancellation/join and interrupted side-effect policy |
| 5 | Authorized IPC server/client, schema/version/revision/idempotency and subscriptions | Fragmentation/oversize/schema/version/auth/spoof tests; own-only reads/writes for every command; admin all-owner queries; reconnect/duplicate commands/backpressure; no cross-owner notifications/logs |
| 6 | SCM host, enrolled owner workers and session UI action adapter | Boot without UI/sign-in; owner ACL/network/HKCU/EFS cases; offline interactive deadlines; process/power restrictions; session switching; stop while copying/archiving/waiting; broker privileges never used for file jobs |
| 7 | MFC UI client and administrator Owner column/filter; remove local execution | Hidden editor/main tests use fake service; ordinary user sees only own rows/counts; elevated admin sees owners; failed/conflicting/offline save stays a draft; closing/reopening UI leaves work running |
| 8 | Legacy import/cutover/rollback, installer/updater and documentation | Disposable multi-user migration and crash tests; one execution owner; all JSON options/order retained; upgrade/rollback/uninstall tests; installer never changes backup payloads |
| 9 | Release qualification | Full Debug/Release, format and all security/IPC/SCM tests; real Windows service account/provider/network/EFS/device runs; actual x64 7z DLL; boot/logoff/SCM recovery stress; resource/throughput comparison with qualified baseline |

Track each phase in a follow-up implementation plan with scope/status/test logs
and one lowercase completion commit. No fixed dates or performance claims before
phase 1 qualification. Tests use disposable profiles/data and simulated power,
process and notification effects; actual installation and machine actions belong
to an explicitly authorized disposable Windows qualification environment.

## Primary Windows references

- [Service UI/session isolation](https://learn.microsoft.com/en-us/windows/win32/services/interactive-services)
- [Service access to redirected drives](https://learn.microsoft.com/en-us/windows/win32/services/services-and-redirected-drives)
- [Named pipe security and access rights](https://learn.microsoft.com/en-us/windows/win32/ipc/named-pipe-security-and-access-rights)
- [Service user accounts](https://learn.microsoft.com/en-us/windows/win32/services/service-user-accounts)
- [Task security contexts and enrollment rights](https://learn.microsoft.com/en-us/windows/win32/taskschd/security-contexts-for-running-tasks)
- [Task logon types and S4U limitations](https://learn.microsoft.com/en-us/windows/win32/api/taskschd/ne-taskschd-task_logon_type)
- [Service control handler lifetime](https://learn.microsoft.com/en-us/windows/win32/services/service-control-handler-function)
- [Device notifications without a window](https://learn.microsoft.com/en-us/windows/win32/api/cfgmgr32/nf-cfgmgr32-cm_register_notification)

Planning validation: inspected current Core/domain/UI/execution/persistence/build
boundaries and checked the Windows references above. Implementation feasibility
and Windows account/provider qualification are explicit phase gates, not claimed
as completed by this document.
