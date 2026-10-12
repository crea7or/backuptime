# Bug fix roadmap

Status: complete (triage and implementation plans recorded).

Implement P1 plans 08 through 13 before P2 plans 14 through 16. Each plan must
add regression coverage, run Debug and Release tests, check formatting and staged
diffs, and end with a lowercase commit. Tests use disposable fixtures under build;
never exercise power actions or destructive operations against user data.

| ID | Priority | Finding | Plan |
| --- | --- | --- | --- |
| B01 | P1 | Core is cleared before running jobs finish, causing shutdown crashes | 08 |
| B02 | P1 | Copied backup filters retain dangling source pointers and race progress writes | 09 |
| B03 | P1 | Failed/corrupt persistence can destroy the last saved configuration | 11 |
| B04 | P1 | Recursive traversal follows directory reparse points outside the selected tree | 12 |
| B05 | P1 | Environment expansion passes byte capacity as character capacity | 12 |
| B06 | P1 | Packed hours truncate times from 16:00 through 23:59 | 10 |
| B07 | P1 | FILETIME serialization uses logical OR, reducing timestamps to 0/1 | 10 |
| B08 | P1 | Full-backup interval comparison is reversed and days have the wrong duration | 10 |
| B09 | P1 | Zero periodic intervals cause division by zero | 10 |
| B10 | P1 | Missing sources and failed destination creation report backup success | 13 |
| B11 | P1 | Job copies lose device/event context and use unintended relative paths | 12 |
| B12 | P2 | Unsigned elapsed time triggers periodic events before their start time | 10 |
| B13 | P2 | Registry roots reload from the wrong JSON key; previews use the wrong mode | 12 |
| B14 | P2 | Delete-after-trigger posts a message with no handler | 16 |
| B15 | P2 | Device removal requires querying a volume that has already disappeared | 16 |
| B16 | P2 | Disabling periodicity leaves the old periodic setting active | 16 |
| B17 | P2 | Archive contents accumulate across multiple destinations | 14 |
| B18 | P2 | Missing archive DLL export is called through a null pointer | 14 |
| B19 | P2 | Updater threads outlive services, Core and UI | 15 |
| B20 | P2 | HTTP memory reads stop after one chunk | 15 |
| B21 | P2 | Process actions ignore ShellExecute failure | 16 |
| B22 | P2 | Power actions pass force flags as the shutdown reason | 16 |
| B23 | P2 | Cancelling schedule editing retains changes to the live schedule | 16 |
| B24 | P2 | Rich-edit text conversion confuses UTF-16 characters and byte capacity | 16 |
| B25 | P2 | Unix seconds truncate to 32 bits; pre-epoch conversion underflows | 10 |
| B26 | P1 | Incremental copy omits older files in new destinations and ignores changed lengths | 13 |
| B27 | P1 | Folder copy is a no-op, dropping nested and empty directories | 13 |
| B28 | P2 | List control initialization dereferences an unavailable header | 16 |

Compatibility: preserve persisted JSON keys and readable schedules. Source remains
C++11/v120 and Windows Vista x64 compatible. Local v143 validation does not qualify
Vista or the absent compatible x64 archive DLL. Original reproductions are in the
ignored build/bug-audit results; durable regression coverage belongs in tests/.

Implementation checkpoint: plans 08 through 16 are complete, with regression
coverage and lowercase commits. B25 was discovered while implementing plan 10;
B26 and B27 surfaced in plan 13's copy regressions, and B28 in plan 16's hidden UI
regressions. Archive output uses independent state per destination; updater workers
are owned and joined; event/edit/action results are regression-covered. Real
archive-DLL compression, live update workflows, physical device notifications,
interactive UI/power actions and Vista/v120 remain qualification work. The broader
semantic Google-style migration remains tracked separately in plan 05.
