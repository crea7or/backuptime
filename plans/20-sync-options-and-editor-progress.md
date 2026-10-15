# Plan 20: sync option and editor correctness (P2)

Status: complete; follows both P1 plans.

Confirmed issues:
- Sync calculates the full-backup decision only after copying, so configured
  full-copy intervals do not force a copy of equal-metadata files.
- Accepting a Sync editor draft replaces its live progress with an old snapshot
  and expires running jobs' weak publication bindings. The enclosing schedule
  editor has the same problem for surviving actions.
- Single-folder validation checks counts only, so an invalid non-folder entry
  can be saved even though it cannot be reloaded or executed as a Sync action.
- Sync inherits Copy's type caption, and implicit copies default-construct a
  different base action caption. Delete confirmations/log entries can therefore
  identify Sync as Copy or omit its type name. Initialize the localized Sync
  caption and delegate copying through the correct Sync constructor.

Implementation: calculate full-copy options before execution, preserve existing
progress state across accepted edits without sharing ordinary/job copies, and
validate folder object domains. Preserve cancel semantics, reordered entries and
new/removed action independence. Add regressions for all three cases.

Validation: x64 v143 Debug/Release regressions, formatting and staged diff check;
v120/Vista and interactive scheduling qualification remain open.

Implemented full-copy calculation before execution, including first-run and
configured count/time intervals. Ordinary incremental runs retain size/time
comparisons. Added an explicit opaque progress binding for editor commits;
accepted Sync edits retain the live state and existing worker target. Schedule
edits match surviving actions by their draft progress identity, preserving their
original live state across reordering and nested edits. Removed actions and new
duplicates remain independent; cancellation leaves the original intact.

Folder pairs now validate object domains as well as counts; invalid accepted
drafts do not publish. Sync initializes its localized type caption, and copy
construction delegates through the Sync constructor, preserving deletion prompt
and log identification without changing persisted keys or language IDs.

Validation: full v143 x64 Debug/Release application builds and every regression
group passed. New fixtures cover equal-metadata first/count/time full copies,
incremental skip behavior, actual job publication during and after accepted Sync
and schedule edits, nested edits, real hidden-list reordering, deleted actions,
new duplicates, cancelled edits, independent ordinary copies, invalid source and
target object domains and English/Russian type captions and copies. The earlier
hard-link regression explicitly seeds incremental progress so the new first-full
decision cannot hide the unchanged-file bug. All 246 tracked C/C++ files pass
formatting; staged diff check passed. Fixtures and profile stay under build/tests.

The legacy Release build was attempted and fails with MSB8020 because v120 is
not installed. v143 success does not qualify Vista; real remote/provider,
physical-device and interactive scheduling qualification remain open.

Audit behavior requiring no policy change: modified-only uses size/write time,
not content hashes; type conflicts and managed reparse points fail; excluded
paths remain outside pruning; read-only hard links require manual resolution.
The mirror is not a transaction across the entire tree. Confirmed reproduced
bugs and unqualified provider/namespace risks are distinguished in plans 18–19.

Commit: preserve sync options and live progress across edits.
