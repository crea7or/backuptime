# Plan 55: phase 7 MFC service client

Status: engineering complete; plan 49 VM qualification remains pending.

Parent: plan 47. Dependencies: plan 54.

## Scope

Replace UI-local scheduling/execution with service DTOs/client calls. Keep local editor drafts until revision-checked acceptance. Add administrator Owner column/filter across schedule/job/history views; ordinary users receive only their own data. UI closing/restarting must not stop work or launch a local fallback scheduler.

## Completed engineering

- Replaced production BackUp.exe local scheduling with the service-only startup
  path. It loads UI preferences/editor catalogs, preserves legacy schedules and
  messages JSON, skips shutdown privilege, ignores device triggers and refuses
  local job admission. UI startup registration now targets HKCU independently of
  service startup; no legacy machine registration is removed automatically.
- Added a single owned cancellable IPC thread and strict, bounded snapshot model.
  Failed captures clear every list; identity/access changes discard drafts, owner
  filters and pending requests. Completed snapshots are released with their bound
  cursors so repeated refresh does not exhaust the service capture budget.
- Added schedules/jobs/history DTO views, administrator Owner columns and one
  service-side owner filter across them. Owner display uses validated cached task
  principal names plus immutable SID, with SID fallback and no UI-triggered lookup.
- Reused existing model editors on independent local drafts, carrying revision and
  action origins through accepted updates. Conflicts require explicit rebase and
  review; failed saves and cancelled reopened editors retain the prior draft.
  Modal editors/questions survive identity changes without using stale storage or
  sending commands from the previous access context.
- Retained copy/run-all/run/delete and added selected-job cancellation. Run-all
  queues one explicit command per visible active schedule and stops on failed or
  uncertain acceptance. Prior unread completions cannot consume batch entries.
  Lost replies retain exact ID/body/epoch for explicit replay; expired requests
  are never reissued automatically. Closing the UI joins only client I/O.
- Added bounded authenticated owner-worker report heartbeats and authorized live
  job presentation. Reports never authorize effects or advance durable backup
  progress. Terminal diagnostics and owner history remain coordinator-owned.
- Updated bilingual resources/help, architecture/host/client documentation and
  coverage. Desktop/regression builds now explicitly use C++17, matching headless
  components. No service/task/account installation or legacy-data migration ran.

## Validation

- Final `scripts/test.ps1 -Configuration Debug` and `-Configuration Release`
  passed all v143/x64 builds and regression groups. Logs:
  build/p55-final-debug.log and build/p55-final-release.log. Both passed 141 hidden
  client checks, 640 IPC checks across ten groups, 413 host checks across eleven
  groups, 224 service-boundary checks and 33 application scenarios. Coordinator
  runs passed 837 checks in each configuration across eleven groups; existing domain,
  engine, action/event/schedule/job/folder/filter/editor/file regressions passed.
  Focused `scripts/test.ps1 -Configuration Debug -ClientOnly` runs also passed
  during implementation; final full runs include the expanded suite.
- Hidden tests cover own/admin views and validated owner names, all-view owner
  filtering, Unicode and resized columns, retained/accepted/cancelled drafts,
  revision conflicts/rebase, exact save replay, identity changes during modal
  editing/confirmation, disconnect/reconnect, copy/run-all/cancel/delete, stopping
  a batch on uncertain acceptance, unread completion ordering, production client
  startup/admission and UI exit/reopen without affecting service work. Real
  dispatcher tests cover snapshot release/isolation/bounds, exact run replay,
  conflicts, identity/access changes, response IDs, expiry and cancellation.
- `scripts/format.ps1 -Check` passed all 353 tracked C/C++ files
  (build/p55-format-check.log). PowerShell syntax/project XML, bilingual resource/
  help checks and staged whitespace checks passed. Build scripts verify the four
  app/component images are AMD64/PE32+/subsystem 10.00. Release desktop, service,
  worker, session and regression images have no dynamic MFC/ATL/MSVC CRT imports
  (build/p55-release-dependencies.log).
- Tests use isolated INI profiles, hidden dialogs, synthetic owners/mock tasks and
  service effects, current-token native pipes and disposable build/tests stores.
  An initial lifecycle fixture reached the legacy settings-save registration hook;
  host checks established a non-elevated token, denied HKLM Run write access and
  no BackUpTime machine autorun value. The final fixture isolates that save hook;
  startup scope is checked without writing real autorun keys. No service/task/
  account/credential installation, live migration or real backup/power action ran.
- Plan 49 is unchanged and pending. Positive installed-SCM client authentication,
  distinct-account/elevation/ACL/session transitions, credentials, boot/logoff,
  restricted service-SID access, network/EFS providers, native task/COM timing and
  the real x64 archive DLL remain separate VM/provider qualification gates.
  Existing privileged symlink fixtures remain unavailable on this host. The UI
  stays visibly offline until the service is explicitly provisioned; this phase
  does not import or activate legacy schedules. Plans 56-57 remain ahead.

Completion commit: `implement service ui client and owner views`.

## Regression and validation gates

Engineering decisions: production BackUp.exe starts as a service-only client,
without importing/writing legacy schedules or installing anything. Existing local
engine compatibility stays available to isolated regression fixtures; client-mode
job admission is disabled. IPC runs on a cancellable owned thread, publishes value
snapshots and never calls a dialog/Core from that thread. Failed refresh clears
rows; identity/access changes invalidate all drafts, cursors and pending commands.
Ambiguous mutations retain exact request ID/body/epoch for explicit retry only.
Owner filters apply at the service across schedules/jobs/history. Editors retain
drafts and action origins until revision-checked acceptance; conflicts require
explicit reconciliation. Add bounded owner-worker live reporting and explicit
snapshot release so repeated refresh cannot exhaust the server snapshot budget.

No service/task/account installation, live migration or deployment qualification is
part of this phase. Plan 49 remains unchanged and pending.

Hidden dialogs with fake service; own-only and administrator views; offline/conflicting/failed saves; reconnect snapshot; no stale owner caches; closing/reopening UI during work; bilingual resources/help.

Use disposable fixtures only. Keep native account/provider qualification distinct
from synthetic or current-token tests. Record exact commands, logs and limitations.
Stage only this plan's intended files, run formatting and staged diff checks, and
make a lowercase completion commit. Never mark a parent phase complete while its
required qualification evidence remains pending.
