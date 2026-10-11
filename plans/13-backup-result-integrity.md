# Report backup failures and preserve progress

Status: pending. Priority: P1. Findings: B10.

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
