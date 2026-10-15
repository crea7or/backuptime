# Plan 20: sync option and editor correctness (P2)

Status: pending; follows both P1 plans.

Confirmed issues:
- Sync calculates the full-backup decision only after copying, so configured
  full-copy intervals do not force a copy of equal-metadata files.
- Accepting a Sync editor draft replaces its live progress with an old snapshot
  and expires running jobs' weak publication bindings. The enclosing schedule
  editor has the same problem for surviving actions.
- Single-folder validation checks counts only, so an invalid non-folder entry
  can be saved even though it cannot be reloaded or executed as a Sync action.

Implementation: calculate full-copy options before execution, preserve existing
progress state across accepted edits without sharing ordinary/job copies, and
validate folder object domains. Preserve cancel semantics, reordered entries and
new/removed action independence. Add regressions for all three cases.

Validation: x64 v143 Debug/Release regressions, formatting and staged diff check;
v120/Vista and interactive scheduling qualification remain open.
