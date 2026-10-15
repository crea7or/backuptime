# Plan 25: owned persistence temporaries (P2)

Status: complete; follows P1 plans 21–24.

Replace GetTempFileName plus unverified OPEN_EXISTING with exclusive owned
creation. Reuse verified-handle publication and cleanup; preserve current JSON
schema, failed-load save guards, checked flush/close and atomic replacement.
Test name substitution, partial writes, flush/close/rename failures and recovery,
including exceptions. Preserve old configuration on failure. Validate both
builds, formatting and staged diff checks, then make a lowercase commit.

Replaced the create/reopen/name-based cleanup sequence with an exclusive
StagedFile and retained verified handle. The writer holds destination ancestor
guards, checks partial/zero/oversized writes, flushes and checks closure of its
data handle before guarded publication. The publication/cleanup handle remains
retained, so neither a substituted name nor an exception can redirect cleanup.
JSON keys, size/depth limits, transactional loading and failed-load guards remain.

Ten deterministic writer scenarios cover successful/short writes, partial disk
failure, zero/invalid write counts, flush/close errors, interruption, foreign
names and locked publication. Failure preserves previous JSON, owned temporary
names are removed, foreign names survive and explicit recovery round trips.
Existing Unicode/schema/read-only/failed-load tests also pass.

Validation: full v143 x64 Debug and Release builds/regressions passed; all 248
tracked C/C++ files pass formatting and staged diff checks. v120/Vista runtime
and remote/crash/power-loss qualification remain open. No retry was added for
the intermittent replacement failures recorded in plan 31.

Commit: retain owned persistence temporaries through publication.
