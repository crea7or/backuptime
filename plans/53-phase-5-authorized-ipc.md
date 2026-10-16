# Plan 53: phase 5 authorized IPC

Status: complete (phase 5 engineering). Plan 49 VM qualification remains pending.

Parent: plan 47. Dependencies: plan 52.

## Scope

Build bounded asynchronous pipe server/client on the foundation identity and ACL rules. Implement version/framing/schema limits, per-command ownership authorization, revision conflicts, durable request deduplication, paged owner-scoped snapshots/logs and reconnect cursors.

## Implementation decisions

- Add a headless IPC library and independent native regression harness. Keep the
  desktop scheduler and plan 49 qualification unchanged; no endpoint is installed
  persistently, and no accounts/services/credentialed tasks are created.
- Use local byte pipes, overlapped connect/read/write, exclusive first-instance
  creation, explicit DACLs excluding client instance-creation rights, four
  default/eight maximum connections, bounded dispatch and per-frame deadlines. Derive identity from the
  latest client message and revert before enqueueing coordinator work. The client
  verifies a pinned trusted server process or the configured SCM service PID
  before sending any request; it never accepts an arbitrary pipe server by name.
- Frame strict UTF-8 JSON with a four-byte little-endian length and 1 MiB ceiling.
  Reject duplicates, invalid Unicode/NUL, excess depth/nodes, unknown commands,
  versions and fields. Identity/administrator flags never come from wire input.
- Persist mutation receipts and owner-scoped audit/change metadata atomically
  with configuration/run/cancel changes in the coordinator envelope. Deduplicate
  by actor SID/request ID/epoch and SHA-256 canonical request digest. A changed
  request or privilege context cannot reuse a cached response. Receipt capacity
  rotates a durable epoch without applying the triggering command; old requests
  then fail explicitly as expired and require reconciliation, not automatic replay.
- Paged snapshots and chunked exports retain captured authorized values. Bind
  opaque cursors to the caller SID/access level and command/filter, impose memory,
  count and lifetime limits, and reauthenticate every page/poll. Subscription
  cursors track owner-local journal positions, including retention gaps; another
  owner's changes must produce no ordinary-user records, counts or notifications.

## Implementation and regression evidence

- Added BackUp.Ipc, version 1 contract codec, server/client transport and
  coordinator-thread dispatcher. All fourteen commands enforce strict schema and
  owner/admin visibility. Create/update retain server-controlled ownership and
  action IDs, expected revisions and coordinator-owned runtime progress.
- Coordinator envelope version 2 reads version 1 and atomically upgrades its
  request epoch. Mutations and durable replay receipts publish together. Bounded
  owner-scoped audit/change metadata shares that transaction, rather than relying
  on an independently published history store to decide whether a command ran.
  Any later detailed archival log store remains separately bounded/authorized.
- Snapshots/exports are consistent and bounded; owner-local subscriptions detect
  retention gaps/restart and cannot reuse a cursor across caller/access modes.
  Exact request retries survive target deletion, revision changes and completed
  jobs. A full receipt ledger rotates its epoch without applying the new request.
- Nine groups in tests/ipc/main.cpp cover codecs/schema/Unicode limits; every
  command's ownership/revisions/spoof rejection; snapshots/export/subscriptions;
  durable mutation replay; storage faults/legacy upgrade/corrupt ledger/capacity;
  native authentication/reconnect/deadlines/shutdown; fragmented/oversized/slow
  clients; wrong-process trust, bounded queue/cancellation/poll fairness; actual
  child-process death after commitment and before response. Worker effects stay
  mocked. Coordinator enrollment callbacks cannot reenter mutations.
- Abandoned envelopes consume the Poll batch budget so disconnect churn cannot
  monopolize scheduling. Pending overlapped I/O is cancelled/drained before its
  buffers/events are released; slow readers never force a blocking pipe flush.
- Added scripts/test-ipc.ps1 and -IpcOnly; default full runs include these groups.
  Updated AGENTS.md, README, tests/coverage.md and docs/authorized-ipc.md, including
  the exact command fields, durable retry/expiry rules and host trust obligations.

## Validation

- Final `scripts/test.ps1 -Configuration Debug` and `-Configuration Release`
  passed all v143/x64 application/headless/contract/desktop regression suites.
  Logs: build/p53-final-debug.log and build/p53-final-release.log. Each final IPC
  run passed 581 checks across nine groups; the existing coordinator suite passed
  837 checks across eleven groups. Native executable checks retain AMD64/PE32+/
  subsystem 10.00. Earlier independent `scripts/test-ipc.ps1 -Configuration Debug`
  builds/runs also passed; full builds include the standalone project.
- `scripts/format.ps1 -Check` passed all 332 tracked C/C++ files
  (build/p53-format-check.log). Changed PowerShell scripts and project/property XML
  parsed successfully. Release ipc_tests.exe has no MFC/ATL imports
  (build/p53-ipc-dependencies.log). Staged whitespace checks pass.
- Test data stayed under build/tests with synthetic owner SIDs, current-token
  native pipes and owned child processes. No service/task/account installation,
  credentials, ProgramData ACL change, desktop cutover or live user backup ran.
  Plan 49 is unchanged and pending. Positive installed-SCM PID verification,
  distinct-account ACL/impersonation, enrollment/logoff/session/provider behavior,
  physical power-loss durability and the actual x64 archive DLL remain separate
  qualification gates. Missing-service rejection and trusted-process verification
  are locally covered; they do not qualify the installed-service success path.
  Existing privileged symlink cases still report skipped on Win32 1314.

Completion commit: `implement authorized ipc and durable request replay`.

## Regression and validation gates

Fragmentation/oversize/unknown versions; actor spoofing and foreign IDs on every command; administrator all-owner view; no cross-owner history/count/subscription leaks; duplicate reconnect commands; slow clients; cancellation and impersonation cleanup.

Use disposable fixtures only. Keep native account/provider qualification distinct
from synthetic or current-token tests. Record exact commands, logs and limitations.
Stage only this plan's intended files, run formatting and staged diff checks, and
make a lowercase completion commit. Never mark a parent phase complete while its
required qualification evidence remains pending.
