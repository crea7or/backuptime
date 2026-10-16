# Plan 56: phase 8 migration and deployment

Status: pending phase 7.

Parent: plan 47. Dependencies: plan 55.

## Scope

Implement explicit owner-bound legacy import/export, preserved migration snapshots and machine-wide execution-owner cutover. Build elevated install/upgrade/uninstall with protected binary/task/store ACLs and protocol compatibility. Separate UI startup from service startup and keep updater replacement behind the installer.

## Regression and validation gates

Disposable multi-user migration; malformed ownership; crashes at cutover; never two schedulers; rollback and protocol mismatch; preserved backup payloads/options/order; uninstall retains user data by default.

Use disposable fixtures only. Keep native account/provider qualification distinct
from synthetic or current-token tests. Record exact commands, logs and limitations.
Stage only this plan's intended files, run formatting and staged diff checks, and
make a lowercase completion commit. Never mark a parent phase complete while its
required qualification evidence remains pending.
