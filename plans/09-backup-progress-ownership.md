# Own and synchronize backup progress

Status: pending. Priority: P1. Findings: B02.

Remove raw pointers from copied filters to source actions. Ordinary copies must
remain independent; explicitly connect job snapshots to safely owned progress
state. Synchronize serialization and completion updates. Deleted schedules must
not leave workers with dangling pointers; overlapping completions must not rewind
the backup watermark. Preserve existing configuration keys.

Regressions: independent edits/copies, progress propagated by a live job,
completion after deleting the original schedule, concurrent snapshots and updates,
and monotonic progress. Run Debug/Release tests and formatting checks.
Commit: fix backup progress ownership and synchronization.
