# Authorized coordinator IPC

Phase 5 adds BackUp.Ipc, contracts/ipc.* and the coordinator request ledger. The
library is independent of MFC/Core/resources. It is not installed or connected
to the desktop scheduler yet. SCM hosting/enrolled execution is phase 6; the MFC
client and removal of local scheduling is phase 7. Plan 49 qualification stays
pending.

## Host and transport

Construct Coordinator and IpcDispatcher on the coordination thread. Start a
PipeServer with an explicit local pipe name and broker/client SIDs. Call Poll
with a bounded batch between scheduling iterations. Start, Poll and Stop belong
to that same thread; transport threads move authenticated values only. Stop the
server before destroying its dispatcher/coordinator.

Pipe names must begin with `\\.\pipe\` and have an ASCII alphanumeric, dot,
underscore or hyphen suffix (200 characters maximum). Remote clients are rejected.
The first instance is exclusive; creation fails if another endpoint already owns
the name. DACL construction reuses the foundation's protected explicit ACL:
System, Administrators and the broker have full control; the configured client
principal gets data/attribute/synchronization rights without instance creation.
The phase 6 host must supply its real broker SID and the intended local-client
principal, for example Authenticated Users, rather than inferring them from a
request. The descriptor does not change any machine registration or account.

There are four connections by default, at most eight, and at most sixteen queued
requests. Every connected frame/read/dispatch wait/reply shares a deadline:
5 seconds by default, configurable from 100 ms to 30 seconds. Idle or partial
readers cannot hold an instance indefinitely. A full queue returns busy.
Overlapped connect/read/write operations use owned events and cancel/drain pending
I/O before releasing buffers or OVERLAPPED storage. Stop never flushes a pipe.

After reading each complete frame the transport obtains that message's Windows
token identity and reverts impersonation before enqueueing. The dispatcher never
accepts caller SID or administrator authority from JSON. File/action execution
still requires a separate trusted owner worker; pipe impersonation is only for
authentication.

PipeClient::Call is a blocking cancellable exchange using overlapped I/O; the
phase 7 UI must invoke it from an owned background worker. It opens a fresh
connection for each request. It accepts
exactly one configured trust source: an SCM service name, or an already verified
process HANDLE. It compares the pipe's server PID with the running SCM service
PID, pins the process and rechecks both identities before sending any bytes.
It holds that pin through the exchange. The process-HANDLE mode must never be
populated from an untrusted PID or a pipe-name lookup. A missing service, exited
process, mismatched PID or ambiguous trust configuration fails before transmission.
Clients request identification-level impersonation, not delegated execution.

## Protocol version 1

The frame starts with a four-byte unsigned little-endian payload length, from 1
through 1,048,576 bytes. The payload is one strict UTF-8 JSON object:

```json
{"version":1,"request_id":"a3e902b0-e397-4f02-a6ed-32b7999ef6ef","command":"hello","body":{}}
```

Responses replace command with status and retain the correlated request_id.
Malformed envelopes may produce an empty response ID; malformed lengths disconnect.
JSON has a 16-level container limit, 65,536 child-value limit, 256-byte key limit,
and 256 KiB decoded string limit. Duplicate decoded keys, NUL, invalid UTF-8,
invalid surrogate escapes, trailing non-whitespace, unknown envelope/body fields,
wrong types, versions and commands are rejected. Generated responses obey the same
parser limits; an unrepresentable result returns item_too_large. Identifiers use
the existing stable GUID format. All scalar numbers in request bodies are integers.

| Command | Body fields | Result |
| --- | --- | --- |
| hello | none | Current request epoch, authenticated owner/admin mode, frame ceiling |
| list | Optional cursor, offset, limit, owner_sid, id | Captured authorized schedule envelopes |
| get | id | One authorized schedule envelope |
| create | epoch, definition | Server-generated schedule/action IDs, owner, revision 1 |
| create_for_owner | epoch, definition, owner_sid | Elevated admin only; explicit ready owner retained |
| update | epoch, id, expected_revision, definition, action_ids | Revision increment; stable owner/identity |
| remove | epoch, id, expected_revision | Durable schedule removal |
| run | epoch, id | Durable run intent; worker admission happens later |
| cancel | epoch, id (job ID) | Durable cancellation intent; completion is asynchronous |
| jobs | Optional cursor, offset, limit, owner_sid, id | Captured authorized job snapshots/results |
| get_job | id (job ID) | One authorized job snapshot/result |
| logs | Optional cursor, offset, limit, owner_sid, id | Captured authorized audit/change metadata |
| subscribe | Optional cursor, limit, owner_sid | Journal changes after a bounded owner-local cursor |
| export | Optional cursor, offset, limit, owner_sid, id | UTF-8 chunks of a captured authorized JSON array |

A definition is the phase 2 schedule model, preserving action options/order and
existing JSON keys. Creation assigns the authenticated caller as owner unless
create_for_owner explicitly selects a ready owner under elevated admin authority.
Existing action IDs in updates must already belong to that schedule; use an empty
string for a new action to receive a server-generated ID. Action-ID count and
uniqueness must match the actions. expected_revision is positive. Successful saves
cannot replace coordinator-owned activation/backup progress.

Ordinary users see only their own schedules, jobs and logs, including counts and
exports. Elevated administrators may query all owners or filter owner_sid; every
envelope/record retains its owner. Foreign and nonexistent IDs both return
not_found. Ownership never changes through update. Each page and poll authenticates
again; an elevation-mode change cannot reuse the former mode's cursor or receipt.

Statuses are ok, invalid, unsupported_version, unknown_command, not_found,
conflict, busy, unavailable, request_mismatch, request_expired, cursor_expired and
item_too_large. There are no raw pointers, window handles or UI list indices.

## Durable requests and ambiguous replies

Before a mutation, obtain hello's epoch. Generate one request ID for that intent
and retain its exact command/body/epoch across reconnect or restart. SHA-256 over
canonical JSON binds the receipt to its original payload. Requests are scoped
by authenticated actor SID and request ID; changing payload/command returns
request_mismatch. A different authentication mode cannot consume a prior receipt.

The coordinator publishes the configuration/run/cancel mutation, audit metadata
and successful receipt in one staged, checked write/flush/close/rename transaction.
Definitive rejected mutations also get a bounded receipt. Storage/unavailable
failures before commitment remain retryable with the same ID. A failure after
publication stops admission while retaining the receipt and committed intent.
After recovery the identical request returns the recorded result without repeating
effects, even if the schedule was subsequently changed/deleted or the job finished.

The version 2 coordinator envelope adds this ledger and reads version 1 stores.
Old stores receive an epoch in an atomic startup upgrade. At 1,024 receipts, a new
request rotates and persists an epoch and clears the ledger without applying that
request. Old-epoch requests return request_expired. Clients must reconcile current
authorized state; they must not silently replace the epoch/request ID and repeat
an uncertain command. Read commands do not consume durable receipt capacity.

An I/O timeout, cancellation or lost response is ambiguous once dispatch begins:
it does not undo a committed mutation. Disconnects detected while still queued and
expired queued envelopes are discarded. PipeClient does not automatically retry,
choose a new epoch, or claim that transport failure means the operation failed.

## Paging, export and subscriptions

Collection pages default to 16 rows with a maximum of 64 and a 768 KiB serialized
row budget per response. Oversized individual rows return item_too_large; use
chunked export for configuration values. Page responses include cursor, items,
count, next_offset and done. Retain the cursor and send next_offset. Repeating
an offset on that cursor reads the same captured values while live state changes.

Export offsets/counts refer to UTF-8 bytes. Chunk size defaults/maxes at 65,536
bytes and ends on a Unicode character boundary. Concatenate chunk fields until
done; next_offset advances the captured array and total_bytes describes that array.
A too-small limit to encode the next character or an offset inside a code point
is invalid. Exported envelopes are phase 2 owned definitions; legacy import and
desktop cutover remain later work.

Snapshot cursors are opaque, bound to actor SID, admin mode, command and filters.
They expire after 30 seconds or restart. At most eight snapshots, four per actor,
and 32 MiB of serialized captured content are retained. A fresh request at the
limit is busy; use its existing cursor or obtain a new snapshot after expiry.

The journal retains at most 1,024 records globally, 64 per owner, and 1,024 owner
sequence/epoch entries. Records contain owner/actor IDs, subject ID, native error,
minute and a command/job status code; request bodies and their file paths are
not copied into audit metadata. Owner-local sequences avoid exposing other
owners' activity counts. Full per-job paths/results remain inside authorized job
snapshots. Bounded audit metadata shares the atomic coordinator store, keeping
outcome and receipt publication consistent; a separate archival log store can
be added later without making it authoritative for request replay.

subscribe without a cursor establishes a current baseline. Later polls use the
returned cursor and get up to 64 retained visible changes (16 by default). A
foreign owner's changes produce no ordinary-user rows, counts or changed token.
Successful event pages advance positions; repeating an older cursor repeats the
same retained records, identified by stable record IDs/owner-local sequence.
Subscription cursors are bound to identity/mode/filter, expire after 30 seconds
or restart, and retain at most 64 states. Eviction, missing records or an owner
epoch/retention gap returns cursor_expired. Reconnect must then take a fresh
authorized snapshot and subscription. Consumers deduplicate stable event IDs.

## Verification boundary

scripts/test-ipc.ps1 independently builds/runs nine regression groups;
scripts/test.ps1 -IpcOnly selects it through the full build, and full test runs
include it. Tests use synthetic owner identities, current-token native pipes,
mock workers and disposable build/tests stores. Positive installed-SCM identity
verification remains a VM gate; local tests cover missing-service rejection and
trusted-process identity checks. They exercise crash-after-commit
replay in a child process; they do not qualify a running installed service,
real distinct-account ACLs, logoff, credentials/enrollment, owner network/EFS,
providers, physical power loss or the archive DLL. Those remain plan 49/later
phase gates.

Native references: [overlapped pipe I/O](https://learn.microsoft.com/en-us/windows/win32/ipc/named-pipe-server-using-overlapped-i-o),
[server process identity](https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-getnamedpipeserverprocessid),
[cancellation lifetime](https://learn.microsoft.com/en-us/windows/win32/api/ioapiset/nf-ioapiset-cancelioex),
[nonblocking peeks on asynchronous handles](https://learn.microsoft.com/en-us/windows/win32/api/namedpipeapi/nf-namedpipeapi-peeknamedpipe),
[CNG hash allocation](https://learn.microsoft.com/en-us/windows/win32/api/bcrypt/nf-bcrypt-bcryptcreatehash).

Phase 6 adds optional owner_status metadata to hello and captured list/jobs/log
pages; each query remains scoped to the authenticated view and uses cached task
facts. Its native component host uses schema 3 state and a separate private owner
endpoint. See [Service host and owner execution](service-host.md). Public clients
still require SCM RUNNING; private owner/session clients may drain the same
verified process in STOP_PENDING. The phase 7 [MFC client](service-client.md) consumes this API. Service/task
installation, legacy migration and VM qualification remain pending.

Phase 7 adds optional `release: true` to list/jobs/logs/export reads. It requires
the existing cursor and identical actor/access mode, command and owner/ID filters,
without offset/limit. Success returns `{ "released": true }`; the cursor then
expires. This explicit operation frees captured-page budget; existing completed
pages retain their original repeat/expiry behavior until release. Jobs/get_job
may include an optional bounded `live` report from the authenticated owner worker.
It is captured consistently with each job snapshot and never bypasses ownership.
