# Plan 55: phase 7 MFC service client

Status: pending phase 6.

Parent: plan 47. Dependencies: plan 54.

## Scope

Replace UI-local scheduling/execution with service DTOs/client calls. Keep local editor drafts until revision-checked acceptance. Add administrator Owner column/filter across schedule/job/history views; ordinary users receive only their own data. UI closing/restarting must not stop work or launch a local fallback scheduler.

## Regression and validation gates

Hidden dialogs with fake service; own-only and administrator views; offline/conflicting/failed saves; reconnect snapshot; no stale owner caches; closing/reopening UI during work; bilingual resources/help.

Use disposable fixtures only. Keep native account/provider qualification distinct
from synthetic or current-token tests. Record exact commands, logs and limitations.
Stage only this plan's intended files, run formatting and staged diff checks, and
make a lowercase completion commit. Never mark a parent phase complete while its
required qualification evidence remains pending.
