# Plan 54: phase 6 SCM host and owner workers

Status: engineering complete; VM qualification remains pending in plan 49.

Parent: plan 47. Dependencies: plan 53 engineering complete. Plan 49 evidence remains a deployment/qualification gate.

## Scope

Implement SCM host, enrolled on-demand owner workers and authenticated owner-session UI actions. Validate task principal/executable and worker identity; fail closed on credential/profile/network errors. Bound interactive requests and restrict broker power capabilities. No arbitrary execution under broker privileges.

## Implementation decisions

- Continue engineering under the established pending-VM boundary. Build SCM,
  owner-worker and session-agent executables, without registering or starting a
  service/task or changing accounts/credentials on this host.
- The broker runs as LocalService plus its service SID (or an explicitly
  configured non-system dedicated account). Require protected installed binaries,
  configuration/store and enrolled task definitions. No LocalSystem fallback.
- Use existing on-demand owner tasks with fixed executable/argument templates,
  least-privilege principals and no independent triggers. Revalidate task policy
  before launch/recovery; never pass paths/commands or passwords through task args.
- Pin/authenticate the connecting process, primary owner token and image, not just
  a caller-supplied SID/PID. Bind per-job random capabilities to the accepted
  snapshot and task instance. All native file/profile/environment/process effects
  execute inside the verified owner worker, sharing the cross-process lease.
- Provide a separate authenticated owner-session agent for bounded message/sound
  requests. Choose one active matching session, never fan out or display on the
  service desktop. Offline, timeout, cancellation and lost agents fail explicitly.
- Disable broker power by default. Any enabled grant binds owner, schedule,
  revision, action ID and exact action definition. Persist a single-use intent
  before invoking a restricted native power backend; uncertain requests never
  replay automatically.
- Keep SCM control callbacks short, maintain pending checkpoints during startup/
  shutdown, reject admission before draining and report success only after worker
  termination and durable outcome publication. Recover old validated task
  instances without replaying accepted jobs. Native qualification stays separate.

## Completed implementation

- Added BackUp.Service, BackUp.Worker and BackUp.Session x64 executables plus a
  shared headless service-runtime library. SCM startup/shutdown uses bounded
  pending checkpoints, fast signal-only control handlers, admission rejection and
  worker draining. An unverified drain never reports a graceful stopped state.
- Implemented protected configuration/path/task validation, restricted service-SID
  policy and owner-task launch/recovery. Private IPC pins native process identity,
  primary token, image and session and binds a cryptographic capability to one
  accepted job. Worker termination requires both task and pinned-process evidence.
- Owner workers execute the existing engine under their own identity, profile and
  shared execution lease. Cancellation continues independently of action execution;
  profile, launch, process, transport and runtime failures produce explicit results.
  Private traffic remains available while the coordinator joins cancelled workers.
- Added bounded owner-session message/sound delivery with stable delivery IDs,
  active-session selection and checked cancellation/deadlines. No broker UI or
  arbitrary command execution is exposed. Process actions use an owned child job.
- Added disabled-by-default exact-definition power grants and schema 3 durable
  single-use power intents, retaining version 1/2 reads. Admission commits before
  the native backend, then rechecks cancellation, deadline and worker lifetime;
  restart never replays an uncertain power effect.
- Exposed owner-scoped cached readiness through existing authorized IPC snapshots.
  Updated architecture, host configuration/provisioning and coverage documentation.
  Task registration/credential enrollment remains installer work in phase 8;
  per-file UI reporting and desktop cutover remain later phases.
- Added scripts/test-host.ps1 and -HostOnly, with eleven focused regression groups:
  task/config/ACL policy, worker capability/identity/lifetime, session routing,
  power grants/atomic admission, native leased Sync/profile failures, stop during
  Sync/pause/prompt, owner/admin readiness isolation, owner/session adapters,
  SCM lifecycle/checkpoints, crash-after-intent recovery and native peer pinning.
  Preserved query-only token authentication and separate missing-query-right denial
  coverage in the foundation suite.

## Validation

- Final `scripts/test.ps1 -Configuration Debug` and `-Configuration Release`
  passed all v143/x64 solution builds and regression suites. Logs:
  build/p54-final-debug.log and build/p54-final-release.log. Each configuration
  passed 407 host checks across eleven groups, 581 IPC checks, 837 coordinator
  checks and 224 service-boundary checks, plus the existing domain, engine and
  desktop regression groups. Build scripts verify AMD64/PE32+/subsystem 10.00.
- `scripts/format.ps1 -Check` passed all 346 tracked C/C++ files
  (build/p54-format-check.log). Changed PowerShell and project/property XML parsed
  successfully. Release service, worker, session and host-test executables have
  no MFC/ATL imports (build/p54-host-dependencies.log). Staged whitespace checks pass.
- Tests stayed under build/tests with synthetic owners/mock tasks and effects,
  current-token native pipes, disposable native file fixtures and owned children.
  No real service/task/account/credential/autorun installation, ProgramData ACL
  change, power operation or live user backup ran. Existing privileged symlink
  fixtures remain unavailable on this host.
- Plan 49 is unchanged and pending. Actual installed SCM/task/account behavior,
  boot/logoff, restricted service-SID permissions, worker query grants,
  profile/HKCU/environment/EFS/UNC, active-session switching, native provider/COM
  timing, notification teardown, hardware power and the real x64 archive DLL
  require disposable-VM/provider qualification before deployment. Local native
  compilation and mocked/current-token tests do not establish those outcomes.

Completion commit: `implement scm hosting and owner worker execution`.

## Regression and validation gates

Boot/logoff without UI; local/domain account matrix; HKCU/environment/EFS/UNC cases; interactive deadline/cancel; session selection; process/power restrictions; stop during transfer/archive/prompt; validate real x64 archive DLL separately.

Use disposable fixtures only. Keep native account/provider qualification distinct
from synthetic or current-token tests. Record exact commands, logs and limitations.
Stage only this plan's intended files, run formatting and staged diff checks, and
make a lowercase completion commit. Never mark a parent phase complete while its
required qualification evidence remains pending.
