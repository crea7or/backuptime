# Plan 51: phase 3 headless engine

Status: pending phase 2.

Parent: plan 47. Dependencies: plan 50.

## Scope

Extract job execution and native file/archive adapters behind explicit log/progress/cancellation/runtime interfaces. Remove modal errors, UI localization and global Core from worker paths. Preserve native guard, staging, source safety, fidelity and cancellation policies.

## Regression and validation gates

All native file safety and archive mock groups in a headless runner; first failure stops chain; structured native diagnostics; live progress and shutdown ownership; Debug/Release and format.

Use disposable fixtures only. Keep native account/provider qualification distinct
from synthetic or current-token tests. Record exact commands, logs and limitations.
Stage only this plan's intended files, run formatting and staged diff checks, and
make a lowercase completion commit. Never mark a parent phase complete while its
required qualification evidence remains pending.
