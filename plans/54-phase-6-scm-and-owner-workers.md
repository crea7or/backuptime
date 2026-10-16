# Plan 54: phase 6 SCM host and owner workers

Status: pending phase 5.

Parent: plan 47. Dependencies: plan 53 and plan 49 evidence.

## Scope

Implement SCM host, enrolled on-demand owner workers and authenticated owner-session UI actions. Validate task principal/executable and worker identity; fail closed on credential/profile/network errors. Bound interactive requests and restrict broker power capabilities. No arbitrary execution under broker privileges.

## Regression and validation gates

Boot/logoff without UI; local/domain account matrix; HKCU/environment/EFS/UNC cases; interactive deadline/cancel; session selection; process/power restrictions; stop during transfer/archive/prompt; validate real x64 archive DLL separately.

Use disposable fixtures only. Keep native account/provider qualification distinct
from synthetic or current-token tests. Record exact commands, logs and limitations.
Stage only this plan's intended files, run formatting and staged diff checks, and
make a lowercase completion commit. Never mark a parent phase complete while its
required qualification evidence remains pending.
