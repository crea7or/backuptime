# Plan 50: phase 2 domain extraction

Status: complete (phase 2 engineering). Plan 49 VM qualification remains pending.

Parent: plan 47. Engineering dependency: completed plan 48. The user explicitly
authorized phase 2 while plan 49 remains pending disposable VM qualification;
that qualification remains a release/cutover gate.

## Scope

Extract schedule/action/event/folder/filter models, JSON/clone/validation and stable ownership IDs into BackUp.Domain. Move Edit/GetImage/GetListDispInfo/list observer handling into UI adapters. Preserve existing JSON action keys and ordering, with explicit legacy import instead of inventing missing owners.

## Implementation

- BackUp.Domain is a standard C++17 static library with no MFC, Windows headers,
  Core, resources or implicit current-time/account lookup. Its tagged Definition
  values represent all nine actions, three events, three folders, filters and
  schedules; nested collections own independent values and retain order.
- The domain JSON codec preserves legacy fields and optional-field absence.
  It validates scalar types/ranges/UTF-8, calendar/periodicity/progress rules,
  child type membership and Sync cardinality. Mutations and loads stage complete
  candidates; failures preserve the previous value. Membership is checked before
  descent so hostile recursive schedules cannot cause unbounded model recursion.
- Legacy MFC classes remain execution/editor compatibility facades until phases
  3 and 7. AbstractContainer imports/exports their configuration through the
  domain codec; picojson::ValidateEntryFields forwards to shared pure validation.
  Existing option getters/setters and field projection retain legacy defaults.
  These facades are not linked into the headless domain target.
- Edit/editor seams, image/list presentation and list container helpers moved to
  ui/model_adapters.cpp. ui/entry_state.h owns observer row state; deep copies
  detach observers while draft assignment preserves the existing destination row.
- OwnedSchedule has an explicit versioned envelope with strict identity metadata,
  immutable owner/schedule ID, revisions and caller-supplied unique action IDs
  paired with configuration order. Import binds the authenticated owner (or an
  explicit elevated-admin owner selection) and disables schedules for subsequent
  migration/enrollment review. Legacy loads never invent IDs or ownership; account
  and privilege metadata cannot be smuggled inside configuration fields.
- Owner enforcement reuses the tested contracts. Service storage, authenticated
  IPC, enrollment checks before enabling/running and actual UI owner views remain
  their later phases; phase 2 installs nothing and migrates no user data.

## Regression evidence

The independent hand-authored
tests/fixtures/domain-legacy.json covers every factory type and option families;
headless tests exercise round trips, deep copies, atomic rejection, schema limits,
explicit import, ownership/revisions and action IDs. Desktop adapter tests run in
the scheduling suite alongside existing model/editor/native safety regressions.
scripts/test-domain.ps1 builds/runs only the headless target without the desktop;
scripts/test.ps1 -DomainOnly and default full runs include domain checks.

## Completed validation

- scripts/test.ps1 -Configuration Debug and -Configuration Release pass complete
  solution builds, 206 headless domain checks, 36 desktop bridge/parity checks,
  all existing model/editor/native regression groups and the 222 phase 1 boundary
  checks. Final logs: build/p50-final-debug.log and build/p50-final-release.log.
- scripts/test-domain.ps1 -Configuration Debug independently builds only Contracts,
  Domain and domain_tests and passes 206 checks without desktop initialization.
  Log: build/p50-standalone-domain-debug.log. The new -DomainOnly entry point also
  passes (build/p50-domain-only.log).
- scripts/format.ps1 -Check passes all 284 tracked C/C++ files; changed project XML
  and PowerShell scripts parse, and whitespace checks pass. The ordinary solution
  workflow still verifies the application's AMD64/PE32+/subsystem 10.00 baseline.
- The final loader avoids copying unchecked JSON subtrees before type/shape
  validation. Regression checks cover reserved privilege/identity fields, atomic
  failed mutations/updates, paired action IDs during reorder, immutable schedule
  IDs and revision exhaustion. Calendar and UTF-8 validation are checked against
  legacy Win32 conversions at the bounds and malformed encodings.
- Plan 49 remains unchanged and pending a disposable VM. No accounts, service or
  credentialed tasks were installed. Real elevated/two-account/logged-off/SCM/
  task/provider and x64 archive-DLL qualification remain pending; native symbolic
  link fixture cases were skipped because this host lacks privilege (Win32 1314).
  No service cutover, live migration or UI owner visibility is claimed here.

Commit: extract headless domain models and isolate ui adapters.

## Regression and validation gates

Existing model/editor suites; independent legacy JSON fixtures; deep clone/direct copy/assignment; ownership and SID changes; headless domain build without MFC/global Core or resources.

Use disposable fixtures only. Keep native account/provider qualification distinct
from synthetic or current-token tests. Record exact commands, logs and limitations.
Stage only this plan's intended files, run formatting and staged diff checks, and
make a lowercase completion commit. Never mark a parent phase complete while its
required qualification evidence remains pending.
