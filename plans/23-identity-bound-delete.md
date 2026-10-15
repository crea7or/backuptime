# Plan 23: verified deletion and attribute restoration (P1)

Status: complete; follows plan 22.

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

Implemented no-follow identity/metadata snapshots for enumerated files and
directories. Copy also verifies the captured source snapshot when opening it.
Delete pins the inspected object, refuses changed snapshots, applies read-only
changes through that handle and restores attributes after failed disposition or
exceptions. Read-only hard-link changes fail; writable hard links can be unlinked
without affecting their peers. Directory metadata comparisons permit write-time
changes caused by the app deleting children. Enumeration checks directory identity
before descending; stale/failed deletion stops subsequent files/roots/folders.
Failures retain path-specific Windows error reporting and file statistics.

Validation: full v143 x64 Debug and Release builds/regressions pass. Seven injected
fixtures cover replaced/in-place-modified files, replaced empty directories,
read-only hard-link peers, locked files, forced disposition failure and exceptions
after clearing read-only. Positive cases cover read-only files/directories,
disabled read-only deletion, writable hard-link peers and existing exclusion/
junction/content-only behavior. All 248 tracked C/C++ files pass formatting;
staged diff check passed. Tests used only disposable fixtures.

v120/Vista, symbolic-link privilege and remote/provider qualification remain open.
A pre-existing zero-length model estimate was recorded in pending plan 26;
destructive operations and byte statistics use the actual captured file size.

Commit: delete only verified files and restore failed attributes.
