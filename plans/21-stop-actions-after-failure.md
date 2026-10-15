# Plan 21: stop the action chain after failure (P1)

Status: complete. First implementation in the file-operation safety roadmap.

Reproduction: lock a Copy destination, then run Copy followed by Delete of the
source. Copy fails, Delete still runs and destroys the only current data.

Stop the remaining action chain on the first unsuccessful action. Preserve the
failed-action result, timing and warning summary; explicitly report skipped
remaining actions. Exceptions already terminate the worker. Apply the safe
default consistently to copy, sync, archive and other actions, without new JSON
keys or implicit continuation after errors.

Regressions: locked/missing Copy source/destination followed by real fixture-only
Delete, successful Copy followed by Delete, and counting mocks after failures.
No real process or power actions are executed. Validate x64 Debug/Release,
formatting and staged diff checks; commit with a lowercase message.

All subsequent plans are ordered below: P1 plans 22–24 precede P2/P3 plans 25–31.

Implemented fail-fast execution after logging the failed action and its elapsed
time. English/Russian resources explain that remaining actions were skipped;
the final schedule summary remains a warning. No persisted schema changes.

Validation: full v143 x64 Debug and Release builds/regressions passed, including
locked destination/missing source followed by Delete, successful Copy→Delete,
and mock action-chain success/failure. All 246 tracked C/C++ files pass formatting;
staged diff check passed. Only disposable fixtures/profile were used. v120/Vista,
real archive DLL and physical/remote provider qualification remain open.

Commit: stop scheduled actions after the first failure.
