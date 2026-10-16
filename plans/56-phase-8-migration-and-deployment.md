# Plan 56: phase 8 migration and deployment

Status: engineering complete through child plans 59 (migration) and 60 (deployment).
Runtime qualification remains pending in plans 49/57; this parent is not fully
qualified. No service/task/account/credential changes were made on this host.

Parent: plan 47. Dependencies: plan 55.

## Scope

Implement explicit owner-bound legacy import/export, preserved migration snapshots and machine-wide execution-owner cutover. Build elevated install/upgrade/uninstall with protected binary/task/store ACLs and protocol compatibility. Separate UI startup from service startup and keep updater replacement behind the installer.

The development host must not receive service/task/account/credential changes.
Implement the actual operations behind explicit elevated installer entry points;
exercise workflow effects through injected backends and disposable file fixtures.
Do not automatically resume a legacy scheduler or replay interrupted jobs during
rollback. Keep real account/provider and archive-DLL evidence in plans 49/57.

## Regression and validation gates

Disposable multi-user migration; malformed ownership; crashes at cutover; never two schedulers; rollback and protocol mismatch; preserved backup payloads/options/order; uninstall retains user data by default.

Use disposable fixtures only. Keep native account/provider qualification distinct
from synthetic or current-token tests. Record exact commands, logs and limitations.
Stage only this plan's intended files, run formatting and staged diff checks, and
make a lowercase completion commit. Never mark a parent phase complete while its
required qualification evidence remains pending.

Implemented owner-bound disabled import, explicit export, immutable private
snapshots and exact replay; protected fixed-root deployment, owner enrollment,
execution cutover, compatible build checks, stopped rollback and retained-data
uninstall. See child plans for logs/test counts and docs/migration.md and
docs/deployment.md for usage, recovery and qualification boundaries. Plan 49 stays
pending without modification; plan 57 carries the remaining release/VM evidence.
