# Legacy migration

`BackUp.Migrate.exe` runs as the importing user. It is a separate operator tool;
the desktop remains a service client and never falls back to a local scheduler.
The service authenticates every request and assigns ownership from the caller's
Windows identity. An administrator importing for another account must select its
SID and confirm it explicitly. A path, alias or embedded JSON never supplies
authority. Imported schedules start disabled; their original `active` settings
remain in the preserved source snapshot.

## Import and explicit reconciliation

After the installed service is available, use a local journal location:

```powershell
BackUp.Migrate.exe --import "C:\selected\Schedules.json" --journal "C:\private\migration"
BackUp.Migrate.exe --import "C:\selected\other-user.json" --journal "C:\private\migration" --owner S-1-5-21-100-200-300-1002 --confirm-owner
BackUp.Migrate.exe --resume "C:\private\migration\<bundle-id>\manifest.json"
```

The foreign-owner example requires an elevated administrator. These are operator
examples, not commands to execute on the development host. The source is opened
without following a link, denied concurrent writing/renaming, read as one bounded
snapshot and retained byte-for-byte in a new private bundle. Files with multiple
hard links are rejected. A flushed manifest binds its SHA-256, actor/elevation,
explicit owner, review requirements and exact request ID/body/epoch. The bundle
has a protected owner/System/Administrators ACL, is checked for foreign readers,
and stays pinned through file writes and submission. Source files are never
replaced; backup trees are never touched by migration.
Source hashing uses Windows 10's [BCryptHash API](https://learn.microsoft.com/en-us/windows/win32/api/bcrypt/nf-bcrypt-bcrypthash).

The service validates the whole collection, creates new schedule/action IDs and
publishes all imported schedules and the durable reply together. Action, event,
folder and filter order/options are retained; an ordered fresh ID batch also keeps
the imported collection's relative order in the service's ID-ordered store. Imports
do not require enrollment to preserve data, but cannot execute while disabled.
Review owner paths, mapped drives/UNC, HKCU/environment/EFS access, legacy process
or shell behavior, archive DLL/passwords, session agent and administrative power
grants before explicitly enabling schedules. Enrollment/readiness still gates
actual worker execution. Review does not qualify filesystem/provider behavior.

A failed connection can mean the import committed. Keep the bundle and use
`--resume`; it sends the saved envelope unchanged. Resume checks the current actor
and elevation, private journal, saved bytes, digest and payload. Its original path
is informational and is never reopened. An expired request is not resubmitted with
a new ID. Inspect the owner's current schedules before deciding on a new import.
Replies are recorded as new immutable result files. A malformed reply is uncertain,
not success. A partial bundle without a complete manifest is ineligible for resume.

The wire ceiling remains 1 MiB with 65,536 JSON nodes. Bounded local documents and
owner exports allow 16 MiB and 1,048,576 nodes; individual strings remain bounded
at 256 KiB and nesting at 16. There are at most 1,024 schedules. Online input that
does not fit one frame is refused whole, without splitting or partial sends.
Explicit offline deployment staging supports larger documents subject to the
16 MiB aggregate original-input and final-store limits. Inputs are never truncated.

## Export and rollback evidence

```powershell
BackUp.Migrate.exe --export --journal "C:\private\exports"
BackUp.Migrate.exe --export --journal "C:\private\exports" --owner S-1-5-21-100-200-300-1002 --confirm-owner
```

The tool reads one consistent, bounded, owner-filtered service snapshot and
releases its capture even after cancellation. A private bundle retains the service
snapshot, a compatible `legacy.json` with the historical `schedules` root, and
hash metadata. Cross-owner/mixed-owner rows are rejected before writing an export.
An administrator must export each owner explicitly. No credentials, process
tokens or execution grants are added to legacy JSON.

The elevated deployment workflow can use `--offline-export` with the same owner
and journal options after stopping/joining service work. It acquires the same
execution-owner gate and exclusive coordinator-store lock. Rollback exports
configuration, preserves backup payloads and never starts a monolithic scheduler
or automatically replays jobs.

## Offline cutover input

Deployment supplies a stable deployment UUID and an explicitly reviewed source
manifest. The only accepted form is:

```json
{"sources":[{"owner_sid":"S-1-5-21-100-200-300-1002","path":"C:\\selected\\Schedules.json","confirm_owner":true}]}
```

`--stage sources.json --deployment-id UUID` requires elevation and the fixed,
protected machine data root. It refuses an active execution/store owner, queued
triggers or uncertain accepted jobs. Every source is validated before any state
publication. Original JSON files and previous readable store bytes are retained
under a private `migration/<deployment-id>` bundle with a manifest and hashes;
all selected owners are then committed in one transaction. Import receipts bind
the deployment ID and complete owner/source digest. Explicit same-ID retry
reconciles committed results and cannot change an owner or duplicate schedules.
Incomplete/mismatched bundles fail closed and are retained for inspection.
Select one nonempty source list with one legacy collection per owner; duplicate
owner collections are refused instead of merging ambiguously.

No test installs services, registers credentialed tasks or changes real accounts.
Native tests use current-token private directories and synthetic trusted DTO
actors. Real multi-account/logged-off, account/provider and archive-DLL evidence
remains pending in plans 49/57. Deployment operations are tracked in plan 60.
