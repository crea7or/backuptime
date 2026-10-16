# Plan 46: cover nested file-action editor cancellation

Status: complete.

Review finding: the generic editor tests cancel only scalar field changes. Copy,
Archive and Delete Edit methods pass their live model directly to dialogs whose
folder add/edit/delete handlers mutate that model before OK. Thus cancelling the
action editor can still delete or replace configured sources/targets. Sync already
uses a draft, but the other file actions do not.

Use deep drafts and injectable editor boundaries for these three Edit methods;
publish only on IDOK. Preserve Copy/Archive live progress bindings while workers
complete during editing. Add regressions that mutate/remove/add nested folders
and filters before cancel, failed creation, exception and successful OK; verify
accepted configuration and independent ownership, plus progress during/after
acceptance. Exercise existing Sync coverage as well. Validate full Debug/Release,
format and make a lowercase commit for this completed plan.

Draft construction review also exposed uninitialized folder/delete counters and
the Entry copy constructor's uninitialized UI observer index. Initialize counters
and reset direct-copy observers, with default/direct-copy/assignment regressions;
assignment must preserve the destination's existing observer. These are narrow
copy-lifetime fixes required by the newly exercised draft paths.

Implemented draft-only Edit boundaries for Copy/Archive/Delete, with accepted
Copy/Archive drafts retaining the original progress binding. Tests cover source
filters/additions/removals and destination replacements before cancel, failed
creation, exceptions and OK. They also check concurrent progress during accepted
and cancelled edits, later worker publication and existing live list observers.
Sixteen new editor scenarios raise that suite to 57; folder construction adds two
scenarios (296 total) and Delete default counters add one (66 action scenarios).

Validation: the new nested editor regression failed against the previous live
model implementation (build/p46-before.log). After the fix, full v143 x64 Debug
and Release pass (build/p46-{debug,release}.log). All seven focused suites pass
independently in both configurations, followed by five serial editor repetitions
each (build/p46-focused-*.log and build/p46-*-editors-repeat-*.log). All 264 tracked
C/C++ files pass formatting; staged whitespace checks pass. Native UI effects are
still mocked/hidden, and existing symbolic-link/archive DLL/provider qualification
limits remain as documented in tests/coverage.md.

Commit: preserve nested file action edits until acceptance.
