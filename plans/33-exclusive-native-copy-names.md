# Plan 33: reject symbolic links at native copy temporary names (P1)

Status: pending; follows plan 32.

CopyFileEx with COPY_FILE_FAIL_IF_EXISTS alone can follow an existing dangling
destination symbolic link and create its referent. Later no-follow identity
validation cannot undo that unintended write. Combine COPY_FILE_COPY_SYMLINK
with COPY_FILE_FAIL_IF_EXISTS for regular native copies; preserve the existing
source pin, stream flushing, EFS option and owned cleanup rules.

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
