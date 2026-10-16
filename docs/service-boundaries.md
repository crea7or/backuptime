# UI/service extraction inventory and phase 1 contracts

The running application is still the legacy single-process scheduler. The new
headless projects establish tested boundaries; they do not yet protect or migrate
the old UI's schedules. Plan 47 and phase plans 48-57 govern the transition.

## Coupling inventory

| Current owner | Coupling to extract | Target boundary |
| --- | --- | --- |
| CoreObject | Models/jobs/persistence mixed with Images, LanguagesContainer and UI/profile settings; global Core lifetime | Service coordinator, engine runtime interfaces, separate UI composition root |
| Entry and model constructors | Localized names through Core; Edit/GetImage/GetListDispInfo and listItemIndex in domain base | Pure models and IDs; localized UI presenters/editors/observers |
| AbstractContainer and specialized containers | Ownership/JSON mixed with lists, selection, modal edits and column layout | Domain ownership/storage plus UI adapters |
| CBackUpDlg::OnTimer/DispatchEvent/OnDeviceChange | UI drives schedule matching, job reclamation, device label cache, saving and tray/update coordination | Service event loop/device provider; UI snapshot client |
| Schedule::SubmitJob/Edit; Job; JobsContainer | Global Core admission; MFC worker ownership; progress bindings; editor drafts | Durable coordinator, immutable owner-bound jobs, explicit worker and editor adapters |
| ActionsContainer::StartActions | Localized outcome logs, elapsed timing and global Core logging | Structured engine events with owner/job/action IDs; UI localization |
| Copy/Sync/Delete/ItemsContainer | Core options/logs mixed with guarded native operations and process-local execution lease | Explicit execution context and cross-process lease grants; retain native handle/path guards |
| Action7zip and 7zip/CE7Zip adapter | Global diagnostics/runtime and COM/native archive boundaries | Headless checked archive adapter; preserve vendor SDK ABI/licenses |
| Execute/Sound/Message/Power | Shell/desktop/audio/modal actions and ambient privileges | Owner worker or bounded authenticated owner-session action; separate admin power policy |
| CESettingsSystem/Interface/Windows/RunTime | AfxGetApp registry profiles, language/fonts, AppData and HKCU, shutdown privilege | UI preferences; protected service store; owner runtime resolver |
| CEFileError and helper error paths | Modal/localized errors in shared native helpers | Structured native failures retained across cleanup |
| CEUpdaterService/CEHTTPReader | Existing updater worker, not SCM execution service | Keep independent UI/updater boundary; elevated installer later |

Do not remove these dependencies by globally replacing Core or merely linking MFC
into a service host. Move declaration/reference groups with builds between them.
Phase 2 moves UI behavior off models; phase 3 moves execution dependencies. Keep
native guard/cancellation/publication tests running throughout both phases.

## Foundation implementation

BackUp.Contracts builds ownership/revision/enrollment policies with only standard
C++ and the existing JSON library. BackUp.ServiceFoundation owns the Win32 token,
pipe security and read-only platform adapters. Each has a local stdafx bootstrap;
neither includes the root MFC PCH. The standalone service_boundary executable
links these libraries without application objects/resources or global Core.

Metadata v1 is a separate object with exactly schedule_id (canonical lowercase
UUID), owner_sid (canonical decimal SID text), and positive signed-64-bit revision.
Legacy records lacking ownership are rejected by this contract; explicit import
will bind the authenticated importing owner in phase 8. Existing action JSON and
runtime persistence are untouched. Revision checks reject concurrent edits and
overflow; ordinary creation derives the owner from trusted token identity. An
administrator must use the explicit create-for-owner path to select another SID.
Update cannot transfer ownership even for an administrator.

CallerIdentity is trusted in-memory server input, not a serialized request type.
Windows token readers derive its SID and enabled/elevated administrator status;
invalid tokens/pipes never fall back to the process identity. Metadata rejects
is_admin/caller_sid and other unknown fields. Unknown operations fail closed.
Pipe authentication rejects existing thread impersonation and restores its own
impersonation before publishing identity. Restoration failure terminates rather
than returning an incorrectly impersonated thread to a server loop.

Pipe DACLs explicitly grant System/Administrators/broker full rights and the
enrolled client only data/attribute/synchronization rights, excluding creation of
pipe instances. The native fixture uses exclusive first-instance creation and
remote-client rejection. Full server PID verification, framing, paging, connection
limits and per-request authorization remain phase 5 work, not a claim about the
phase 1 probe. No persistent named pipe endpoint is installed by tests.

Enrollment policies distinguish password, S4U and interactive execution. A task
must be validated and its worker SID match its owner. Password enrollment requires
credentials and batch-logon rights; S4U cannot satisfy network/EFS needs;
interactive enrollment cannot claim unattended readiness. These flags represent
trusted adapter observations, not credentials or proof supplied by a UI. Phase 6
will read actual task definitions/worker tokens; synthetic readiness is not Windows
account qualification.

The coordinator lifecycle contract permits admission only while running and
requires joined workers plus flushed state before reporting stopped. This pure
state model is not an installed SCM service. The read-only platform probe queries
SCM connectivity, Task Scheduler COM connectivity and volume-notification API
registration/unregistration; it neither changes machine configuration nor proves
boot/logoff behavior.

## Validation and remaining qualification

Phase 2 introduces BackUp.Domain (domain/), a standard C++17 library using tagged
owning configuration values rather than duplicating the runtime inheritance tree.
Its scalar JSON fields are UTF-8/int64/bool values, and nested definitions are
owned value collections with deep copy/clone semantics. No model stores a window,
list index, localized resource, current account or implicit clock. The library
depends on the leaf ownership contracts from phase 1; neither library depends on
the legacy desktop facade. The standalone domain_tests executable needs no MFC,
Core initialization, language files or resources.

AbstractContainer validates/imports/exports desktop configuration through this
codec and existing scalar validation forwards to the domain implementation.
The legacy classes retain typed option accessors and project native/editor state
to JSON as compatibility adapters until engine/UI extraction in phases 3 and 7.
Their Edit/editor seams, images/list callbacks and list-control helpers live in
ui/model_adapters.cpp; UI observer state lives in ui/entry_state.h. Domain JSON
retains optional-field absence, while the desktop adapters retain their existing
default interpretation (including old copy EFS behavior). Execution progress is
represented as persisted values; phase 3 snapshots the current runtime progress
and publishes successful completion through weak bindings.

OwnedSchedule uses schema version 1 with identity, definition and action_ids.
The action ID vector is paired with the ordered action array; updates/reorders
must move the associated ID with its action. Copies retain IDs as drafts, whereas
creating a separate schedule requires explicit new IDs. IDs must be canonical,
unique within the schedule and supplied by trusted application code. Strict load
never infers an owner; explicit legacy import uses the authenticated caller or an
explicit elevated-admin owner selection and disables execution until later
migration review. Persisted owner and schedule identity are immutable on update,
revision checks reject stale drafts, and administrator edits retain the original
owner. Reserved identity/privilege fields are rejected inside configuration.
Enrollment gates on enabling/running, durable ID indexing/history and owner-scoped
IPC/UI views belong to phases 4-8; these values alone do not activate a service.

Run scripts/test-domain.ps1 to build/run just the independent headless domain
suite, scripts/test.ps1 -DomainOnly through the solution workflow, or the default
full suite. tests/domain_adapter_tests.cpp runs with -SchedulingOnly and verifies
the legacy/domain bridge against the same independently authored fixture.

Run scripts/test.ps1 -ServiceBoundariesOnly, or scripts/test-service-boundaries.ps1
for the standalone suite. Default full regression runs include this suite before
the MFC/native suites. scripts/qualify-service.ps1 writes a unique report under
build/qualification with the executable hash, actual caller SID/elevation and
native API status. -RequireQualified deliberately fails until the separate VM
gates have actual evidence. Reports contain no credentials.

Plan 49 describes collecting current-token probes under two ordinary owners and
both administrator contexts, then qualifying the service-SID broker, task ACLs,
logged-off owner execution, network/EFS/profile/device behavior and SCM lifetime.
The user selected harness preparation with that qualification pending. A current
account plus restricted-token test is useful regression evidence, not two actual
accounts or a logged-off service launch.

## Phase 3 engine boundary

BackUp.Engine is a Windows static library without MFC, Core, localization or
resources. It owns the existing guarded file operations, item traversal, native
Copy/Sync/Delete/archive implementation and progress model. Desktop action
facades and the independent engine_tests executable link that same implementation.
The engine exposes owning structured reports, cancellation, transfer checkpoints,
folder/filter selection and a host-supplied Runtime. Archive callbacks retain
native diagnostics across compressor threads and checked stream completion.

The new Job owns a deep domain snapshot, initializes COM on its worker, admits
at most four workers in this process and cancels/joins before destruction. A
rejected Start retains the job for retry. Runtime must outlive its jobs; external
backends must honor cancellation and bounded waits, and cannot destroy or join
their own executing job. Successful progress binds weakly to the original model;
failure, cancellation or a deleted owner never advances that model's progress.
Reports carry stage/error/path/attributes independently of localized UI messages.

WindowsRuntime resolves folder providers in the executing account, validates date
formats/device suffixes and requires ordinary absolute resolved file paths and an
absolute archive DLL path. It has no default process, power, sound or message
implementation: the host supplies those policies. The existing session backends
remain in ui/native_action_backends.cpp for the desktop compatibility path;
phases 6/7 replace them with authenticated owner/session routing. Desktop workers
queue reports for UI/coordinator draining, localization and message ownership.

Run scripts/test-engine.ps1 for the independent project, or scripts/test.ps1
-EngineOnly for its solution integration. Default full tests include 22 headless
native safety groups and six job/runtime groups before the domain, contract and
desktop suites. Tests use disposable file/HKCU/environment fixtures and mock
external actions. This is process-local engine evidence: cross-process leases,
durable scheduling, protected storage, authorized IPC, SCM hosting and the UI
client remain phases 4-8. Plan 49 VM qualification remains pending, including real
account/logoff/provider checks; an actual x64 archive DLL remains unqualified.

API references: [token membership](https://learn.microsoft.com/en-us/windows/win32/api/securitybaseapi/nf-securitybaseapi-checktokenmembership),
[pipe impersonation](https://learn.microsoft.com/en-us/windows/win32/api/namedpipeapi/nf-namedpipeapi-impersonatenamedpipeclient),
[logon modes](https://learn.microsoft.com/en-us/windows/win32/api/taskschd/ne-taskschd-task_logon_type),
[SCM lifecycle](https://learn.microsoft.com/en-us/windows/win32/services/service-control-handler-function).

## Phase 4 coordinator boundary

BackUp.Coordinator is a separate headless library. Its single event-loop owner
serializes schedule mutations, captures pending timer/device triggers, admits at
most four workers across owners and one per schedule, joins results and persists
successful progress by stable action ID. Ordinary callers receive only their own
definitions/jobs; elevated administrators retain owner metadata for every record.
CallerIdentity and WorkerHost remain trusted server-side inputs; they are not
serialized authentication assertions. The desktop scheduler is not switched over.

The host supplies a protected root. coordinator.lock provides exclusive instance
ownership; file-actions.lease is a retained single-link regular file shared by
all owner workers. Each native file action takes an exclusive byte-range lock
before its existing process-local lease and guards. A cancelled waiter acquires
nothing; only the executing worker's unwind/actual termination releases its
grant. Workers only require read access to that lease file. The broker's separate
state/coordinator.json publication parent lets state commits proceed while a
worker pins the common root. No security descriptor is relaxed to make this work;
installed account ACLs remain phase 6/plan 49 qualification.

One versioned 16 MiB/32-level envelope stores up to 1024 schedules, 1024 pending
triggers and 4096 owner-bound job snapshots/outcomes. New admission evicts a
terminal history record when that bound is reached; unresolved intents are never
evicted. A pending Run command means durably queued, not an execution admission.
Capacity/enrollment/prepare rejection leaves its trigger pending. Accepted intent,
activation and one-shot removal publish together before Start. An unpublished
failure leaves the old envelope intact; a failure after rename suspends admission
and retains the committed state. Cancel intent publishes before acknowledgement.
Completion retains worker ownership until join and durable outcome publication.
Stop rejects admission, cancels/joins, then persists; flush failure cannot report
successful shutdown. Configuration edits discard stale revision-bound pending
triggers and preserve accepted snapshots and authoritative activation/progress.

Startup calls WorkerHost::Recover for every nonterminal job. It must reattach an
old worker without launching work, or positively verify it is absent/terminated.
Unknown identity/liveness fails startup closed. The coordinator cancels/joins
survivors before marking uncertain intents interrupted and admitting new jobs;
this preserves the global bound across a broker crash. It never automatically
replays an accepted destructive chain. Real owner-process identity/capability and
Task Scheduler reconciliation are mandatory phase 6 host implementations.

WindowsClock preserves UTC minute/weekday/month/year matching, with no missed-run
catch-up. Once an observed match is pending, it can retry after its minute passes.
Backward time cannot repeat an already accepted event minute. Device callbacks
only Post bounded arrival/removal masks; label reads/matching run on the owner
loop, removal uses cached labels, and the first matching device event wins.
Unacknowledged notifications retain their prepared context through storage faults.
The transport must handle a false Post/Pump backpressure result; already durable
pending work continues draining even if fresh capture reaches the bound. Native
registration, transport overflow presentation and SCM callback lifetime remain
phase 6 adapters, rather than implicitly using the legacy UI window.

WorkerHost has no default broker executor. MakeEngineWorker explicitly adapts an
already verified owner's Runtime to the native lease and headless engine; the
test harness supplies that runtime under the current token with mocked external
effects. scripts/test-coordinator.ps1 builds/runs this independent project;
scripts/test.ps1 -CoordinatorOnly selects it via the solution. Current-token child
crash/lease/recovery tests and synthetic-owner isolation are engineering evidence;
real multi-account/logoff/SCM/task/provider qualification stays pending in plan 49.

Native lease reference: [LockFileEx lifetime and cancellation-compatible immediate
locking](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-lockfileex).

## Phase 5 IPC library

BackUp.Ipc now implements the authenticated transport/dispatcher and durable
request receipts described in [Authorized coordinator IPC](authorized-ipc.md).
The state envelope is version 2 with version 1 read/atomic-upgrade compatibility.
Bounded owner-scoped audit metadata is included in that same atomic envelope;
it is not an independent source of truth for request replay. Standalone IPC
regressions use current-token pipes/synthetic owners and mock effects. The desktop
continues its current scheduler; SCM hosting, enrolled workers and UI cutover
remain later work and plan 49 qualification is still pending.

## Phase 6 host and execution boundary

BackUp.ServiceRuntime composes the SCM coordinator with validated owner task
instances, process/token/image-bound capabilities and bounded session agents.
[Service host and owner execution](service-host.md) defines provisioning, profile,
file lease, shutdown and native power policy. Coordinator state version 3 reads
versions 1/2 and persists per-job single-use power intents. Runtime task/image
validation never substitutes broker privileges for owner file/process execution.

Component executables compile and disposable/current-token/mock regressions run
without installation. Protected task/credential provisioning, real restricted-SID
permissions, SCM/logoff/account/provider behavior and the x64 archive DLL still
need plan 49/later qualification. The desktop remains on its existing scheduler;
UI/client/report presentation and migration/cutover are subsequent phases.

## Phase 7 desktop client

BackUp.exe now starts with client-only Core settings/catalogs; legacy schedules
and messages remain untouched for explicit migration. No UI timer/device/local-job
admission or disconnect fallback executes backups. client/service_client owns
a cancellable IPC thread and checked DTO snapshots; ui/service_view owns local
revision-checked drafts, administrator owner columns/filter and service job/history
presentation. Snapshot release bounds recurring refresh; pinned owner heartbeats
provide sampled live reports without changing durable execution authority. Closing
the UI joins only client I/O. UI startup preferences use HKCU and do not configure
service startup. See [MFC service client](service-client.md). Installation, migration
and plan 49 qualification remain pending. Historical phase descriptions above
record their earlier extraction boundaries.
