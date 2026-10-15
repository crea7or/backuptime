# Plan 22: shared safe native copy and destination guards (P1)

Status: pending; follows plan 21.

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
