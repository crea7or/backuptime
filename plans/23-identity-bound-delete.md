# Plan 23: verified deletion and attribute restoration (P1)

Status: pending; follows plan 22.

Reproduced: Delete removes files replaced since enumeration, clears read-only on
hard-link peers outside the selected tree, and leaves failed deletions writable.

Capture identities during enumeration and verify current identity/type/metadata
before deleting. Retain no-follow handles through attribute changes and deletion.
Reject read-only hard-link changes and restore only attributes actually changed
by this operation, on the same object. Preserve exclusions, directory guards,
bottom-up deletion and error/count reporting. Stop pruning on stale input.

Add regressions for substituted/modified files and directories, hard-link peers,
locked read-only files, successful read-only deletion, junctions and filters.
Run x64 Debug/Release regressions, formatting and staged checks before committing.
