# MFC service client

BackUp.exe now starts in service-client mode. It loads the existing per-user
language, window/tray and presentation settings and action/event editor catalogs.
UI startup registration uses only HKCU, separately from service startup; legacy
machine startup registration is left to explicit migration.
It does not load, migrate or overwrite legacy schedules.json/messages.json, enable
shutdown privileges, register device notifications, evaluate events, admit jobs or
execute actions. The legacy execution adapters remain linked for compatibility
and isolated regression fixtures; client-mode job admission is explicitly denied.

The service and owner tasks must be provisioned separately. If the service is
missing, stopped or cannot be authenticated, the UI displays a disconnected state
with empty lists and disabled service mutations. There is no local scheduling or
privileged execution fallback. This phase installs nothing and does not migrate
legacy data. Enrollment, migration and deployment are plan 56; plan 49's real
Windows qualification remains pending.

## Connection and snapshots

client/service_client owns a single cancellable transport thread. It exchanges
version 1 contracts through the existing pipe client, which pins the SCM service
process before sending request bytes and requires RUNNING. No HWND, Core model,
list observer or editor is used on the transport thread. The UI polls immutable
values; cancelling and joining this thread closes client I/O only.

Each refresh obtains hello identity/access/epoch, then bounded captured pages for
schedules, jobs and history. Every page, row identity, owner scope, result action
identity, count and offset is checked before publication. A failed refresh clears
all visible data. An administrator's owner filter is sent on all three requests;
ordinary users receive only their own records. Administrators see Owner columns
in every list, using the validated task principal name when available plus its
authoritative SID, and an All owners choice. Unresolved/unenrolled owners show the
SID. Names come from the existing protected-task readiness cache; rendering and
refresh never start an additional network account-name lookup. Counts never combine hidden owners.

Completed snapshots are explicitly released using their actor/access/command/
filter-bound cursor. This frees the server's bounded capture budget for recurring
refreshes without weakening retry/expiry rules for other clients. Interrupted
captures still expire after 30 seconds. Views refresh about every 2.5 seconds;
refreshes never overlap, and an entire failed capture is discarded.

Identity or administrator-mode changes discard previous snapshots, owner filter
choices, pending commands and drafts. A failed foreign filter after a downgrade
publishes no rows before the client refreshes the new ordinary view. Modal editors
hold independent copies because Windows pumps timers while an editor is open;
an identity change cannot free their storage or publish the old identity's draft.

## Editing and mutations

Schedules are edited using the existing schedule/action/event/folder/filter
dialogs on local copies. New schedules default to disabled. Updating a schedule
sends its immutable service ID, expected revision and action-origin IDs. Reordering
preserves origins; copied/new actions receive new identities. Configuration JSON
retains its existing keys; editor-only origins never become legacy JSON fields.

The authoritative list changes only after service acceptance and a fresh snapshot.
Failed/offline/conflicting saves retain the draft. Resume draft reopens it; after
a revision conflict, rebasing onto the displayed service revision requires an
explicit confirmation and another editor review. Discard draft is explicit.
Cancelling a reopened editor keeps the previous retained draft. Closing the UI
discards unsaved in-memory drafts and never claims they were persisted.

A possibly committed request retains its exact random request ID, body and epoch.
Retry request sends that same envelope after rechecking service identity. It does
not invent a replacement run/save command. Request expiry requires inspecting the
current service state and a new explicit decision. New mutations and owner-filter
changes stay disabled while an uncertain command is pending. Durable service
receipts resolve a lost reply without repeating execution. Pending requests are
in-memory only; after restarting the UI, inspect fresh service state before
deciding to run or save again.

Copy schedule creates a new caller-owned schedule with fresh action IDs. Run all
visible schedules queues active schedules in the current authorized owner filter,
with one request per schedule; a failed or uncertain result stops the remaining
queue without replay. Run now submits one service run; Cancel job submits a cancellation for the selected
accepted job. Delete is revision checked. Closing or restarting the client never
cancels, joins or deletes service work. The separate authenticated session agent
from phase 6 handles owner-session prompts/audio; its provisioning is installer
work and the main UI does not impersonate that agent.

## Progress and history

Authenticated worker cancellation heartbeats can include one bounded latest
native report (action index, event code, source/target, stage and native error).
The broker validates the pinned worker and snapshot-relative index before caching
it. Authorized get_job/jobs replies include that value only after owner filtering;
captured job pages retain consistent progress values. The job list presents the
latest action/file and terminal native failure path/stage/error.

Live reports are sampled presentation data, not durable execution authority or a
complete per-file archive. They do not advance backup progress, change accepted
configuration or permit effects. Terminal outcomes/progress and bounded owner
history remain service-owned and durable. Worker exit/restart can remove the live
report while retaining the accepted/terminal job record.

## Validation

scripts/test.ps1 -ClientOnly runs hidden native dialog resources against an
isolated fake service. The full suite also exercises the client model against the
real authorized dispatcher and disposable coordinator store, worker reporting,
startup preservation and existing editor/application tests. All file fixtures
remain under build/tests and external execution is mocked.

These checks do not qualify installed SCM connections, real separate-account
ACLs, elevation/session transitions, boot/logoff, credential provisioning,
network/EFS providers or the actual x64 archive DLL. Plan 49 remains pending.
