# Bound file traversal and resolve custom paths safely

Status: complete. Priority: P1 first. Findings: B04, B05, B11, B13.

Do not recursively follow directory reparse points, including a selected root.
Propagate traversal errors and prevent delete from escaping the selected tree.
Expand environment strings using checked character counts and dynamic buffers;
validate registry string types and termination. Load the registry root from its
own key and make previews follow the requested mode. Bind job source/destination
folders to their copied event context; absent device context must fail rather than
resolve a relative path against the working directory.

Regressions: long environment expansion, mode previews, registry-root round trip,
device paths for copy/archive/delete after deleting the original, missing event
context, and junction cycles/external targets/selected reparse roots. Junction
fixtures and deletion targets must remain under build/tests. Run Debug/Release
tests and formatting checks.
Commit: constrain traversal and resolve job paths safely.

Implemented: skip directory reparse points during recursion and reject selected
reparse roots or ancestors. Resolve source names to absolute paths and hold
no-follow directory handles with list/read access, sharing read only, throughout
enumeration and execution. Metadata-only access did not prevent rename; a new
regression demonstrated that, and stronger access now blocks both rename and
reparse mutation. Release a directory leaf only immediately before non-recursive
removal, retaining its parent guards. Enumeration/setup return actual results;
all destructive actions preflight source resolution before starting. Source-file
selection is represented as a file instead of being recursively enumerated.

Environment expansion uses dynamic character buffers with bounded retries.
Registry reads check type/byte count and reserve termination; REG_EXPAND_SZ expands
safely. Registry roots use hkey on load; previews use their requested mode.
Job snapshots bind all copy/archive/delete folder contexts to the copied event.
Missing or invalid device context and redirecting/parent-traversing suffixes fail;
the placeholder exists only for editor previews.

Debug/Release v143 suites and formatting pass. Regressions cover 5000-character
expansion, registry modes/types/unterminated strings, root round trip, all five job
folder bindings after deleting source actions, manual missing-context actions,
junction cycles/external targets/root/ancestor links, rename/write attempts and
delete confinement. All targets are disposable build/tests fixtures; registry
checks use a temporary per-process HKCU key. Directory reparse points are excluded
by policy rather than backed up. UNC filesystems and Vista/v120 are unqualified.
