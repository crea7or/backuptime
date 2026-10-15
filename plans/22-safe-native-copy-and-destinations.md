# Plan 22: shared safe native copy and destination guards (P1)

Status: complete; follows plan 21.

Reproduced: Copy overwrites a configured source through a destination hard link,
follows target junctions outside the selected tree, and recursively copies an
output placed inside its own source. Per-file shell copying is also expensive.

Extract reusable verified-handle operations from Sync. Stage native copies beside
the target, flush and publish through a verified handle. Preserve old output on
failure and refuse read-only hard-link attribute changes. Guard all destination
ancestors and created directories. Validate every source/destination pairing
before mutation, including aliases and missing descendants. Preserve multiple
folders, content-only mapping, filters, incremental/full decisions and progress.
Keep no-follow link handling explicit and document any unsupported reparse tags.

Regressions: source/destination hard links and attributes, failed replacement,
equal-metadata links, junction ancestors/children, overlaps/aliases, multiple
folders, source links, streams/metadata, empty folders and unchanged Sync tests.
Run both x64 builds, formatting and staged checks; use disposable fixtures only.

Implemented file_operations.* as the shared verified-handle layer. Sync retains
its existing traversal/deletion policy. Copy now uses exclusive native staging,
stream flushing and handle-based replacement; equal-metadata hard links are
replaced and read-only hard-link attribute changes fail closed. Every root pair
is checked before output creation. Destination roots, ancestors and child
directories retain guards. Selected-file mapping into a separate child directory
remains supported, while aliases of its own output parent are rejected.

Generated output has an exclusive retained-handle StagedFile abstraction for the
archive/persistence phases. File symbolic links use no-follow reparse cloning;
unsupported tags or unavailable privileges fail closed. Directory links are not
followed. The source-link fixture could not be created on this host, so positive
symbolic-link/Vista/provider qualification remains open.

Validation: full v143 x64 Debug/Release builds and regression groups passed,
including source hard-link bytes/attributes, incremental hard links, streams,
foreign temporary preservation, locked old output, root/child junctions, multiple
target preflight, overlap rejection and selected-file mapping. Existing content,
filter, multiple-source/target, empty-directory, full-copy and Sync suites pass.
All 248 tracked C/C++ files pass formatting; staged diff checks pass. One initial
Release run failed an unchanged persistence save fixture; a serial repeat passed.
The successful Copy→Delete test allows bounded deferred-delete completion, as
Windows may retain a delete-pending file while a scanner holds a shared handle.

No v120/Vista, remote/removable-provider, real archive DLL or power-loss
qualification is claimed. Native transfer replaces per-file shell calls; detailed
before/after performance measurements remain in plan 31.

Commit: stage native copies and guard backup destinations.
