# BackUpTime

BackUpTime is a Unicode MFC Windows desktop backup scheduler. The main dialog
provides schedules, actions, events, messages and settings; worker threads execute
copy, 7-Zip archive, delete, process, pause, sound, message and power actions.
Sync files adds a one-way, single-source/single-target directory mirror with
target-only deletion enabled by default; source data must never be overwritten.

## Source map

- BackUp.cpp / BackUpDlg.cpp: application startup and main dialog.
- core_object.*: service ownership, startup, settings and JSON persistence.
- entry.*, abstract_container.*, *_container.*: domain entries and collections.
- schedule.*, job.*, event_*, action_*, folder_*, *_filter.*: execution model.
- file_operations.*: shared verified handles, guarded paths and staged native output.
- *_dialog.*, CE* controls, images.* and BackUp.rc: MFC UI and resources.
- CESettings*: registry profiles and per-user paths.
- language.*, languages_container.*: bilingual .language resources.
- 7zip/CE7Zip.*: application adapter; other 7zip files are bundled SDK code.
- picojson.h: bundled JSON library; picojson_utils.*: application adapters.
- HtmlHelp/: English/Russian help sources. plans/: migration and validation notes.
- contracts/ and service/: plan 47 headless ownership, identity and feasibility
  groundwork. The live app remains on its existing execution path until cutover.

## Build and compatibility

BackUp.sln and BackUp.vcxproj are the supported build entry points. The supported
baseline is x64 Windows 10 and later, using Visual Studio 2022/v143 and a Windows
10 SDK. Windows 10 APIs and newer standard-library facilities are permitted;
gate APIs introduced after the baseline or fail safely on unsupported providers.
Use static release MFC/CRT. Build Debug and Release with MSBuild, /p:Platform=x64.
Historical Vista/v120 plans describe superseded requirements.
The runtime archive DLL must be x64 and implement the bundled SDK's COM ABI;
legacy Debug/Release 7z.dll binaries are x86 and must not be packaged.

## Ownership and data

Containers own their entries; UI list item data and window arrays are observers.
Keep polymorphic destructors virtual and preserve deep-copy behavior for schedules.
Use std containers and unique_ptr for suitable ownership. Retain Windows handles,
MFC UI classes and COM reference counting at API boundaries. Use pointer-sized
types for pointers stored in LPARAM/DWORD_PTR. Windows transfer sizes remain DWORD
and require checked conversion from size_t. Keep locks scoped and account for
reentrant callers and worker lifetime before changing synchronization.

Updater workers use MFC/COM initialization, own their handles and stop/join before
window destruction. Keep network workers independent of Core and UI; consume
results on the main thread. One-shot schedule deletion requires accepted-job
results and removal of UI observers before releasing model ownership. Schedule
editors work on copies and publish only after successful validation and OK.

Sync uses source filters for copy/deletion scope, preflights both trees, rejects
overlapping roots/managed links, replaces files via temporary copies and prunes
extras only after successful copying. It derives from ActionCopy to reuse folder,
progress and worker-event binding; its execution logic is in action_sync.cpp.
Sync stops on the first copy failure, including committed output whose parent
guard could not be restored. Native temporary copies combine FAIL_IF_EXISTS and
COPY_SYMLINK so existing dangling links cannot redirect creation into the source.
Copy shares the staged native file operations and guards destination ancestors;
validate all source/target pairs before writes. Failed actions stop the remaining
schedule chain, including source deletion and power actions.
Enumerated items retain no-follow identity/metadata snapshots. Delete verifies
and pins each object, refuses read-only hard-link changes and stops on stale or
failed input. Attribute restoration must apply to the same verified handle.
Archive output is staged beside the destination and published only after checked
compression, input/callback results, writes, flush and stream close. The adapter
pins and verifies regular source files; source reparse points and unsupported
side volumes fail closed. Reuse the action's destination guard for publication.
Record committed ownership immediately after native rename, before observers or
guard recovery can fail. A later failure retains published output and still
stops subsequent actions and pruning; cleanup must never delete committed data.
Publication uses FileRenameInfoEx with replace/POSIX flags so delete-shared
readers retain their old bytes while the target name exposes the new file.
Verified-handle cleanup/deletion uses FileDispositionInfoEx with delete/POSIX
flags: a reader must not leave an owned temporary visible to the next Sync.
Owned cleanup remains enabled when a job is cancelled. Neither extended API
uses an ignore-readonly flag. Fallback is only for unsupported API/provider errors.
Access denied, sharing violations and cancellation must not trigger a retry.
Jobs admit at most four workers; file actions share one cancellable execution
lease, including disjoint roots and aliases. A rejected admission remains owned
by the schedule/event for retry. Preserve cancellation checks during traversal,
transfer and immediately before publication/deletion; cancelled runs never
advance backup progress. Core cancels and joins workers before releasing services.
Retain at most one duplicate native copy stream after flushing/closing completed
streams. Directory guards use a per-thread ledger with a 16384-handle ceiling;
reserve before opening/creating, release with the handle and fail on exhaustion.
Never drop required guards to continue a transfer after hitting a resource limit.
Copy/Sync optionally verify contents before skipping equal size/time files;
named streams force a complete native recopy in verification mode. New actions
disallow unencrypted EFS fallback; legacy loads retain their previous setting.
Keep these policies through cloning/JSON/editors. Plan 30 records fidelity limits
and the pending VSS design; current backups do not coordinate application writers.

User data lives in roaming AppData/CEZEO software/BackUpTime; registry profiles
contain application settings. Preserve JSON keys, language IDs, action order and
existing readable files. Do not run destructive backup/delete/power actions on
real user data during validation; use disposable fixtures for integration tests.

## Style and workflow

Use meaningful shared #define names for application resource, command, control
and timer IDs. Dispatchers, creators, menus and tests must reference the same
definitions; never duplicate their numeric literals at call sites. Preserve
existing serialized/resource values when naming identifiers.
Localized keys and groups use language_ids.h, including service UI labels and
legacy binding tables. Keep bilingual resource bytes and persisted native layouts
compatible. See docs/style-audit.md for framework/vendor/dormant boundaries.

Use the root .clang-format (Google with explicit repository overrides). Keep
stdafx.h first in translation units for precompiled headers. Follow Google C++
style for project-owned code: clear names, scoped ownership, explicit conversions,
small functions and self-contained includes. Preserve MFC override names,
Win32/COM ABI names, resources and third-party public interfaces. Rename identifiers
in declaration/reference groups and compile after each group; avoid blanket regex
renames. Keep vendor licenses and distinguish adapter changes from SDK changes.
Run scripts/format.ps1 to apply formatting and scripts/format.ps1 -Check to check
all tracked C/C++ files. MFC bootstrap includes and 7-Zip GUID instantiation have
explicit include-order exceptions; sorting them freely breaks compilation.

Record scope, status and validation in plans/. Commit after each completed plan
using lowercase messages. Stage only intended files and run git diff --cached
--check. Respect existing user edits. Validate both builds and formatting; focused
tests should cover ownership, ordering and compatibility changes. State Windows
runtime/provider and archive-DLL validation limits explicitly.
scripts/test.ps1 runs focused Debug/Release regression groups and a representative
lookup benchmark using application objects and disposable files under build/tests.
tests/action_tests.cpp covers every factory action's model and execution behavior;
scripts/test.ps1 -ActionsOnly runs it independently (--actions in the executable).
Keep process, power, audio, modal-message and pause-wait backends mocked; file
action fixtures stay under build/tests. Include new factory action types in the
test catalog; the suite rejects factory entries with no focused test group.
tests/event_tests.cpp covers every factory event's model and trigger decisions;
scripts/test.ps1 -EventsOnly runs it independently (--events in the executable).
Include new event types in its catalog. Use fixed calendar inputs and synthetic
device messages with an injected label reader; do not rely on physical hotplug
or wall-clock boundaries. System events are currently passive placeholders.
tests/scheduling_tests.cpp covers schedule models, submission/editor ownership,
job snapshots, action-chain outcomes and worker lifecycle. Run it independently
with scripts/test.ps1 -SchedulingOnly (--scheduling in the executable). Use
in-memory actions and signalled workers with bounded waits and unwind cleanup;
keep native action effects and interactive editors out of this unit suite.
tests/folder_tests.cpp covers all folder/filter factory types and matching rules;
scripts/test.ps1 -FoldersOnly runs it independently (--folders). Keep date-based
expectations on the virtual folder clock and use isolated environment/HKCU paths.
tests/service_tests.cpp uses isolated UTF-16 INI profiles and hidden controls;
-ServicesOnly / --services runs it independently. Mock startup registration;
never write machine autorun keys during tests. Maintain tests/coverage.md when
adding coverage for active application features.
tests/editor_tests.cpp uses hidden dialog resources and injected DDX failures;
-EditorsOnly / --editors runs it independently. Keep native pickers/help/actions
out of this suite and preserve editor drafts until successful validation and OK.
tests/application_tests.cpp covers startup/runtime/main-window coordination and
update/About presentation (-ApplicationOnly / --application). Isolate host paths,
network, tray, shell, privilege and autorun effects. scripts/check-resources.ps1
checks help references and English/Russian project membership before test builds.
scripts/qualify-files.ps1 runs serial stress, measured file workloads and isolated
child-process crash/recovery; JSON/CSV and failed logs go under build/qualification.
Keep requested toolsets, sampled resource peaks, warm-cache data and real runtime/
provider qualification distinct. Preserve native failure diagnostics across cleanup;
never hide host contention by adding blind retries or weakening directory guards.

BackUp.Contracts and BackUp.ServiceFoundation build without the root MFC PCH; their
local stdafx.h files are deliberately headless. tests/service/main.cpp runs with
no global Core or resources. scripts/test.ps1 -ServiceBoundariesOnly runs its native
token/pipe and pure ownership/revision/enrollment/lifecycle checks; full runs also
include it. CallerIdentity is trusted token-derived input and must never be read
from UI JSON. User isolation is not active in the legacy UI until the service
cutover phases are implemented. scripts/qualify-service.ps1 records read-only
capability/provenance reports and leaves real multi-account/logged-off/SCM/task
qualification pending under plan 49. Do not install services/tasks or create
accounts on the development host to make a qualification report green.

BackUp.Domain/domain/ holds headless configuration values and JSON/validation;
ui/model_adapters.cpp holds legacy facade editing/images/list presentation and
ui/entry_state.h holds list observers. Legacy execution facades project fields
through the domain codec while phases 3/7 extract execution and the UI client.
Preserve legacy field absence/defaults and order. Owner-bearing definitions use
an explicit OwnedSchedule envelope: never infer owner/IDs during legacy load.
Import requires caller-supplied unique IDs and disables execution pending later
migration/enrollment review. tests/domain/main.cpp runs without MFC/Core/resources;
scripts/test-domain.ps1 builds it independently, -DomainOnly runs it via test.ps1.
Desktop compatibility/observer tests run with -SchedulingOnly. Plan 49 remains
pending; phase 2 engineering does not qualify or activate multi-user service use.

BackUp.Engine compiles shared native file/traversal/Sync/archive/progress code
without MFC/Core/resources. Engine Job and desktop jobs share RunChain. Pass
explicit cancellation, selection/transfer and Runtime adapters; keep Runtime
alive until its jobs join. Headless jobs admit four workers and share the native
file-action lease. Rejected admission retains its snapshot for retry; destruction
cancels/joins without holding a lifecycle lock across backend completion. Backends
must cooperate with cancellation and must not join/destroy their own running job.
WindowsRuntime requires ordinary absolute resolved folders, an absolute archive
DLL path and an explicit external action backend. Native file actions must never
display modal errors. Preserve
archive error evidence across compressor threads and cleanup, not just thread TLS.
Legacy desktop field/session adapters live in ui/native_*. Workers queue values;
UI/coordinator drains format logs and report bounded-queue overflow. Keep native
copy logging preferences, per-destination summary counts/sizes and UI
observer/thread ownership through future cutover.
scripts/test-engine.ps1 independently builds/runs the headless engine matrix;
-EngineOnly runs it through test.ps1 and full runs include it. Fixtures are under
build/tests; tests/engine/fixture_adapter.h only constructs compatibility inputs
for the ported native matrix and executes the production engine. Update both
headless and desktop safety expectations when changing shared native policy.
Plan 49 VM qualification remains pending; real service/enrollment/IPC/session and
installer/cutover behavior belongs to later phases and is not activated here.

BackUp.Coordinator/service/coordinator* owns the new headless scheduling loop;
the legacy desktop scheduler remains active until explicit cutover. Coordinator
methods run on one owning thread; DeviceProvider::Post is the bounded callback
entry point. Hosts supply verified identity/enrollment, owner workers and native
notification registration. Prepare must have no effects; Recover must reattach
without replay and positively establish termination before returning no worker.
Unknown surviving-worker identity/liveness fails startup closed. Worker Join is
idempotent and proves actual termination; cancellation alone never frees a slot.
All owner workers must use MakeEngineWorker's cross-process lease adapter (or its
equivalent authenticated worker protocol) with the same protected lease file.
No broker-identity user-action executor is installed by this library.

The protected store layout is coordinator.lock/file-actions.lease beside
state/coordinator.json. Keep publication in its separate child directory: native
lease guards on the common root must not block state commits during file work.
The versioned envelope atomically contains accepted snapshots, activation,
one-shot removal, pending retry and terminal outcomes. Respect 16 MiB/32-level,
1024-schedule/pending and 4096-job bounds. Uncertain publication suspends admission;
recovery joins surviving workers and marks uncertain intents interrupted without
automatic replay. Configuration edits cannot replace runtime progress; merge by
stable action ID and preserve options. One active job per schedule, four globally.
scripts/test-coordinator.ps1 independently builds/runs the 11 coordinator groups;
-CoordinatorOnly selects them through test.ps1; default full runs include them.
Child-process crash, cancellation, lease stress and survivor fixtures use current
tokens/synthetic owners under build/tests. They do not qualify account ACLs,
SCM/logoff/native notification transport or actual owner-worker enrollment.

BackUp.Ipc/service/ipc_* provides phase 5 authenticated local pipes and dispatch.
The production desktop is a service client from plan 55. Start/Stop/Poll and IpcDispatcher run
on the coordinator thread; pipe workers only authenticate and enqueue values.
Stop pipe workers before releasing dispatcher/coordinator. Authenticate every
frame, revert before dispatch, and verify/pin the SCM server process before any
client request bytes. Process-HANDLE trust is only for an already verified host;
never derive trust from a caller-supplied PID or pipe name. Bound overlapped I/O,
queue/connection counts and deadlines; cancel/drain before destroying buffers.

Version 1 IPC is strict UTF-8 length-framed JSON. Preserve exact request IDs,
epochs and bodies for ambiguous mutation retries. Coordinator schema 2 atomically
publishes mutation receipts/audit with effects and reads schema 1. Receipt capacity
rotates the durable epoch without applying the incoming command; expired requests
require reconciliation, never automatic reissuance. Bind every cached response,
page and subscription to authenticated actor/access mode and owner scope. Keep
owner-local journal sequences, count/log/export isolation and stable snapshot
pages. See docs/authorized-ipc.md for commands, limits and reconnect behavior.
scripts/test-ipc.ps1 independently builds/runs tests/ipc/main.cpp; -IpcOnly selects
it via test.ps1 and full runs include it. Current-token pipes/children and
synthetic owners do not qualify installed SCM or distinct-account behavior.
Keep plan 49 pending; no service/task/account installation or cutover in tests.

BackUp.ServiceRuntime and BackUp.Service/BackUp.Worker/BackUp.Session implement
phase 6 runtime composition, without installation/cutover. See docs/service-host.md
for protected service.json/task provisioning, service SID and account assumptions.
The broker must have its enabled/restricted service SID and never execute owner
file/process actions. Validate existing state/control ACLs and protected physical
images, least-privilege task principal/settings and fixed capability-only args.
Owner/profile/HKCU/environment/UNC/EFS work belongs inside the authenticated worker.
Never fall back to the broker, LocalSystem, S4U credentials or an arbitrary path.
Keep the lease read-only to owners; exclusive native locks use a read handle.

Private owner/session IPC pins the process, primary token, session and image and
binds a random 256-bit per-job ticket. Reauthenticate each exchange, refuse late
cancelled fetches and completed-capability effects, and check cancellation before
runtime/engine start. Private clients can drain STOP_PENDING only with the same
verified nonzero SCM PID; public clients require RUNNING. Keep private dispatch
alive during coordinator Join, then close it before releasing its broker. SCM
handlers only signal; pending progress must continue during recovery/join/flush.
Never report STOPPED for an unverified/failed drain: native hosting treats it as
an unclean crash with durable uncertain intents, not a successful graceful stop.

Owner session agents handle only bounded message/sound requests for one active
matching session. Cancel/deadline/offline must fail explicitly, with no fanout,
service desktop, elevation or privileged launch fallback. Process actions are
absolute owner .exe calls, wait/check exit, and contain child lifetime in a job.
Broker power is disabled by default; grants bind owner/schedule/revision/action ID
and exact definition digest. Schema 3 reads 1/2 and atomically spends per-job power
intents before native invocation. Recheck deadline, worker lifetime and stop after
commit; uncertain/replayed power never runs again automatically.

Readiness queries use owner-scoped cached metadata, not UI-triggered task lookups.
Terminal results/progress are checked before publication; phase 7 adds bounded per-file UI feeds. scripts/test-host.ps1 independently builds/runs eleven host groups;
-HostOnly selects them via test.ps1 and full runs include them. Keep task/process/
power/audio/modal backends mocked. Native file fixtures/crash children remain in
build/tests. Actual SCM/task/account/credential/profile/WTS/provider/archive-DLL
qualification stays pending in plan 49; never install anything on this host to
make those gates pass.

BackUp.exe starts with CoreObject::SetClientOnly before startup. Client mode loads
UI preferences/catalogs only, preserves legacy schedules/messages JSON, does not
enable shutdown privilege and refuses local job admission. Do not add a scheduler
fallback on disconnect. client/service_client (built in BackUp.Ipc) owns bounded
authenticated exchanges on one cancellable thread; ui/service_view uses immutable
DTOs and zero list item data, never Entry observer pointers. Identity/access changes
discard all owner filters, pending commands and drafts. Modal editors must own
independent copies across timer-driven identity changes. Failed/conflicting saves
retain drafts; only checked service acceptance releases them. Ambiguous mutations
keep the exact request ID/body/epoch for explicit retry, never automatic reissuance.
Release completed captured snapshots using their actor/command/filter-bound cursors
so recurring refresh does not exhaust the capture budget. Live worker reports are
bounded, verified, owner-authorized presentation values; they never authorize work
or advance persisted backup progress. tests/service_client_tests.cpp uses hidden
dialogs/fake service; -ClientOnly / --client selects it. Full IPC tests also cover
real-dispatcher client replay/snapshot/isolation; task/SCM/account qualification
remains pending in plan 49. See docs/service-client.md.

BackUp.Migrate.exe performs explicit owner-bound import/export; see docs/migration.md.
IPC imports contain ownership-free legacy definitions, never broker-side source
paths. Validate all input before one atomic import/receipt commit and keep imports
disabled for enrollment/review. Preserve original JSON bytes in private no-follow,
hash-bound bundles before submission. Pin each bundle through writes/submission;
refuse foreign readers and linked files. Resume only the saved actor/elevation and
exact request envelope. Offline staging requires an elevated actor, a protected
machine root, the shared execution-owner gate and an inactive store with no queued
or uncertain accepted work. Stable deployment IDs reconcile committed staging;
never generate a new import after an uncertain outcome. Uninstall/rollback must
retain these snapshots and backup payloads. No service/task/account changes belong
in development-host tests. Native migration fixtures use disposable roots.

Phase 8 deployment lives in deployment/; scripts/package.ps1 produces a bounded,
hash/version-bound release bundle. Installer defaults to a read-only plan; live
operations require explicit elevated -Apply -DisposableVm until plans 49/57 qualify
release. Fixed protected roots, serialized deployment and the shared execution gate
precede replacement; service startup requires an active compatible marker. Keep
the gate through coordinator/worker destruction. Never combine RecoverPending with
imports: reconcile the original migration ID first. Rollback/uninstall export latest
owners and remain stopped; do not restore/replay accepted jobs or delete backup,
user configuration or journal data. Credentials go only to Task Scheduler in memory,
never logs/JSON/arguments. Keep native machine hooks out of development-host tests;
scripts/test-deployment.ps1 injects them and uses disposable file fixtures. See
docs/deployment.md for real qualification limits and unmanaged legacy preconditions.
Keep writable runtime state separate from administrator-only installer journals and
read-only activation/enrollment policy. The service must not replace privileged
metadata through parent delete-child/ownership/DACL rights or poison tools that
an elevated rollback can execute. Explicitly assign installer file ownership/ACLs
at creation; do not rely on a token's default owner or request audit/SACL privilege.

Phase 9 local evidence uses scripts/qualify-release.ps1 and scripts/release/.
Required steps cannot be skipped; every script starts inside a bounded Windows
job, and surviving children fail the step after a one-second normal-exit drain.
Preserve native exits, hashes, repository-input drift checks and measurement cache
limits. Local passes never qualify real accounts/providers/SCM/tasks, archive ABI
or a matched performance baseline. scripts/test-release-qualification.ps1 covers
evidence rejection and actual disposable process-tree termination; full tests run
it automatically. Plans 49/57/62 remain pending until real evidence is reviewed.
