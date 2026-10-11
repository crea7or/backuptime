# Preserve saved data on load and write failures

Status: pending. Priority: P1. Findings: B03.

Write JSON to a unique temporary file in the same directory, check all writes and
flushes, then atomically replace the destination using Vista-compatible APIs.
Retain the original on failure. Load into temporary owned containers, validate
root shape and required types, and publish only after successful parsing.
Prevent automatic saves from replacing an unreadable/corrupt original with an
empty default; expose failure and recovery explicitly. Return actual save results.

Regressions: existing-file preservation on locked/write-failed targets, malformed
and truncated JSON, schema/type errors, valid old JSON, Unicode, successful atomic
replacement and temporary-file cleanup. Use only disposable profiles/files.
Run Debug/Release tests and formatting checks.
Commit: preserve configuration on persistence failures.
