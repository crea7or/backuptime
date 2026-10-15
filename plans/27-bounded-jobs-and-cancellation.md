# Plan 27: bounded file-operation jobs and cancellation (P2)

Status: pending; follows safety plans.

Serialize conflicting source/target roots and bound concurrent transfers. Resolve
job paths once with event context; account for aliases and read/write conflicts.
Add cooperative cancellation during scans, transfer callbacks and before pruning.
Cancel preserves old output, suppresses deletion and does not publish success.
Keep shutdown joining workers; do not terminate threads or weaken directory guards.

Test conflicting/disjoint jobs, queue ownership, cancellation at each phase,
worker shutdown and retry. Define any explicit continuation/dependency UI policy
separately from plan 21's fail-fast default. Benchmark concurrency on local and
remote storage before raising limits. Validate builds/formatting and commit.
