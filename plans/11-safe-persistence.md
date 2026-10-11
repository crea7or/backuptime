# Preserve saved data on load and write failures

Status: complete. Priority: P1. Findings: B03.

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

Implemented: serialize fully before touching disk, write and flush a unique
same-directory temporary file, then rename with MoveFileEx (replace/write-through,
without copy fallback). Clean up temporary files on failure. Containers load into
temporary owners and publish only after all entries load; unknown entry types,
missing/wrong arrays, invalid known-field types/ranges, invalid UTF-8 and embedded
NUL are rejected. Retain optional-field defaults for old readable JSON and the
historical schedules root key in messages.json. Input is bounded to 64 MiB and
64 nesting levels, and trailing non-whitespace is rejected.

A failed read/parse/load blocks saves to that path until a successful explicit
reload. First-run missing files are accepted. Startup stops and explains recovery
instead of using empty defaults. SaveSettings and nested serializers propagate
failures; profile/registry writes return their actual results, and save failure
adds a log message. Existing data bytes survive tested failures. This does not
promise crash durability on every filesystem or a transaction spanning both JSON
files and registry/profile settings.

Debug/Release v143 suites and formatting pass. Regressions cover locked/read-only
targets, nested save failure, malformed/truncated/schema-invalid JSON, unknown
types, overflow, Unicode, invalid UTF-8/NUL, depth/trailing data, transactionality,
blocked autosave, recovery, legacy defaults, empty/missing files, temporary cleanup
and profile write failure. v120/Vista runtime qualification remains unavailable.
