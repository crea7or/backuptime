# Plan 52: phase 4 durable scheduling coordinator

Status: pending phase 3.

Parent: plan 47. Dependencies: plan 51.

## Scope

Implement authoritative schedule/event/admission state, immutable accepted jobs, atomic durable activation/one-shot transitions and interrupted-work policy. Own timer/device providers and global four-worker admission plus the cross-process cancellable file-action lease.

## Regression and validation gates

Fixed clock/device boundaries; rejected retry; crashes before/after intent publication; no silent replay of destructive chains; four-worker and cross-owner lease stress; cancellation and join.

Use disposable fixtures only. Keep native account/provider qualification distinct
from synthetic or current-token tests. Record exact commands, logs and limitations.
Stage only this plan's intended files, run formatting and staged diff checks, and
make a lowercase completion commit. Never mark a parent phase complete while its
required qualification evidence remains pending.
