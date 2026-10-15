# Plan 32: preserve committed output after guard recovery failure (P1)

Status: complete.

The native rename can replace the previous output before parent guard recovery
fails. StagedFile currently treats that result as unpublished and deletes the
new output during cleanup. Copy/Sync must also retain the committed state while
reporting guard recovery failure, stopping later work and suppressing pruning.

Record successful native publication in the owning temporary immediately after
the rename, before cancellation checks, directory re-locking or allocation can
fail. Keep operation success separate from commit state. Preserve diagnostics,
read-only policy and required guards; do not retry or continue without guards.

Add disposable regression fixtures for existing and absent targets, failure
before the rename, failure after the rename, ordinary success, JSON persistence,
archive output and Copy/Sync propagation. Check cleanup, published bytes, source
safety, stop-on-failure and resource release. Include deterministic guard budget
failure and cancellation/exception coverage where the existing seams permit it.

Validate x64 Debug and Release with v143, the full regression suite, repository
formatting and staged diff checks. v120/Vista, real archive DLL and external
filesystem qualification remain separate. Commit this completed plan with a
lowercase message before implementing plan 33.

Implemented: RenameGuarded records the committed state directly in the owning
StagedFile/TemporaryCopy before notification and parent re-locking. A failed
re-lock still returns failure and preserves its diagnostic, while cleanup keeps
the committed file. Successful commit also ends old-target attribute rollback.
The output_published checkpoint permits deterministic post-commit injection.

Regression coverage: ten staged-output cases combine existing/absent targets
with success, exhausted re-lock budget, cancellation/exception after commit and
cancellation before commit. Existing read-only/hidden targets exercise rollback.
Persistence round-trips the committed JSON after reporting recovery failure;
archive output survives the same failure; Copy/Sync retain the new output and
source while Sync leaves target-only files untouched. Checks cover temporary
cleanup, preserved diagnostics and released directory/copy-stream resources.

Validation: full v143 x64 Debug and Release builds/regressions passed, including
all new scenarios (build/p32-debug.log and build/p32-release.log). All 248 tracked
C/C++ files pass scripts/format.ps1 -Check; git diff --check passed. v120/Vista,
real x64 archive DLL and external providers were not qualified by these runs.

Commit: preserve committed output when publication guard recovery fails.
