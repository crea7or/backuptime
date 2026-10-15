# Plan 29: optional faster enumeration with Vista fallback (P2)

Status: complete; follows plan 28.

Benchmark FindFirstFileEx with FindExInfoBasic/large-fetch on supported systems.
Use capability-based fallback to standard enumeration on Vista or unsupported
providers. Do not require Windows 7+ APIs or weaken fresh handle identity checks.
Test unsupported flags, empty/inaccessible directories, EOF errors, masks,
Unicode/case collisions and remote/provider behavior. Measure cold/warm runs;
validate both builds, formatting and staged checks before committing.

Added a shared FindFirstFileEx wrapper: try basic information/large-fetch,
then basic/no-flags, then the Vista standard level. Fall back only for explicit
unsupported-level/flag errors. Permission, missing/empty and other failures retain
their error instead of being masked. Copy/Delete/Archive traversal and Sync use
the wrapper; callers can select the standard path for qualification. Fresh
no-follow handle identity checks and filtering are unchanged.

Regressions inject four unsupported errors and verify the standard fallback,
assert access-denied is returned immediately, and compare ordinary/fast scopes
for 98 long/Unicode/case-sensitive-spelling names, masks and absent matches.
Existing empty/inaccessible/tree mutation/link/filter suites pass. Release on
this host measured 158 us for an observed fast pass and 89002/8642 us for 64 warm
standard/fast passes. Directory caches were not evicted, so these are not cold
or remote-provider claims. First fallback behavior is simulated; real Vista/SMB
performance qualification remains in plan 31.

Validation: v143 x64 Debug and Release builds and all regression groups passed;
all 248 tracked C/C++ files pass formatting and staged checks. Only the Vista
FindFirstFileEx import is used; optional levels/flags do not require a newer API.
Actual v120/Vista execution remains unqualified.

Commit: use optional fast enumeration with vista fallback.
