# Plan 27: bounded file-operation jobs and cancellation (P2)

Status: complete; follows plan 26.

Serialize conflicting source/target roots and bound concurrent transfers. Resolve
job paths once with event context; account for aliases and read/write conflicts.
Add cooperative cancellation during scans, transfer callbacks and before pruning.
Cancel preserves old output, suppresses deletion and does not publish success.
Keep shutdown joining workers; do not terminate threads or weaken directory guards.

Test conflicting/disjoint jobs, queue ownership, cancellation at each phase,
worker shutdown and retry. Define any explicit continuation/dependency UI policy
separately from plan 21's fail-fast default. Benchmark concurrency on local and
remote storage before raising limits. Validate builds/formatting and commit.

Implementation policy: admit at most four active workers per JobsContainer and
serialize all file actions through one cancellable lease, including disjoint
roots. This deliberately conservative transfer limit handles aliases and every
read/write overlap without racing path-based conflict classification. Resolve
the copied action's event-bound folders once after acquiring the lease. Finer
root-based parallel admission remains a measured follow-up, not an assumed speed
improvement. A busy StartNew returns FALSE before accepting/copying the job;
existing schedule/event retry ownership remains intact. Waiting file actions
belong to already accepted workers and consume no additional thread.

Job cancellation now stops action chains, pause waits, traversal, native copy
callbacks, archive input/output/progress and each destructive/publication step.
Archive callbacks capture the job cancellation probe for SDK threads instead of
relying on the caller's TLS. Unpublished temporary output is cleaned and old
output remains intact; completed per-file publications and deletions cannot be
rolled back. Cancellation suppresses further pruning and backup progress.
Shutdown requests cancellation and still joins workers before releasing Core.
No forced thread termination or relaxed directory sharing was introduced.

Regressions cover the worker cap/retry, cancelled waiting leases, cross-thread
compressor cancellation, scan/temporary/native-copy/pre-prune/pre-delete/leaf
unlock cancellation, source preservation, unadvanced progress, retry and restoring
read-only attributes when Delete is cancelled just before disposition. Existing
one-shot acceptance, event context and worker shutdown tests pass.

Validation: full v143 x64 Debug/Release builds and all regression groups passed;
all 248 tracked C/C++ files pass formatting and staged checks. v120/Vista and
real SDK/remote-provider cancellation qualification remain open under plan 31.

Commit: bound backup admission and cancel file operations cooperatively.
