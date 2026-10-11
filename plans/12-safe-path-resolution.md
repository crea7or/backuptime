# Bound file traversal and resolve custom paths safely

Status: pending. Priority: P1 first. Findings: B04, B05, B11, B13.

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
