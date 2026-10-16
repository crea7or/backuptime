# Plan 38: folders and filters

Status: complete.

Cover every folder/filter factory type in a focused --folders suite, also run by
default. Test model defaults, Unicode JSON, deep filter ownership, UI observers,
list metadata, include/exclude truth tables, wildcard and attribute combinations,
dynamic date expansion, custom environment/registry/device paths, container event
context, and remaining backup-policy boundaries. Use a narrow virtual clock for
dynamic folders, injected dates, isolated HKCU/environment fixtures and disposable
size-calculation files under build/tests. Preserve IDs and persisted formats.

Expose -FoldersOnly, document usage, validate full and focused Debug/Release,
formatting and staged diff checks. Fix only defects demonstrated by these tests.
Commit this plan separately before auditing remaining application features.

Implemented tests/folder_tests.cpp with 294 scenarios. The catalog requires all
three folder types. Coverage includes independent nested filters, Unicode JSON,
UI metadata, wildcard/case/Unicode names, a full include/exclude/attribute/name
truth table, dynamic leap-date formatting and filename sanitization, custom
environment/HKCU/device paths, stale event-context reset and traversal rejection,
filtered size calculation and backup-counter saturation/invalid policy rollback.
Existing full-backup time/count boundary tests remain complementary coverage.

FolderDynamic now has a protected virtual CurrentTime boundary; its default still
uses CTime::GetCurrentTime. The test supplies a fixed local date and does not
depend on wall-clock timing. No other production behavior or schema changed.
The runner supports -FoldersOnly / --folders and rejects multiple focused suites.
README.md and AGENTS.md describe the new suite.

Standalone and full v143 x64 Debug/Release builds/regressions passed:
build/p38-folders-debug.stdout.log, p38-folders-release.stdout.log,
p38-debug-full.stdout.log and p38-release-full.stdout.log. All four stderr logs
are empty. All 256 tracked C/C++ files pass formatting and staged diff checks
pass. Real device delivery, external providers, interactive dialogs and the x64
archive DLL remain outside this suite; full regressions retain privilege-limited
symbolic-link fixtures (win32 1314).

Commit: add focused unit tests for folders and filters.
