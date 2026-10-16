# Plan 42: isolate and initialize regression fixtures

Status: complete.

Review findings: the folder size fixture reuses a PID-only directory and ignores
write failures; its environment cleanup deletes any previous value and its HKCU
fixture can reuse and delete an existing key. Several suite roots do not check
GetFullPathName's required-buffer result. Duplicate profile guards accept failed
allocation, and the shared profile survives between runs. Focused editor and
application tests copy interface settings before LoadSettings initializes them.

Use exclusive unique fixture directories/registry keys, checked fixture I/O,
scoped profile/environment restoration, and initialize all global settings before
dispatching a focused suite. Add regressions for uniqueness, nested restoration
and exception unwinding. Retain disposable files for diagnostics; do not clean up
unknown or previously existing data. Validate full x64 Debug/Release and format,
then make a lowercase commit scoped to this plan.

Implemented shared checked fixture helpers in tests/test_support.h and migrated
the four file-backed suites. HKCU cleanup now requires newly created ownership.
The runner uses a fresh UTF-16 profile and initializes system/interface/window
settings; Core is destroyed before profile restoration even during unwinding.
Three additional scenarios check exclusive roots, failed writes, nested profile
and environment restoration, including exception unwinding.

Validation: full v143 x64 Debug/Release passed (build/p42-{debug,release}.log).
After the final header include adjustment, focused services passed both builds
(43 scenarios; build/p42-services-{debug,release}.log). All 264 tracked C/C++
files pass formatting. Existing symbolic-link cases remain host-privilege limited;
external archive DLL/provider qualification is unchanged.

Commit: isolate and initialize regression test fixtures.
