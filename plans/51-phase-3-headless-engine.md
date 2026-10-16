# Plan 51: phase 3 headless engine

Status: completed (engineering); plan 49 VM qualification remains pending.

Parent: plan 47. Dependencies: plan 50.

The user explicitly authorized phase 3 while plan 49 remains pending a disposable
VM. No installation, live migration or service/account qualification is included.

## Scope

Extract job execution and native file/archive adapters behind explicit log/progress/cancellation/runtime interfaces. Remove modal errors, UI localization and global Core from worker paths. Preserve native guard, staging, source safety, fidelity and cancellation policies.

## Implementation

- BackUp.Engine compiles the existing guarded file operations, item traversal,
  copy/delete/archive entry points, Sync algorithm, AdvancedFilter progress and
  bundled archive SDK once as a Windows static library without MFC/Core/resources.
  Native path storage uses std::wstring. The desktop and headless runner link the
  same implementation; native delete failures no longer construct modal errors.
- Cancellation, folder/filter selection, transfer options/statistics/checkpoints,
  reporting and Windows runtime effects have explicit interfaces. Job snapshots
  own copied domain values and progress, bind live completion weakly, and capture
  current progress when supplied rather than stale persisted counters. Four
  execution workers and the single cancellable file-action lease remain bounded.
- The shared RunChain implements cancellation/first-failure ordering for both
  desktop jobs and the new headless Job. Headless workers initialize COM, preserve
  structured stage/error/path results, cancel/join on destruction, retain rejected
  snapshots for retry and never retain lifecycle locks while joining a backend.
  Runtime objects must outlive jobs; external backends must honor cancellation and
  bounded waits. A backend cannot destroy/join its own executing job.
- WindowsRuntime resolves plain/dynamic/environment/HKCU-registry/device folders,
  preserves legacy option defaults and filename sanitization, rejects malformed
  date formats and escaping device suffixes, and requires an absolute archive DLL
  path. Resolved file paths must be ordinary absolute paths so an owner job cannot
  accidentally use the broker's working directory. Process/power/sound/message
  effects require a host-supplied backend; there
  is no implicit service-privileged or interactive implementation.
- Legacy desktop projection and interactive backend seams live in ui/native_*.
  Workers queue owning report values. UI/coordinator drains localize and append
  messages, retain per-file logging preferences and bound the queue at 4096 records
  with overflow evidence. Copy/archive/delete summaries retain their localized
  counts and sizes even when per-file logging is disabled; multi-destination
  tests assert independent totals for each destination. Core lifetime continues
  to cover joined legacy workers.
  Existing MFC/session compatibility backends remain UI adapters until phases 6/7;
  the headless engine does not link or call them. This phase does not activate a
  service or change owner visibility in the UI.
- Archive errors are retained independently of compressor thread TLS and published
  to the calling thread after stream completion; stage, native code and path
  survive close/cleanup/reporting. Publication ownership and all no-follow guards,
  cleanup, resource budgets and unsupported-only API fallbacks remain unchanged.
- A ported independent native matrix covers 22 groups without a Core or resources;
  six new job/runtime groups cover all nine actions, snapshots, failure chains,
  reporting faults, cancellation, weak/live progress, four-worker retry/lifetime
  and Windows provider policy. Locked-target tests assert retained native path,
  attributes and errors in completion results/reports; relative source/target
  resolution fails before writes. Desktop bridge tests cover deferred presentation,
  severities, optional file logs and bounded overflow. Power mocks also cover
  cancellation before and after preparation.
- An isolated fixture exposed a legacy test relying on stale partial-target bytes.
  Both versions now assert that a rejected destination preflight creates no other
  target, and the desktop fixture uses an exclusive test directory.

## Validation

- `scripts/test.ps1 -Configuration Debug` and `-Configuration Release` passed
  with v143/x64. Logs: build/p51-final-debug.log and build/p51-final-release.log.
  Both validate the application PE baseline and run all headless/domain/contract,
  qualification-harness and desktop regression groups. Desktop groups include
  68 action, 216 event, 59 schedule/job, 296 folder/filter, 51 service, 57 editor
  and 31 application scenarios, plus the native/persistence/ownership matrix.
- `scripts/test-engine.ps1 -Configuration Release` independently built the
  engine test project and passed all 28 groups: 3398 native-safety checks and
  at least 450 job/runtime checks (a worker's COM assertion is conditional on
  whether cancellation precedes entry). Log: build/p51-independent-engine.log.
  Debug also built/ran independently during implementation.
- `scripts/format.ps1 -Check` passed for all 309 tracked C/C++ files; module
  stdafx bootstraps remain first. Log: build/p51-format-check.log. Project XML
  and changed PowerShell syntax parsed successfully. Debug engine executable
  imports were inspected: no MFC/ATL dependency (p51-engine-dependencies.log).
- Native file fixtures exercised hardlinks, junctions, streams, mapped readers,
  error injection and bounded resource/cancellation behavior on this development
  host. Symbolic-link cases needing unavailable privilege were explicitly skipped
  (Win32 1314). Archive tests use compressor/writer mocks and missing-library
  cases; they do not qualify a real x64 archive DLL or other providers.
- Plan 49 is unchanged and pending. No accounts, services or credentialed tasks
  were installed; no live migration/cutover or owner-scoped UI/IPC was activated.
  The parent architecture plan remains in progress through phases 4-9.

Completion commit: `extract headless engine and native runtime adapters`.

Windows CRT format validation reference:
[strftime/wcsftime formats and invalid-parameter behavior](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/strftime-wcsftime-strftime-l-wcsftime-l?view=msvc-170).

## Regression and validation gates

All native file safety and archive mock groups in a headless runner; first failure stops chain; structured native diagnostics; live progress and shutdown ownership; Debug/Release and format.

Use disposable fixtures only. Keep native account/provider qualification distinct
from synthetic or current-token tests. Record exact commands, logs and limitations.
Stage only this plan's intended files, run formatting and staged diff checks, and
make a lowercase completion commit. Never mark a parent phase complete while its
required qualification evidence remains pending.
