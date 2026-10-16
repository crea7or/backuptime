# Plan 48: phase 1 implementation and local probes

Status: complete (engineering portion; parent phase 1 qualification pending plan 49).

Parent: plan 47. Dependencies: plan 47.

## Scope

Implement headless ownership and revision contracts, strict ownership metadata serialization, native Windows token identity, local named-pipe security/authentication and enrollment readiness rules. Inventory UI/global coupling and add a read-only platform capability probe. Add native and deterministic regressions and build independent headless projects in Debug/Release. This is the engineering portion of phase 1; plan 49 remains the release gate. No service/task/user installation or credential storage in automated tests.

## Regression and validation gates

Own versus foreign owners across every operation; enabled elevated admin versus filtered/restricted tokens; forged identity/owner fields; malformed metadata and revision overflow; real pipe authentication and impersonation cleanup; owner-scoped pipe DACLs; enrollment context/network/EFS rules; read-only Task Scheduler/SCM/device API probe.

Use disposable fixtures only. Keep native account/provider qualification distinct
from synthetic or current-token tests. Record exact commands, logs and limitations.
Stage only this plan's intended files, run formatting and staged diff checks, and
make a lowercase completion commit. Never mark a parent phase complete while its
required qualification evidence remains pending.

## Implementation

Added BackUp.Contracts and BackUp.ServiceFoundation static-library projects and a
standalone x64 service_boundary console test project to BackUp.sln. They build
without the MFC PCH, app resources or global Core. Release uses static CRT. The
running application remains on its legacy execution path until later cutover.

Implemented canonical owner/stable-ID metadata, exact int64 JSON revisions,
owner/admin operation checks, explicit create-for-owner, immutable ownership and
revision conflict/overflow handling. Malformed or forged metadata cannot partially
publish output. Added token-derived SID/admin identity, invalid-token/pipe failure
handling, checked native errors, restricted-token rules, scoped pipe impersonation
and exact local pipe security. Added enrollment readiness and coordinator lifecycle
policies plus read-only SCM/Task Scheduler/device API probes.

docs/service-boundaries.md inventories existing global/UI dependencies and
documents which boundaries are implemented versus still planned. Plans 49-57
separately track qualification and phases 2-9. scripts/qualify-service.ps1 collects
unique hashed native reports without accounts/tasks/services/credentials changes.
Its qualification gate stays pending and fails when required evidence is absent;
regressions verify that it cannot claim unattended/multi-user success from a local
API probe. This implements the user's choice to prepare the harness with VM
qualification pending. Plan 49 owns the additional VM-only fixture/drivers.

## Validation

- Full v143 x64 Debug/Release application and headless builds/regressions pass:
  build/p48-full-{debug,release}.log.
- Final focused Debug/Release pass 222 checks, including real current/restricted
  tokens, native error preservation, exact DACL principals/masks, exclusive local
  pipe exchange, invalid/nested impersonation and restoration. Logs:
  build/p48-final-{debug,release}.log. The harness provenance/pending-gate tests
  pass in both configurations.
- Twenty serial headless/pipe repetitions per configuration passed before the
  final native-error assertion addition (build/p48-*-repeat-*.log).
- All 274 tracked C/C++ files pass formatting. New project XML, PowerShell syntax
  and staged whitespace checks pass. The standalone test executable is checked
  for AMD64/PE32+/subsystem 10.00.
- This development-host token is non-elevated. SCM/Task Scheduler connectivity
  and notification registration/unregistration returned success. These are
  feasibility observations only; actual two-account/elevated/logged-off/LocalService
  task/provider qualification remains pending in plan 49. Existing symbolic-link
  privilege and native archive-DLL/provider qualification limits remain unchanged.

Commit: add phase one service ownership and identity foundation.
