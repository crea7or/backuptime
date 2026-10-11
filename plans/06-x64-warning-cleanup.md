# Strict x64 builds and scoped Google-style utilities

Status: completed (2026-10-12).

1. Resolve remaining x64 size warnings using size_t or checked conversion at
   Windows/MFC API boundaries; retain Release warnings-as-errors policy.
2. Replace temporary shell-copy/date/time malloc arrays with vectors and clearer
   local names. Preserve Windows locale, double-NUL path and legacy API contracts.
3. Remove scoped variable shadowing in serialization, updater and SDK code without
   changing persistence keys or public/vendor names.
4. Exercise boundary conversions, explicit locale formatting, disposable shell
   copies and existing ownership/worker tests. Build Release without the legacy
   warning override, format/check, and commit with a lowercase message.

This small style group does not complete the full naming audit in plan 05.

Implemented checked size conversions, size_t iteration, typed byte fills and
scoped shadowing fixes. Date/time and double-NUL shell-copy paths use vectors.
Locale time-buffer sizing now queries the time format, tooltip copying is bounded
by its destination, and the file picker supplies capacity in characters. Registry
strings include their terminator; memory sizing uses the 64-bit status API and
clamps to the existing DWORD transfer contract.

Validation: x64 v143 Release builds with warnings treated as errors and no legacy
warning override. Debug/Release regressions cover int/DWORD boundaries and
overflow rejection, explicit/default-locale date/time, ANSI conversion and copying
disposable files with spaces in their names, alongside all existing ownership,
worker, stream and language groups. The test script now retains the application's
normal warning policy. All 242 tracked C/C++ files pass the formatter check.
Vista/v120 and compatible x64 archive-DLL execution remain unverified.
