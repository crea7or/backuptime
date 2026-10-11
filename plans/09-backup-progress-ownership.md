# Own and synchronize backup progress

Status: complete. Priority: P1. Findings: B02.

Remove raw pointers from copied filters to source actions. Ordinary copies must
remain independent; explicitly connect job snapshots to safely owned progress
state. Synchronize serialization and completion updates. Deleted schedules must
not leave workers with dangling pointers; overlapping completions must not rewind
the backup watermark. Preserve existing configuration keys.

Regressions: independent edits/copies, progress propagated by a live job,
completion after deleting the original schedule, concurrent snapshots and updates,
and monotonic progress. Run Debug/Release tests and formatting checks.
Commit: fix backup progress ownership and synchronization.

Implemented: each filter owns mutex-protected progress; normal copies take an
independent snapshot. Job::SetSchedule binds only execution copies through weak
references, so deletion/replacement of an action discards subsequent publication
safely. Removed unused raw parent pointers from both backup action classes.
File filters consume timestamp values rather than exposed mutable pointers.
Completion timestamps are monotonic and counters saturate instead of wrapping.
Regression coverage includes real job binding and source deletion, independent
copies, overlapping completions and concurrent save/copy/update. Debug/Release
v143 tests and formatting of all 242 tracked C/C++ files pass. Timestamp encoding
and interval decisions remain assigned to plan 10; v120/Vista are unqualified.
