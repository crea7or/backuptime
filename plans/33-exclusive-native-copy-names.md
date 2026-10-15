# Plan 33: reject symbolic links at native copy temporary names (P1)

Status: complete; follows completed plan 32.

CopyFileEx with COPY_FILE_FAIL_IF_EXISTS alone can follow an existing dangling
destination symbolic link and create its referent. Later no-follow identity
validation cannot undo that unintended write. Combine COPY_FILE_COPY_SYMLINK
with COPY_FILE_FAIL_IF_EXISTS for regular native copies; preserve the existing
source pin, stream flushing, EFS option and owned cleanup rules.
Stop Sync on the first copy failure: parent guard recovery can already have
failed, so no later transfer may rely on the original preflight guards. Cover
multiple-file abort behavior for both collisions and post-commit failures.

Add regression coverage for ordinary copy success, existing-file collisions,
existing and dangling symbolic link collisions, foreign-name survival and
unchanged source/outside-target bytes. Exercise the production flag selection
even on hosts without symbolic link privilege; explicitly report any skipped
native link cases instead of treating them as runtime-qualified.

Validate x64 Debug and Release, full regressions, repository formatting and
staged diff checks. Keep APIs compatible with Vista/v120. Record exact local
coverage and missing privilege/runtime qualification, then make a lowercase
commit for this plan.

API contract: https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-copyfileexa

Implemented: the native regular-copy path now passes COPY_FILE_COPY_SYMLINK and
COPY_FILE_FAIL_IF_EXISTS together. CopyRegular's injectable CopyFileApi defaults
to CopyFileExW, matching the existing injectable enumeration API pattern. Source
pinning, optional EFS fallback, native streams and ownership checks are retained.
Sync returns immediately on a failed copy, including guard recovery failures;
it does not start another transfer or destructive pruning after that failure.

Regressions exercise the production flags with the documented destination-link
resolution modeled at the API boundary, followed by real native copies and
callbacks. Four cases combine existing/dangling referents and enabled/disabled
decryption fallback. They verify source-side referents are not created, foreign
names and old targets survive, EFS policy is retained and source-write access is
not requested. Native ordinary-copy/collision cases pass. A multi-file Sync
collision leaves both targets, source data and extras intact. Plan 32's action
fixtures now also verify later files remain untouched after a committed rename
whose guard recovery fails, independently of native enumeration order.

Real symbolic-link collision fixtures for existing and dangling referents are
included but explicitly skipped on this host: CreateSymbolicLink returns
ERROR_PRIVILEGE_NOT_HELD (1314). The modeled cases are not native link/provider
qualification. The combined flags are documented as supported on Vista.

Validation: final full v143 x64 Debug and Release builds/regressions passed
(build/p33-debug-final2.stdout.log and build/p33-release-final.stdout.log; separate
stderr logs are empty). All 248 tracked C/C++ files pass formatting and diff
checks. Isolated Debug mutation builds restoring the missing copy flag or late
commit recording were rejected by the corresponding new regressions; logs live
under build/tests/mutation-*. No tracked sources or normal binaries were changed
for those negative controls.

One interim Debug run failed the existing read-only Sync replacement assertion;
build/p33-debug.log is retained. That run did not record a native failure stage,
so its cause is unconfirmed. Subsequent complete Debug/Release runs passed. Do
not infer a host actor or add retries from that result; plan 31's intermittent
failure investigation remains open. v120/Vista runtime, real x64 7z.dll and
external filesystem/EFS qualification remain open as well.

Commit: reject symbolic link collisions in native copy temporaries.
