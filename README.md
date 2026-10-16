# BackUpTime

A Unicode MFC backup scheduler targeting x64 Windows 10 and later. See [AGENTS.md](AGENTS.md)
for the source map and [plans](plans) for migration progress.

Build with Visual Studio 2022 (v143), a Windows 10 SDK and x64 MFC libraries:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/build.ps1 -Configuration Debug
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/build.ps1 -Configuration Release
```

Outputs and language resources go to `build/x64/Debug` and `build/x64/Release`.
The release uses static MFC/CRT; Debug needs matching debug runtime libraries.
`BackUp.Migrate.exe` provides explicit owner-bound legacy import/export; see
[migration instructions](docs/migration.md). Imports remain disabled for review.
The build script locates MSBuild through vswhere; configured build hosts can
invoke `MSBuild BackUp.sln /p:Configuration=Release /p:Platform=x64` directly.

The build script checks AMD64/PE32+/subsystem 10.00 headers. Qualify the runtime
and archive DLL on supported Windows versions before packaging. Earlier
Vista/v120 migration notes in plans are historical; that baseline is superseded.

Archive actions require an x64 `7z.dll` compatible with the COM interfaces in the
bundled legacy SDK. Place a qualified DLL beside the executable. The old x86 DLLs
in Debug/Release are deliberately not copied. SDK compatibility cannot be assumed
solely from a DLL's architecture. Test archive creation,
opening and extraction independently before packaging.

Keep real backup data outside test fixtures. The application also supports delete
and power actions; smoke tests must use disposable paths and harmless schedules.

Run ownership, language, buffer, locking, worker and Windows utility regressions with:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/test.ps1 -PlatformToolset v143
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/test.ps1 -PlatformToolset v143 -Configuration Release
```

The suite links application objects and resources and uses a profile and data files
under build/tests. It copies/deletes disposable files, creates junction fixtures,
tests worker shutdown and uses a temporary per-process HKCU registry key for
custom-path checks. It never requests real power operations or runs real backups.
The regression executable also accepts `--sync-retry-regression` for failed-copy
cleanup with a mapped reader and `--shared-reader-regression` for replacement
during Copy, Sync, persistence and archive operations. Run it from the matching
`build/x64/Debug` or `build/x64/Release` directory so language resources resolve.
Release builds retain warnings-as-errors. Its lookup timings are
a representative fixture comparison, not a production throughput guarantee.

Run only the focused suite for all nine action types with:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/test.ps1 -ActionsOnly
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/test.ps1 -Configuration Release -ActionsOnly
```

The same suite runs in every full regression run. `tests/action_tests.cpp` checks
factory completeness, Unicode configuration round trips, independent clones and
action execution. Process, power, audio, message presentation and pause waits are
mocked. File-action execution uses disposable fixtures, and the archive writer is
mocked; these tests do not qualify a real archive DLL or external file providers.
The executable accepts `--actions` when launched from its matching build directory.

Run only the focused suite for all three event types with:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/test.ps1 -EventsOnly
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/test.ps1 -Configuration Release -EventsOnly
```

`tests/event_tests.cpp` also runs in every full regression run and accepts
`--events` in the executable. It checks factory completeness, Unicode settings,
clones, calendar/weekday/repeat decisions, device filters and container dispatch.
The read-only system event is a placeholder and never triggers. Calendar inputs
and device notifications are controlled; volume labels come from an injected
reader. These tests do not qualify physical hotplug, Windows notification delivery
or interactive event editors.

Run the focused schedule and job suite with:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/test.ps1 -SchedulingOnly
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/test.ps1 -Configuration Release -SchedulingOnly
```

`tests/scheduling_tests.cpp` runs in full regressions too (`--scheduling` in the
executable). It covers schedule persistence/cloning, submission rollback,
one-shot ownership, draft editing, job snapshots/context/progress, cancellation,
chain ordering and worker admission/cleanup. Submission and editor effects use
existing seams; harmless worker lifecycle tests use signals with bounded waits.
Actions execute in memory, without native file/process/power/audio effects or
interactive dialogs. This does not qualify real devices, file providers or the
archive DLL. Select only one focused-only switch per run.

Use `scripts/test.ps1 -FoldersOnly` (optionally `-Configuration Release`) for
`tests/folder_tests.cpp`, or `--folders` in the executable. It covers normal,
dynamic and custom folders, name/attribute filters, cloning/JSON and backup policy.
It uses a fixed date, isolated environment/HKCU values and disposable size fixtures.

`scripts/test.ps1 -ServicesOnly` selects settings, message-list, localization and
utility tests (`--services`). Profiles are isolated UTF-16 INI files; machine
autorun writes are mocked. [Feature coverage](tests/coverage.md) maps active app
features to tests and distinguishes external qualification boundaries.

`scripts/test.ps1 -EditorsOnly` (`--editors`) exercises hidden editor resources,
validation rejection, field acceptance/cancellation and dependent controls. Power
capabilities are controlled; no picker, help process or action is launched.

`scripts/test.ps1 -ApplicationOnly` (`--application`) covers isolated startup,
runtime folders, single-instance admission, main-window commands/dispatch/tray
state, update prompt/download writing and About presentation. Host shell/network,
autorun and privilege effects are substituted. `scripts/check-resources.ps1`
checks all application help references and both help-project manifests; it runs
before every regression build. Compiled CHM rendering still needs qualification.

Apply or check the Google-based C/C++ formatting configuration with clang-format
19 or newer:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/format.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/format.ps1 -Check
```

The formatter covers all tracked C/C++ files, including the bundled SDK. Binary
resources, help, language data, XML projects and resource scripts have their own
formats. Semantic naming/style changes are tracked separately in plan 05.

Saved JSON is replaced only after a complete temporary write and flush. Invalid or
unreadable saved data stops startup and is preserved for recovery; restore the
affected messages.json or schedules.json in the user data folder and restart.

Recursive actions exclude directory junctions, mounted folders and directory
symbolic links. Selecting a directory reparse point, or a source path through one,
fails safely. Directory handles remain held during execution to prevent an
enumerated tree from being renamed or converted into a junction. Device-relative
custom paths require a device event; running them manually without that context
fails instead of using the current directory.

Copy and archive actions require at least one configured source and destination.
An existing empty source directory is valid; a missing or unreadable source is an
error. Failed or partial backups retain the previous successful-backup progress
so a later run can retry. Incremental copy skips a file only when the destination
exists with the same size and write time; older files are still copied into new
destinations. Copy preserves nested and empty directories. Archive regressions use
a controlled writer at the final adapter boundary; they do not qualify a 7z.dll.

Updater network work uses an owned MFC worker; dialogs run on the main UI thread.
Exit cancels and joins the worker before destroying the window. Cancellation is
checked between synchronous network calls, with connection/send/receive timeouts.
Memory responses must fit the configured capacity and reach EOF; partial responses
are discarded. Updater regressions use controlled workers/readers without live
network requests or downloading installers.

One-shot schedules are removed only after a worker accepts their job. Rejected
submissions preserve their event state for retry, and accepted jobs retain their
own snapshots. Cancelling a schedule editor discards its draft. Device-removal
events use labels cached at startup or arrival; named filters require a known
matching label. Disabling periodicity clears the repeat setting.

Event/editor regressions use synthetic notifications and hidden controls/dialogs.
Process and power APIs are mocked. Rich-edit plain text is UTF-16LE with CRLF
paragraph separators; the returned length counts bytes and excludes its NUL.

Sync files is a scheduled one-way mirror from exactly one source directory to
exactly one target directory. Source contents are copied directly into the target;
target changes never propagate to source. Target-only deletion is on by default
and can be disabled. Source Settings provides subfolder and existing filter options;
excluded paths and nonrecursive subtrees are preserved during deletion too.
The editor supports normal/custom folders and dynamic targets, modified-only
copying (size/write-time comparison), and optional read-only target replacement.
Clear modified-only copying to copy every eligible file regardless of metadata.

Sync rejects overlapping/aliased roots, managed links and file/directory type
conflicts before copying. Files use flushed temporary replacements; target hard
links cannot write back into source-side peers. Failed copies suppress extra-item
deletion and retain successful-run progress. A run is not a transaction across all
files; completed changes remain after a later failure. See
[Sync files help](HtmlHelp/html/action-sync.html) and [plan 17](plans/17-one-way-file-sync.md).

The service split's phase 5 adds an authenticated headless IPC library. Run
`scripts/test-ipc.ps1` (optionally `-Configuration Release`) independently, or
`scripts/test.ps1 -IpcOnly` with the full build. Default full runs include it.
[Authorized IPC](docs/authorized-ipc.md) describes ownership, commands, durable
reconnect retries, paging and transport limits. The phase 7 desktop client uses
this transport. Real multi-account/logged-off Windows qualification remains
pending in plan 49.

Phase 6 adds the SCM host, owner worker and owner-session agent executables.
[Service hosting](docs/service-host.md) documents their trust boundaries,
preprovisioned tasks, restricted service SID, profile requirements, bounded
session requests and disabled-by-default power policy. `scripts/test-host.ps1`
runs the independent host regressions; `scripts/test.ps1 -HostOnly` runs them after
the full build. These tests install no services/tasks or accounts. Installation,
legacy-data migration and protected deployment engineering are now available;
plan 49 VM qualification remains pending.

The desktop now runs as an asynchronous service client (phase 7). It shows
owner-scoped schedules/jobs/history, retains revision-checked editor drafts and
never runs a local scheduler when disconnected. Legacy JSON is preserved for
explicit migration. See [Service client](docs/service-client.md); service/task
provisioning is implemented behind the explicit disposable-VM installer while VM
qualification remains pending. Run `scripts/test.ps1 -ClientOnly` for hidden-dialog
client tests; full runs include them. See [deployment and cutover](docs/deployment.md)
for package creation, enrollment, upgrade, interrupted migration, rollback and removal.

Phase 9's [release qualification harness](docs/release-qualification.md) collects
full Debug/Release, formatting, file stress/crash, resource measurements and
package evidence with hashes and bounded process trees. Run
`scripts/qualify-release.ps1`; local success retains the pending VM/account,
provider, archive DLL and performance-baseline gates. Plans 49 and 57 remain
unqualified until that external evidence is reviewed.
