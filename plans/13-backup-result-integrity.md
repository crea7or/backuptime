# Report backup failures and preserve progress

Status: complete. Priority: P1. Findings: B10, B26, B27.

Propagate missing/unreadable source, enumeration, destination creation and copy
failures through file/folder/action layers. Correct file-status queries to report
API failure. A failed or partial backup must not advance its successful-backup
watermark. Define empty-source/destination behavior explicitly and avoid silently
accepting an unconfigured backup. Coordinate traversal errors with plan 12.

Regressions: missing file/directory, invalid destination, metadata/enumeration
failure, partial multi-source failure, successful copy, and unchanged progress on
failure. Archive paths need adapter-level tests while a compatible DLL is absent.
Run Debug/Release tests and formatting checks.
Commit: propagate backup failures without advancing progress.

Implemented checked source/destination metadata, recursive destination creation,
sticky failure results across sources and destinations, and archive collection,
writer and output checks. Failed or partial actions retain the last successful
backup timestamp, count and full-backup timestamp. A configured empty source is
valid; an action without source or destination configuration fails.

Copy regressions also exposed omitted older files in new destinations, skipped
files with changed lengths and missing nested/empty folders. Incremental copies
now compare fresh source and destination size/time, and folder copies create the
corresponding destination directories. Native link copies avoid subsequent
attribute writes through the copied link.

Validation: Debug and Release application/test builds with v143 passed all
regression groups; formatting checked all 242 C/C++ files and diff checks passed.
Coverage includes missing and locked sources, metadata/enumeration errors, invalid
destinations, partial copies, retries, worker progress binding, multiple sources
and destinations, old files in new destinations, changed lengths, nested/empty
directories and controlled archive writer failures. Fixtures remain under build.
The controlled writer validates action results without loading an archive DLL;
real DLL behavior remains unqualified. The unavailable v120 toolchain and Windows
Vista runtime also remain unqualified. Archive destination isolation and DLL
factory validation remain assigned to P2 plan 14.
