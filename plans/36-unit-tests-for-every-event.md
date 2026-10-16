# Plan 36: focused tests for every application event

Status: complete.

Add a dedicated event unit-test module covering every EventsContainer factory
type. Discover factory entries and require a test group for each, including the
read-only system-event placeholder, whose current contract is never to trigger.
Preserve that behavior and the existing event IDs, JSON schema and editors.

Common checks cover factory identity, Unicode settings, persistence, independent
clones, UI observer reset and malformed base-field rejection. Time tests cover
one-shot/duplicate checks, all repeat modes, midnight/leap/calendar boundaries,
weekday filters, invalid periodic settings and activation state. Device tests
cover connection/removal filters, label masks, validated drive context and reset
results. Exercise the dispatcher with an injected label reader, including cached
removal labels, replacement/failure, drive-mask boundaries and invalid messages.
Container tests cover type dispatch, first-match ordering and previous activation
state for rejected-job rollback. Keep existing schedule admission tests.

Add --events and scripts/test.ps1 -EventsOnly; include the module in the default
suite and document both entry points. Use explicit calendar inputs and synthetic
device messages; do not query physical devices, show editors, wait for wall-clock
boundaries or start jobs. Any current-time device activation assertion compares
the result with the event's captured time rather than a second clock sample.

Validate standalone and full v143 x64 Debug/Release regressions, repository-wide
formatting, runner/project syntax and staged diff checks. Record test counts and
qualification limits, then commit the completed plan with a lowercase message.

Implemented tests/event_tests.cpp and its header, linked into the existing
regression project. The catalog scans all persisted byte-sized type IDs and
requires focused coverage for every event created by EventsContainer. Common
model checks exercise Unicode fields, event settings, activation persistence,
independent clones, reset UI observers, malformed base fields and list metadata.
No production event behavior or persistence schema changed.

The suite reports 216 scenarios:

| Group | Scenarios | Coverage |
| --- | ---: | --- |
| Time | 146 | one-shot/reload/duplicates, all repeat modes, leap dates and midnight, every weekday, combined filters, invalid configuration/load |
| Device | 30 | state filters/toggles, repeated arrivals, Unicode/case/wildcard labels, drive validation, result reset |
| System | 6 | passive/read-only defaults, noneditable behavior, independent selector clone, no trigger on system messages |
| Dispatcher/container | 34 | all 26 drive bits, cached labels, read failure/refresh/removal, invalid notifications, typed/ordered matching, rollback/retry, deep copy and persistence |

The device label reader is injected; no physical volume queries are made by
the new tests. Calendar fixtures convert explicit UTC dates through Win32 date
conversion, without sampling the current minute to decide expected results.
Device activation checks use the timestamp captured by the event itself.
Container tests exercise the same activation restoration used after rejected
job admission without starting workers. Existing schedule-admission coverage
remains part of the full regression suite.

scripts/test.ps1 -EventsOnly selects --events; selecting both focused-only
switches fails before building. Full runs include both action and event suites.
README.md and AGENTS.md describe the new entry point and controlled inputs.

Validation: v143 x64 Debug and Release standalone -EventsOnly commands passed
with all 216 scenarios (build/p36-events-debug.stdout.log and
build/p36-events-release.stdout.log). Both full builds/regression runs passed,
including existing action, schedule, file-safety and ownership groups
(build/p36-debug-full.stdout.log and build/p36-release-full.stdout.log). All four
stderr logs are empty. Repository formatting passes for all 252 tracked C/C++
files, test-runner PowerShell and project XML parse, and working/staged diff
checks pass.

These event unit tests do not qualify physical hotplug, delivery of actual
Windows notifications or interactive editors. System remains a passive
placeholder. The complementary full regression run still has privilege-limited
native symbolic-link fixtures (win32 1314); other Windows versions/providers and
the actual x64 archive DLL remain unqualified.

Commit: add focused unit tests for every application event.
