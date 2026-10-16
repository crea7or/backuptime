# Application feature coverage inventory

Plan 47 service groundwork is tested separately by tests/service/main.cpp and the
headless BackUp.Contracts/BackUp.ServiceFoundation projects. Coverage includes
ownership/revisions/strict identity metadata, enrollment/lifecycle policies and
native current/restricted tokens, pipe ACLs/authentication/impersonation. The
qualification harness tests report provenance and rejects missing VM evidence.
These foundations are not wired into the legacy UI yet; real multi-account and
logged-off service/task qualification is pending in plan 49.

Plan 50 adds tests/domain/main.cpp and the standalone BackUp.Domain target.
An independent JSON fixture covers all factory kinds, legacy keys/absence/order,
deep copies, atomic model/collection mutation, UTF-8 and numeric/calendar limits,
invalid recursive hierarchies and Sync cardinality. Owner-bearing envelopes test
explicit disabled legacy import, unique stable action IDs, immutable ownership,
revision conflicts and elevated-administrator updates retaining the execution
owner. tests/domain_adapter_tests.cpp runs in the scheduling suite and checks
desktop/domain interoperability, legacy fidelity defaults, progress/options and
UI observer copy/assignment. Full runs include the headless suite; -DomainOnly or
scripts/test-domain.ps1 runs it independently. This does not qualify service
installation, multi-user UI isolation, real enrollment or VM-only behavior.

Plan 51 adds the standalone BackUp.Engine/engine_tests targets. The 22-group native
matrix in tests/engine/native_safety_tests.cpp exercises the production shared
file operations, traversal, Copy/Sync/Delete/archive code with std/Win32 fixture
builders and no MFC/Core/resources. It includes hardlinks/reparse guards, native
API flags/fallbacks, mapped readers, post-commit ownership, cancellation, streams,
budgets, fidelity, stale manifests and compressor-thread error transfer. The six
groups in tests/engine/job_tests.cpp cover all factory actions through explicit
runtime backends, deep snapshots, first failure, diagnostics/reporting exceptions,
four-worker admission/retry, cancellation/destructor joins, live/weak progress and
folder/DLL/name provider policy, relative path rejection and per-destination
summary totals. Desktop scheduling tests drain queued reports at
the UI presentation boundary; service tests verify deferred append, severity,
per-file preference, localized summaries/counts/sizes and overflow. Power backends
remain mocked, including
cancellation before/after preparation. -EngineOnly / scripts/test-engine.ps1 runs
the headless suite; default full runs include it before desktop regressions.
The actual x64 archive DLL, provider/privilege/account matrix and plan 49 VM/service
qualification remain separate. Existing UI and persistence assertions from mixed
native/desktop groups remain in their desktop suites.

This is a source/help/resource audit, not a measured line-coverage percentage.

Plan 52 adds tests/coordinator/main.cpp and the standalone BackUp.Coordinator
library. Eleven groups cover fixed UTC calendar/device matching, first-match
device routing, cached removal labels and callback/queue ownership; strict bounded
JSON and no-follow control/state files; write/flush/close/short-write failures;
owner/admin visibility, revisions and immutable job snapshots; global admission,
durable cancel and pending retry/one-shot transitions; launch/outcome/shutdown
faults; production engine lease/progress with edits/reordering; full-backlog
drain and terminal history eviction; real child-process death before/after publication; cross-process contention,
cancelled waiting, owner termination and four-process lease stress; surviving
worker reconciliation and unknown-liveness startup rejection. A native staging
callback verifies the production worker holds the lease, while a concurrent
configuration commit proves the publication directory stays writable. Corrupt
state and native diagnostics retain their original evidence. Full runs include
these groups; -CoordinatorOnly / scripts/test-coordinator.ps1 runs them separately.
Synthetic SIDs and same-token children do not qualify actual multi-account ACLs,
SCM/logoff/enrollment/provider behavior. Plan 49 stays pending.

Plan 53 adds BackUp.Ipc and tests/ipc/main.cpp with nine focused groups. They cover
strict framed JSON/UTF-8/duplicate/depth/node limits; every command's schema and
owner/admin access; revisions and server-owned action identities; stable pages,
Unicode chunked exports, cursor authority/expiry and quotas; owner-local
subscriptions, lost polls, retention gaps and restart; durable create/update/run/
cancel/delete retries across restart and publication faults; receipt validation
and epoch capacity; native current-token pipes, per-request authentication,
mandatory pinned/SCM trust, wrong-process rejection, fragmentation/oversize,
slow readers, queued/connected cancellation, bounded backpressure and shutdown;
actual child death after commit before reply. Enrollment callbacks cannot reenter
mutations. scripts/test-ipc.ps1 / -IpcOnly run it independently and full runs include
it. JSON comparisons serialize values to avoid the vendor equality operator's
integer-to-double mutation. Current-token pipes and synthetic owners are not
real account/installed service/SCM/logoff qualification; plan 49 remains pending.

Plan 54 adds BackUp.ServiceRuntime and three standalone component executables.
Eleven groups in tests/host/main.cpp cover strict task/config/ACL/token policy;
query-only authentication with a retained access-denied sentinel test; random
capabilities and pinned owner/PID/image delegation; snapshot/result substitution
and late cancellation; per-owner/session routing, stable delivery, offline/cancel;
exact power grants, durable spend, storage failures, deadline/peer checks and
actual child death before the mocked effect; legacy job versions; production
leased Sync and profile-failure isolation; coordinated stop during staged Sync,
pause and owner prompt; cached readiness/page/admin isolation; mocked process/UI
backends; SCM progress, stop-during-start and failed reject/drain behavior; native
current-token pinned pipe peers. Default full runs include it; -HostOnly /
scripts/test-host.ps1 select it independently. All three component images must
remain x64/Windows 10 and independent of MFC/ATL. Task launch/quiesce, process,
power/audio/modal effects stay mocked; all data is disposable. Real installed
SCM, restricted-SID/account/task/credential/logoff/profile/EFS/UNC/WTS/provider/
archive-DLL qualification remains pending in plan 49. This does not activate UI
cutover or qualify a production installation.

Assertions cover application decisions; external effects remain separate runtime
qualification. Active feature groups and executable evidence:

| Feature | Tests / work |
| --- | --- |
| Nine actions and failure chain | action_tests.cpp; regression.cpp TestActionFailureChain |
| Time/device events; passive system placeholder | event_tests.cpp |
| Schedule/job models, editing, admission, cancellation/lifetime | scheduling_tests.cpp |
| Normal/dynamic/custom folders and filters | folder_tests.cpp; TestCustomPaths, TestFullBackupIntervals |
| Guarded traversal/copy/Sync/delete, identity/cancellation/limits | regression.cpp TestSafeTraversal through TestSyncPruningSafety and native API groups |
| Archive adapter/output safety | TestArchiveIsolation, TestAtomicArchivePublication, TestCommittedPublication |
| JSON persistence and failed-load recovery | TestPersistence, TestOwnedPersistence, TestCommittedPublication |
| Updater workers, HTTP memory/disk transfer, update prompt | TestUpdaterAndHttp, TestStreams; application_tests.cpp TestUpdateAndAbout; external server/install not qualified |
| UTF-16 rich text and memory streams | TestStreams, TestUiAndActions |
| Language lookup/index/parser/presentation | TestLanguage; service_tests.cpp TestLanguagePresentation |
| System/interface/window settings and autorun decisions | service_tests.cpp TestSettings |
| Messages/icons/list synchronization and window observers | service_tests.cpp TestMessages |
| Shared conversion/path/time/size/file utilities | TestWindowsUtilities; service_tests.cpp TestUtilities |
| Action/event/folder/filter/settings/schedule editors, add-entry/message UI | editor_tests.cpp; existing hidden time/Sync/schedule cases in TestUiAndActions/TestSyncOptionsAndEditing |
| Startup/catalog/runtime folders and process-instance ownership | application_tests.cpp TestStartup; regression.cpp TestCoreShutdown |
| Main-window tabs, selection, run/run-all, timer/device dispatch, shutdown | application_tests.cpp TestMainWindow |
| Tray working/idle/restart/removal, minimize/show commands, About | TestMainWindow / TestUpdateAndAbout through host boundaries |
| Help routes and packaged source topics | scripts/check-resources.ps1; scripts/test-resources.ps1 positive/negative checker fixtures; TestMainWindow help routing |
| Browser/native pickers, actual power/audio/process execution, visible startup/OS registration | application decisions covered above and in action/editor suites; actual OS interaction needs manual qualification |

Unbuilt CEMailSlot/CEFilesList and commented FTP/send-message/import/export stubs
are not active app features. Third-party MFC/button/7-Zip internals are covered at
application boundaries, not exhaustively unit tested as vendor implementations.

Plans 35-41 established tests for these feature groups. Plans 42-46 review their
fixture isolation, expected values, rejection paths and remaining behavioral gaps.
Scenario counts describe test cases, not statement/branch coverage. Window painting/layout,
COM/rich-edit bootstrap on other Windows versions, physical device registration,
Explorer/browser/help execution, real network/update installation, the native
archive DLL and other filesystem providers still require runtime qualification.
The hidden main-window fixture binds real controls but substitutes host startup
(tray/device registration, initial visibility) to keep test runs noninteractive.

Editor rejection is injected after production field exchange; it verifies failed
UpdateData handling. Native log-limit and backup-interval DDV failures capture
expected prompts through the test CWinApp instead of opening message boxes; other
DDV warning/picker branches remain unqualified. Exact option/payload and localized menu,
combo and tooltip assertions supplement the original scalar acceptance tests.
Disk download tests use patterned short chunks and failures after partial input;
partial updater files may remain after failure, while cancellation before opening
preserves existing output. Native disk-full/flush faults are not injected here.

The help checker scans literal routes in top-level C++ files and checks bilingual
topic existence/project membership. It does not compile CHMs, render HTML, resolve
redirect targets or discover dynamically constructed URLs.

Nested Copy/Archive/Delete Edit entry points are tested with injected editors that
mutate folders and filters before cancel, failed creation, exception and OK. They
publish only accepted deep drafts. Copy/Archive tests retain concurrent and later
worker progress; existing Sync/schedule cases cover their own editor boundaries.
Direct folder copies reset list observers, assignment preserves live observers,
and uncalculated folder/Delete statistics begin at zero.

## Phase 7 service client

The semantic style migration retains the existing feature suites as declaration,
serialization and editor regressions. Additional rich-edit cases cover owned text,
null output and stale-output clearing. Static assertions protect window-placement
and packed flag layouts. Script fixtures reject raw UI/localization IDs and check
the named catalog against both bilingual resource configurations.

- `tests/service_client_tests.cpp` (`-ClientOnly` / `--client`): hidden dialog
  schedules/jobs/history, administrator owner columns/filter, own-only views,
  Unicode revision-checked drafts/action origins, failed/conflicting saves, editor
  cancel, explicit discard, lost-reply replay, live job presentation, disconnect,
  identity downgrade, closing/reopening during accepted work, modal identity
  invalidation, explicit copy/run-all/cancel/delete, ambiguous and unread run-all
  ordering, resized columns, validated owner names and Russian Unicode. Fake service
  only; production-window settings/tray/update hooks are isolated.
- `tests/ipc/main.cpp`: actual dispatcher/store client snapshots, repeated snapshot
  release, foreign data rejection, exact ambiguous mutation replay, revision
  conflict, identity/access/filter changes, response mismatch, expiry and cancellable
  background I/O. No installed service; synthetic owners and disposable fixtures.
- `tests/host/main.cpp`: pinned worker live reporting, invalid action index and
  same-owner substitute rejection, validated task display-name publication and stale
  name removal after validation failure. No task installation or native action effects.
- `tests/application_tests.cpp`: service-client startup preserves even unreadable
  legacy JSON, saves only preferences, retains editor catalog and skips shutdown
  privilege adjustment. Native account/SCM/session/provider qualification pending.

## Phase 8 migration

- IPC: every action in the independent legacy fixture, full-collection rejection,
  authority-field rejection, own/admin/confirmed-owner isolation, payload/filter/
  action/collection order, disabled imports and manual/trigger refusal, event
  progress, exact replay/restart, write/flush faults and owner-only exports.
- Migration client: immutable request manifests, changed actor/elevation/digest/
  payload/review rejection, informational original paths, oversized online input,
  separate bounded-document/frame limits, checked replies and foreign export rows.
- Host: private ACLs and rejection of foreign readers before writes, pinned bundle
  lifetime, immutable flushed snapshots, hard-link rejection, cross-process native
  execution-owner exclusion, two-owner atomic offline staging, retained original
  bytes/attributes/payloads, precommit and committed-publication faults, same-ID
  replay/mismatch and active/queued/accepted-work refusal.
- CLI: help and seven exact pre-effect argument rejection cases. No service/task/
  account installation or credential registration runs on the development host.
  Actual account/provider/SCM qualification stays pending in plans 49/57.

- Deployment workflow: install/upgrade/enroll/rollback/uninstall ordering, failure
  at each hook, pending/activation and lease lifetime, export-before-removal,
  stopped rollback, clean-install choice and original-ID recovery requirement.
- Task setup: fixed principal/action/arguments, least privilege, explicit password/
  interactive logon, no triggers/conditions/deadline; COM property assignment uses
  fake objects. Unsafe task descriptors are rejected without registration.
- Native disposable deployment I/O: immutable snapshots, flushed atomic replace,
  bounds, exclusive gates, pinned directories, hard-link/junction refusal and
  unchanged source bytes. Installer defaults to dry run and requires the VM gate.
- Package: complete five-component resource versions, hash/protocol/build/path/
  duplicate/x86 rejection including historical archive DLL; native backend private
  helpers resolve correctly. Host marker tests reject pending/rolled-back/removed,
  malformed and incompatible states. Client mismatch clears rows/refuses mutation.
- Actual SCM/task/account enrollment, credential storage, crash/power-loss and
  Windows provider rights remain unqualified (49/57). No such operations run here.
- Recovery selection: only protected journal digests authorize retained packages;
  unmatched hashes never authorize execution, and unsafe ACL/access-denied reads
  stop selection. Candidate staging precedes replacement; repeated cutover recovery
  retains a complete tool before publishing the next pending ID.
- Installer ACLs: service-writable runtime files are distinct from read-only policy/
  code and administrator-only rollback data; root service rights exclude delete-child,
  ownership and DACL takeover. Explicit owner/DACL construction and native policy/
  lock creation/replacement avoid SACL privileges and preserve intended file access.
- Host namespace pins deny directory moves while allowing checked child-state
  publication; native failures survive handle cleanup instead of becoming a generic
  revision error. Workspace ancestor writers are synthetic fixture policy only.

## Phase 9 local qualification

- `scripts/test-release-qualification.ps1`: artifact mutation, missing/extra fields,
  lengths, hashes, path traversal, hard links and junctions; exact step catalog,
  native exits/typed outcomes, source drift and dirty-candidate gating; file scenario
  completeness, independently required crash exits, all sixteen benchmark rows and
  resource bounds; read-only probe identity/binary provenance and pending gates.
- Native Windows job regressions verify exit-code preservation, repeated short-lived
  process drain, timeout of a real grandchild and rejection/termination of a child
  surviving successful root exit. Literal named parameters/switches, paths with
  quotes, output hashes and refusal to overwrite evidence are exercised.
- `scripts/qualify-release.ps1`: serial full Debug/Release/format, stress/benchmark/
  crash, read-only probes and archive-excluded package evidence. Every local pass
  remains unqualified for real accounts, installed SCM/tasks, providers, actual x64
  archive ABI and a reviewed performance baseline. No live machine installation.
