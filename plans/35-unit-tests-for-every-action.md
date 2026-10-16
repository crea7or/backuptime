# Plan 35: focused tests for every application action

Status: complete.

Cover all nine ActionsContainer factory types in a dedicated action-test module
and an independently runnable --actions mode. Run the same suite in the complete
Debug/Release regression runs. Common checks cover factory identity, Unicode
configuration persistence, deep cloning and rejected malformed entry fields.

| Action | Focused execution coverage |
| --- | --- |
| Copy | source bytes, target replacement, failure/cancellation, progress |
| Sync | one-way restoration, delete-extra toggle, invalid pairs, failure/cancellation |
| Delete | files/folder option, read-only policy, missing source, cancellation |
| Archive | mocked writer, input queue/output naming, failure/missing output, progress |
| Execute | launch errors/boundary/x64 result, Unicode path/arguments |
| Pause | zero/boundary/chunked waits, cancellation before/during wait |
| Play sound | mocked filename/flags, success/failure and schedule-chain stop |
| Show message | mocked text/window request, success/failure, missing main window |
| Power | shutdown/reboot/logoff/hibernate/force, preparation/API failure, invalid mode |

Reuse the existing process/power/archive seams. Add narrow virtual boundaries
for waiting, audio playback and message presentation so tests never sleep for
long durations, launch real processes, play sounds, show modal UI or request
power operations. File-action execution uses disposable integration fixtures;
configuration and backend-decision tests are independent unit tests. Keep the
existing native file-safety suites as complementary integration coverage.

Inspection found PlaySound's result is discarded and ShowMessage dereferences
an absent main window. Add direct regressions and correct these failures while
introducing the seams. Preserve IDs, JSON keys and normal success behavior.
Do not turn this task into an unrelated validation/schema or editor refactor.

Validate the dedicated action mode and full x64 Debug/Release suites, repository
formatting and staged diff checks. Record exact case counts, effects that were
mocked and runtime/provider/archive-DLL qualification limits. Commit this
completed plan with a lowercase message.

Implemented a dedicated tests/action_tests.cpp module linked into the regression
executable. Its catalog discovers every action supported by the factory and
requires a corresponding focused test group. Every group tests factory identity,
localized type name, Unicode/common/specific settings, independent folder/filter
clones, reset UI observer index, JSON round trip and malformed base-field rejection.

Execution tests use the production action classes and substitute only the effect
boundaries. Pause exposes bounded WaitInterval; sound exposes PlayFile; message
exposes window-request and display methods. Existing process, power and archive
seams are reused. Sound now returns playback failure instead of unconditional
success. Message propagates display failure and checks the main window before
posting to it. Regressions verify both failures stop subsequent schedule actions.

The suite reports 65 scenarios (including one common model scenario per action):

| Action | Scenarios |
| --- | ---: |
| Copy | 5 |
| Sync | 6 |
| Delete | 7 |
| Archive | 6 |
| Execute | 8 |
| Pause | 10 |
| Play sound | 4 |
| Show message | 5 |
| Power | 14 |

The process x64 case has low bits below the ShellExecute success threshold, so
32-bit result truncation would fail it. Pause includes MAXDWORD cancellation
without real waits. Power covers all exit modes/force combinations, hibernation,
invalid operation, preparation failure and native-request failure while retaining
the previous global shutdown-silent setting. File cases check cancellation,
failure/progress, source preservation, mirror scope, read-only policy and archive
writer/output handling using only disposable fixtures and a mocked archive writer.

scripts/test.ps1 -ActionsOnly selects --actions; full regressions also run the
suite. The independent command is documented in README.md and AGENTS.md.

Validation: full default v143 x64 Debug and Release builds/regressions passed,
including all 65 scenarios (build/p35-debug-final.stdout.log and
build/p35-release-final.stdout.log, with empty stderr logs). Both standalone
Debug and Release -ActionsOnly commands passed (build/p35-actions-debug.stdout.log
and build/p35-actions-release.stdout.log). All 250 tracked C/C++ files pass the
repository formatting check; updated test-runner PowerShell and project XML
parse, and working/staged diff checks pass.

These are action-model/backend unit tests plus disposable file-action execution
tests. Actual process launching, power operations, audio playback, modal UI and
real waits are intentionally mocked. Native archive DLL integration, other
Windows builds/providers and interactive/device behavior remain unqualified by
this suite. Existing native file-safety integration regressions also passed.

Commit: add focused unit tests for every application action.
