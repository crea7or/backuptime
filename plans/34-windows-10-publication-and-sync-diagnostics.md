# Plan 34: Windows 10 publication and intermittent Sync failures (P1)

Status: complete.

The supported baseline is now x64 Windows 10 and later, per the user's explicit
instruction. Update the build defaults, headers, manifest and current guidance;
historical Vista plans remain historical evidence. Keep static Release MFC/CRT.

Investigation reproduced unexpected native_rename / ERROR_ACCESS_DENIED in full
Debug suites (build/full-sync-triage-6.stderr.log and
build/rename-trace-6.stderr.log), also affecting persistence and archive output.
The shared implementation uses legacy FileRenameInfo. A deterministic reader
fixture already proves that it rejects a target open for reading even when that
handle permits deletion. Querying target data-open PIDs after the unexpected
archive failure returned none: that does not identify an external actor or rule
out a transient/kernel open. Do not attribute the failure to a named process.

Use FileRenameInfoEx with REPLACE_IF_EXISTS and POSIX_SEMANTICS on supporting
Windows 10 filesystems. Existing readers retain the old data and new opens see
the new file. Keep source/temporary ownership, read-only policy and directory
guards. Fall back once to the legacy API only for unsupported-class/provider
errors, never for access denied, sharing violations or cancellation. Add an
injectable rename boundary for deterministic fallback/error regressions.

The exact plan-33 read-only retry failure is now reproduced deterministically:
build/sync-retry-probe.stdout.log shows the first readonly Sync failing as
expected, a temporary still visible after cleanup, and the immediate retry
failing. The new pruning diagnostic identifies sync_prune_file_delete, win32 5,
on that bts*.tmp. A delete-shared mapped reader keeps the temporary open. Legacy
FileDispositionInfo cannot unlink that file, so cleanup leaves a name which
the next Sync scans and attempts to prune. No blind retry or relaxed snapshot
check addresses this root cause.

Use FileDispositionInfoEx with DELETE/POSIX_SEMANTICS for verified-handle
deletion/cleanup as well. Keep read-only policy and exclusive-reader sharing;
fallback only for unsupported information-class/provider errors. Owned cleanup
must remain possible during job cancellation. Test failed-copy immediate retry
while the mapped reader stays open. Instrument scan, snapshot verification and
pruning failures and retain diagnostics. NTFS stale enumeration was investigated
but not reproduced as a failing Sync; retain the existing snapshot checks.

Regressions must cover delete-shared readers and mappings retaining old bytes,
exclusive readers still blocking replacement, Copy/Sync/persistence/archive
integration, source hardlinks, read-only targets, committed cleanup, guarded
fallback and original-error preservation. Run full Debug/Release builds and
serial stress with retained reports, formatting and staged diff checks. Make a
lowercase commit after the completed fix; record exact remaining limits.

References:
- https://learn.microsoft.com/en-us/openspecs/windows_protocols/ms-fscc/4217551b-d2c0-42cb-9dc1-69a716cf6d0c
- https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-findfirstfilew
- https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/ntddk/ns-ntddk-_file_disposition_information_ex

Implemented: shared verified-handle deletion and publication now use extended
POSIX disposition/rename. Both APIs fall back only on four unsupported-class/
provider errors; access denied, sharing errors and real failures are preserved.
Read-only overrides are not enabled. Cleanup still runs during cancellation;
publication checks cancellation before native calls and before legacy fallback.
Existing committed-output tracking and directory guards remain in place.
Sync now records distinct enumeration, metadata, verification and pruning
failure stages instead of returning an unlocalized false result.

The application/test projects now default to v143 and subsystem 10.00; headers
target Windows 10 and the manifest advertises Windows 10 compatibility. Build/
test scripts and current documentation match this baseline. Historical plans
remain traceable, and plan 31 points to this follow-up.

Regressions: API contract matrices cover success, four unsupported errors,
access/sharing/cancel/disk errors, legacy failure preservation and cancellation.
Native mapped readers retain old bytes during Copy, read-only Sync, JSON and
archive replacement. Exclusive readers still prevent replacement. Failed,
cancelled and exception-interrupted copies unlink their temporary names while
readers remain open, preserve old target/extras/source data, and succeed on an
immediate retry. Generated StagedFile cleanup gets the same native coverage.
Existing hardlink, read-only, identity, traversal, pruning and committed-cleanup
regressions continue to pass.

Negative controls: isolated builds restoring only legacy deletion fail
--sync-retry-regression with "failed copy left its temporary visible"; restoring
only legacy rename fails --shared-reader-regression at native_rename/error 5.
Logs: build/tests/p34-legacy-cleanup-result.log and
build/tests/p34-legacy-publication-result.log. Normal binaries and tracked
sources were not modified by those controls.

Validation: final full default-toolset x64 Debug and Release builds/regressions
passed (build/p34-debug-final.stdout.log and build/p34-release.stdout.log; their
stderr logs are empty). AMD64/PE32+ subsystem 10.00 checks passed in both builds.
All 248 tracked C/C++ files pass formatting; updated project/manifest XML and
PowerShell scripts parse. Working/staged diff checks passed.

Twenty serial Release file-stress runs passed, including the original Sync
fixture and new reader/cleanup regressions. Crash-stage exit 77, recovery exit 0
and unsafe-ID rejection exit 1 matched expectations. The 23-run report has zero
failures: build/qualification/d839cbdc9672456bb78e48f577285cb6/report.json.
This uses the already-built Release executable; the report records its hash
and requested v143 toolset without claiming a second build was performed.

The exact historical external observer is not identified. The failure mechanism
is reproducible without such an actor, and the fix is verified with controlled
readers held throughout the operation. Other Windows builds/providers, real
x64 7z.dll/EFS/ACL round trips, physical disconnects and power loss remain
unqualified. Providers lacking extended classes retain safe legacy failure
behavior; no retries are used to conceal it. Native symbolic-link fixtures
remain privilege-limited on this host, independently of the mapped-reader fix.

Commit: fix sync retries and publication with windows 10 file semantics.
