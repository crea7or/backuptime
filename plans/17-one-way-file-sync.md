# Add the Sync files action

Status: complete.

Add a scheduled one-way sync action, integrated with the action catalog/factory,
JSON, worker copies/event paths, bilingual editor/resources, project and help.
Exactly one source directory and one target directory are accepted. Sync copies
the source's contents into the target. Source changes always win; target changes
never propagate to source. As requested, target-only deletion defaults on and is
an explicit option. Include subfolders, existing folder filters, modified-only
copying and read-only target handling are configurable.

Preflight both trees before writes. Reject missing/non-directory sources,
overlapping/equivalent roots and managed reparse points. Keep directory guards
through execution. Replace regular files through same-directory temporary files
so target hard links cannot modify source data. Delete extras only after every
copy succeeds; preserve excluded paths and out-of-scope subtrees. A partial failure
returns false and retains successful-run progress. Resolve custom folders once
per run, with worker event context, and preserve source data in all cases.

Regressions: first/repeated sync, updates/deletions and empty folders, target edits,
single-folder validation and JSON/deep-copy/factory/catalog integration, filters,
subfolder scope, deletion/read-only options, overlap/alias/reparse safety, missing
and locked paths, hard links and failed-copy suppression of pruning, event context,
hidden editor validation and cancel/commit. Fixtures stay under build/tests.
Run Debug and Release v143 regressions and all formatting/diff checks. v120/Vista
and physical-device/UNC qualification remain explicit limits.

Commit: add one-way sync files action.

Implemented TYPE_ACTION_SYNC (0x32), ActionSync, its catalog/factory registration,
single-pair persistence validation and bilingual editor/help. Source filters and
subfolder settings define both copy and deletion scope. The source's contents are
always mapped directly into the target. Custom source/target folders and dynamic
targets reuse normal folder dialogs. Source content-only mode is fixed on in its
settings editor. The Sync editor owns a draft, honors validation, remembers its
window settings and publishes only on OK. Inheriting ActionCopy preserves existing
deep-copy, progress and worker-event binding without a separate job dispatch path.

Execution resolves paths once, validates absolute ordinary paths, resolves existing
ancestors through handles (including short-name aliases), and compares normalized
NT paths before creating the target. Both trees are scanned before mutation.
Ordered maps/sets provide case-insensitive manifest and excluded-path lookups;
ancestor checks avoid scanning every exclusion for every file. Managed links and
file/directory conflicts fail before copying. Excluded paths, their ancestors and
nonrecursive subtrees are protected during pruning. Read-only target hard links
require manual resolution rather than changing attributes on source-side peers.

File copies use checked, flushed same-directory temporary files and handle-based
replacement. Windows child renames conflict with the normal directory guard's
write sharing. During replacement only, a no-delete directory handle and a pinned
temporary data handle retain the parent identity and keep it nonempty while write
sharing is allowed; the normal guard is restored before proceeding. The source is
opened without write/delete sharing while copied. Target-only pruning starts only
after all copies succeed; errors return false and retain successful-run progress.
This is not a transaction across the entire tree. Modified-only comparisons use
size and write time; clearing the option forces a copy regardless of metadata.

Validation: Debug and Release v143 application builds and all regression groups
passed, including the new sync group. Covered first/repeated mirrors, source
updates/deletions, target edits, nested/empty/Unicode files, configured empty
sources, filter/subfolder/deletion/read-only options, forced copies with equal
metadata, locked sources/targets, retained original targets on failed replacement,
hard links, overlapping/equivalent/missing/non-directory/drive-relative paths,
junctions and exclusion, type conflicts, malformed/multiple-folder JSON, factory,
deep copies, detached job/event context, editor commit/cancel, actual hidden editor
option persistence and Russian localization. Existing P1/P2 regressions still pass.
Formatting covers all 246 tracked C/C++ files after staging; staged diff checks pass.
Only disposable build/tests fixtures and the test profile were used.

Qualification limits: v120 is unavailable and v143 is not Vista runtime
qualification. Physical device, remote/UNC filesystem and interactive UI workflows
remain unqualified. Sync does not use 7-Zip; the existing compatible x64 archive DLL
qualification remains outstanding. HTML help sources and contents/projects were
updated; no compiled CHM was produced by the application build.

API references: [resolved handle paths](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-getfinalpathnamebyhandlew),
[handle-based rename](https://learn.microsoft.com/en-us/windows/win32/api/winbase/ns-winbase-file_rename_info),
and [nonempty directory reparse restrictions](https://learn.microsoft.com/en-us/windows/win32/fileio/reparse-points).
