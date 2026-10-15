# Plan 18: sync file operation ownership (P1)

Status: complete.

Confirmed issues in action_sync.cpp:
- GetTempFileName closes its reservation; CopyFileEx subsequently overwrites that
  pathname. A substituted ordinary file can be overwritten or published instead
  of the copied data. Hard-link substitution is an additional code-level risk;
  tests established that existing strong directory guards already block new
  hard-link insertion on local NTFS, so source corruption was not reproduced.
- Temporary-file flushing, attribute updates and failure cleanup reopen names
  without checking identity. A substituted file can be modified or published.
- Read-only checks and attribute updates are separate pathname operations.
  Restoration runs even when attributes were never cleared, and can affect a
  substituted object. DeleteFile also re-resolves the checked name.

Implementation:
1. Use exclusive native copy creation, capture the created file identity through
   the copy callback, and verify a retained handle before flushing/publishing.
   Preserve CopyFileEx support for alternate data streams and file metadata.
2. Change attributes, restore them and delete temporary/target files by handle.
   Refuse read-only hard-link changes; never clean up an unverified name.
3. Add deterministic filesystem substitution checkpoints and disposable file and
   hard-link probes, including failure/progress/pruning and alternate streams.

Validation: x64 v143 Debug/Release regressions, repository formatting and staged
diff checks. v120/Vista and real SMB/provider qualification remain unavailable.

API references: [CopyFileEx](https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-copyfileexw),
[SetFileInformationByHandle](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-setfileinformationbyhandle).

Implemented exclusive native copy creation, retained stream flushing, identity
verification before publication/cleanup, handle-bound attribute changes/deletion
and exception cleanup. Windows replacement requires closing the old target;
restoration reopens and verifies its identity and link count, and runs only when
this operation actually cleared read-only. Foreign names are never cleaned up.

Validation: full x64 v143 Debug and Release builds/regressions passed; all 246
tracked C/C++ files pass formatting. Disposable regressions cover substituted
temporary/target files, blocked hard-link insertion, unchanged source bytes and
attributes, failed-copy pruning/progress, exception cleanup, zero-byte files,
alternate streams and read-only restoration after a locked-target rename failure.
Existing static hard-link/source, overlap, filter and editor tests also pass.
Staged diff check passed. Qualification limits above remain open.

Commit: bind sync file operations to verified handles.
