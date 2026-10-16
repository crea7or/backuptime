# Plan 52: phase 4 durable scheduling coordinator

Status: completed (engineering); plan 49 VM qualification remains pending.

Parent: plan 47. Dependencies: plan 51.

## Scope

Implement authoritative schedule/event/admission state, immutable accepted jobs, atomic durable activation/one-shot transitions and interrupted-work policy. Own timer/device providers and global four-worker admission plus the cross-process cancellable file-action lease.

The user explicitly authorized phase 4 while plan 49 remains pending. Implement
the headless coordinator/library and executable harness; do not activate a second
scheduler, install services/tasks, enroll accounts or migrate the desktop store.

## Implementation decisions

- One coordinator event-loop thread serializes mutations. Callback threads only
  enqueue bounded device notifications. Inject clock, volume labels and a worker
  host; no broker-identity executor is supplied by default. Native notification
  registration and authenticated owner launch remain phase 6 adapters.
- One size/depth-bounded versioned envelope contains schedules, pending triggers,
  accepted immutable job snapshots, activation and terminal outcomes. Retain a
  verified exclusive store lock, use guarded staged writes/flush/checked close
  and publication, and fail closed on corrupt state or uncertain publication.
  Publish state/coordinator.json separately from the root lease/control files so
  live worker directory guards cannot block coordinator state publication.
- At most four accepted workers across owners, with one active job per schedule.
  Capacity/enrollment/prepare rejection retains a pending trigger for retry.
  A committed intent consumes activation/one-shot state before any worker starts;
  failure after that boundary is a recorded outcome, never an automatic replay.
  Recovery reattaches/cancels/joins surviving workers, then marks nonterminal
  intents interrupted before admitting new work. Unknown worker identity or
  liveness fails startup closed. Durable cancel precedes acknowledgement; slots
  remain owned until actual join and committed terminal state.
- File actions additionally take one exclusive byte-range lock on a retained,
  no-follow, single-link lease file in the host-protected store directory. All
  owner workers use the same file identity; cancellation only stops their wait.
  The owning worker releases its lease on unwind/actual process termination,
  never merely because the broker requested cancellation. Native guards remain.
- Timer matching retains UTC minute/weekday/calendar semantics and no missed-run
  catch-up. Observed matching triggers remain pending through capacity rejection;
  edits/deletion discard stale revision-bound pending triggers. Device removal
  uses cached labels and snapshots its drive context into the accepted job.
  Label preparation publishes a complete mask/cache only after all reads finish;
  reader exceptions and unacknowledged storage failures retain notification
  ownership. Bounded capture reports backpressure while durable work still drains.
- Worker results/progress are committed after join. Stable action IDs associate
  successful progress with surviving compatible actions; edits keep their options.
  Shutdown rejects admission, cancels/joins workers, then persists outcomes before
  reporting stopped. Cross-process tests use synthetic owners/current-token child
  processes and disposable fixtures; they do not satisfy plan 49 qualification.

## Implementation and regression evidence

- Added BackUp.Coordinator and the independent coordinator_tests project. The
  existing desktop remains the only active application scheduler. The library
  exposes explicit trusted WorkerHost/Recover, clock and device ingress seams;
  it supplies no implicit executor running user actions as a broker account.
- State is schema version 1, bounded to 16 MiB/32 JSON levels, 1024 schedules and
  pending triggers, and 4096 owner-bound jobs. Terminal history can be evicted at
  capacity; accepted intents cannot. Control/state files reject reparse points
  and multiple hard links. Short/zero writes, checked flush/close and committed
  observer failure retain the previous snapshot or explicit uncertain state.
- MakeEngineWorker takes the cross-process file lease before native file actions;
  standalone/legacy engine callers retain the existing process-local behavior.
  Engine results now include progress snapshots. Configuration edits preserve
  coordinator-owned activation/progress and action options through stable IDs.
  Normal users query only their own definitions/jobs; elevated administrator
  queries retain every original owner. IPC authentication and owner-process
  token/capability validation remain mandatory host work in plans 53/54.
- Eleven regression groups cover calendar/device boundaries and provider faults;
  strict codec/store safety and native diagnostics; owner/revision/admission
  behavior; rejected retry/atomic one-shot transitions; uncertain publication;
  launch/completion/shutdown faults; production engine copy/lease/progress with
  concurrent edits; full pending/history bounds and terminal eviction; actual
  child-process crashes before/after publication; cross-process cancellation,
  termination and four-process critical-section stress; surviving-worker and
  unknown-liveness recovery. Native process/power effects remain mocked.

## Validation

- `scripts/test.ps1 -Configuration Debug` and `-Configuration Release` passed the
  full v143/x64 application/headless/domain/contract/desktop suites. Logs:
  build/p52-final-debug.log and build/p52-final-release.log. Application PE checks
  retain AMD64/PE32+/subsystem 10.00. Plan 49's qualification harness still reports
  pending and rejects missing VM evidence.
- Final `scripts/test-coordinator.ps1 -Configuration Debug` and `-Configuration
  Release` independently built and passed all 11 groups (837 checks in each final
  run), including the final provider-exception and history-capacity additions.
  Logs: build/p52-standalone-debug.log and build/p52-standalone-release.log.
- `scripts/format.ps1 -Check` passed for all 322 tracked C/C++ files
  (build/p52-format-check.log). Changed PowerShell/project XML syntax parsed;
  the coordinator executable's imports contain no MFC/ATL dependency
  (build/p52-coordinator-dependencies.log). Staged whitespace checks pass.
- Fixtures stayed under build/tests, with synthetic owner SIDs and same-token
  child processes. No service/task/account installation, live import/cutover or
  ProgramData ACL change occurred. Plan 49 is unchanged and pending. Real owner
  enrollment, native notification transport, SCM/logoff, provider/power-loss and
  archive-DLL qualification remain distinct; process-crash tests do not prove
  those runtime gates. Existing privileged symlink cases remain skipped when the
  host reports Win32 1314. Orphan staging files after forced termination are
  preserved rather than treating unverified old files as owned cleanup targets.

Completion commit: `implement durable scheduling coordinator and worker leases`.

Native references: [LockFileEx lifetime and immediate contention](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-lockfileex),
[explicit buffered-data flushing](https://learn.microsoft.com/en-us/windows/win32/fileio/flushing-system-buffered-i-o-data-to-disk).

## Regression and validation gates

Fixed clock/device boundaries; rejected retry; crashes before/after intent publication; no silent replay of destructive chains; four-worker and cross-owner lease stress; cancellation and join.

Use disposable fixtures only. Keep native account/provider qualification distinct
from synthetic or current-token tests. Record exact commands, logs and limitations.
Stage only this plan's intended files, run formatting and staged diff checks, and
make a lowercase completion commit. Never mark a parent phase complete while its
required qualification evidence remains pending.
