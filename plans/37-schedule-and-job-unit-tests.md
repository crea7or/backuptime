# Plan 37: focused schedule and job tests

Status: complete.

Add a dedicated tests/scheduling_tests.cpp module, linked into the existing
regression executable and included in full runs. Expose --scheduling and
scripts/test.ps1 -SchedulingOnly, mutually exclusive with the other focused
suite switches. Preserve existing integration coverage and production behavior.

Schedule coverage: factory/default/list metadata, Unicode persistence, ordered
actions/events, independent deep copies and UI observer reset; malformed input
rejection through the transactional owning container; manual/inactive/no-match
execution; accepted, rejected and throwing submission with event rollback/retry;
one-shot removal/observer ordering; editor accept/cancel/exception and independent
drafts. Exercise live backup progress preservation during edits without copying
files or opening interactive dialogs.

Job coverage: default/active/cancellation state, independent action/name/event
snapshots and replacement, event-relative folder context for every file action,
completion binding versus detached schedule copies, success/failure/cancellation
chain ordering, and exception completion/reporting through the worker entry.
Exercise worker creation failure and admission limits through the existing
CreateWorker seam. Use event-gated harmless actions for real worker acceptance,
cancellation, reclamation/reuse and join-on-destruction, with bounded waits and
release-on-unwind cleanup. Never invoke native backup/delete/process/power/audio
actions, query devices, wait for clock boundaries or use sleep-based assertions.

Document the standalone runner and fixture boundaries. Validate focused and full
v143 x64 Debug/Release regressions, repository formatting, PowerShell/project
syntax and staged diff checks. Record results and qualification limits; commit
the completed plan with a lowercase message.

Implemented tests/scheduling_tests.cpp and its header using the existing
Schedule::SubmitJob/RunEditor and JobsContainer::CreateWorker seams. No production
behavior or persistence schema changed. The runner includes the module by default
and exposes --scheduling / -SchedulingOnly. README.md and AGENTS.md document the
entry point and controlled inputs.

The focused suite reports 59 scenarios:

| Group | Scenarios | Coverage |
| --- | ---: | --- |
| Schedules | 30 | factory/default/list metadata, Unicode/ordered persistence, nested clones, malformed owning-container loads, inactive/manual/typed execution, submission rejection/exception/retry, one-shot observer/snapshot ownership, editor acceptance/cancellation/exception and live progress |
| Jobs | 29 | state/cancellation, independent/replaced/failed snapshots, event-relative context for Copy/Sync/Archive/Delete, progress binding and detached clones, action-chain outcomes, worker entry exceptions, admission/creation failures, cancellation/reclamation/reuse and destruction joins |

Submission tests retain accepted snapshots without launching jobs. One-shot
tests move those snapshots to an external owner before schedule removal, then
verify their name/actions/event data remain readable after schedule destruction.
Job clone-failure tests verify the previous nonempty snapshot remains intact
and partial clones are released. Snapshot replacement clears old device context
for every applicable file action. Progress tests update in-memory timestamps,
including completion during a draft edit, later publication to a surviving action,
and safe completion after origin removal.

Worker-entry tests execute harmless recording actions synchronously through the
production entry function. They cover normal completion, false results, pre/during
chain cancellation, C++ exceptions and owned MFC exceptions (including deletion),
with expected log severity and inactive completion state. Native MFC worker tests
use manual-reset signals to hold all four workers at a known point. They check
admission rejection without another creation attempt, retention while active,
cancellation/join, completed entries not consuming the active-worker budget,
exact clone reclamation, repeated cleanup and join-on-destruction. Bounded waits
detect failure; release-on-unwind guards prevent the test from stranding workers.
There are no sleep-based assertions or native action effects in the new suite.

Validation: standalone v143 x64 Debug and Release -SchedulingOnly builds/runs
passed all 59 scenarios (build/p37-scheduling-debug.stdout.log and
build/p37-scheduling-release.stdout.log). Both full regression runs passed,
including existing action/event, file-safety and ownership checks
(build/p37-debug-full.stdout.log and build/p37-release-full.stdout.log). The four
corresponding stderr logs are empty. To check the new synchronization tests for
timing dependencies, the final focused executable passed ten serial repetitions
per configuration (build/p37-repeat-*.stdout.log). All three conflicting focused
switch pairs were rejected before building (build/p37-switch-guard-*.log).

All 254 tracked C/C++ files pass repository formatting. The updated PowerShell
runner and project XML parse, and working/staged diff checks pass. Native workers
were exercised only on this host with harmless actions; actual filesystem/device
providers, interactive editors, process/power/audio effects and the real x64
archive DLL are not qualified by the unit suite. Full regressions retain the
existing privilege-limited symbolic-link cases (win32 1314).

Commit: add focused unit tests for schedules and jobs.
