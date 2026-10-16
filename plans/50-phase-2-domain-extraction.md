# Plan 50: phase 2 domain extraction

Status: pending phase 1 qualification.

Parent: plan 47. Dependencies: plans 48 and 49.

## Scope

Extract schedule/action/event/folder/filter models, JSON/clone/validation and stable ownership IDs into BackUp.Domain. Move Edit/GetImage/GetListDispInfo/list observer handling into UI adapters. Preserve existing JSON action keys and ordering, with explicit legacy import instead of inventing missing owners.

## Regression and validation gates

Existing model/editor suites; independent legacy JSON fixtures; deep clone/direct copy/assignment; ownership and SID changes; headless domain build without MFC/global Core or resources.

Use disposable fixtures only. Keep native account/provider qualification distinct
from synthetic or current-token tests. Record exact commands, logs and limitations.
Stage only this plan's intended files, run formatting and staged diff checks, and
make a lowercase completion commit. Never mark a parent phase complete while its
required qualification evidence remains pending.
