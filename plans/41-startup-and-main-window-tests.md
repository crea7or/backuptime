# Plan 41: startup and main-window coordination

Status: complete.

Close startup/catalog and main-window command/dispatch gaps identified by the
feature audit. Isolate runtime folders, registry autorun, startup errors, saves,
device discovery, updater/network, shell/tray and modal UI through narrow existing
or added boundaries. Test startup success/failure/catalogs, per-user directory
selection, main tabs/selection/run command, timer/device routing, one-shot observer
detachment and shutdown decisions without launching a real application session.
Keep real provider/device/archive integration as qualification limits.

Update the feature inventory with exact test locations and remaining external
qualification boundaries, validate focused/full Debug/Release and formatting,
then commit the completed plan with a lowercase message. The audit targets active
application features, not dormant unbuilt mailslot/FTP/send-message prototypes,
vendor drawing code, every source line or physical environment qualification.

Added 25 application scenarios in tests/application_tests.cpp and the focused
-ApplicationOnly / --application runner. Coverage includes named single-instance
admission/release/failure; isolated known-folder/runtime setup; power-dependent
startup catalogs and ordering; missing runtime/language, language fallback and
corrupt saved data; aggregated save failures/recovery; real hidden main controls
for tabs, active selection, run/run-all, fixed timer checks, rejected admission,
reentrant/throwing callbacks and retry, device one-shot detachment, status refresh,
tray restart/working/idle/removal, minimize/show/help routing and busy shutdown.

The final audit also added update prompt and About presentation tests, plus an
injected chunk-reader boundary around the existing HTTP disk writer. Download
tests check bytes/EOF, oversized counts, read failure and pre-cancellation without
truncating existing output. No live network or installer execution is involved.
Core startup/profile reporting, runtime paths/privileges and main host effects use
narrow protected boundaries. The hidden main fixture deliberately substitutes
OS registration/visibility startup while exercising production coordinator code.

Regression-backed fixes: startup catalogs use their owning runtime's privilege
state; a thrown timer callback restores timer admission; instance ownership now
closes handles on rejected/failed/normal startup; runtime reports BackUp.exe and
closes the shutdown privilege token; update prompts reject invalid OK data,
discard invalid cancelled drafts without trapping Cancel, and start with an empty
message buffer. Native host behavior otherwise remains unchanged.

scripts/check-resources.ps1 validates 21 literal application help references,
English/Russian topic existence and help-project membership before every test
build. It caught the archive/add-entry filename mismatches and missing power
topics. These are repaired; device help now points to its own bilingual topic,
and the Russian archive topic has a compatible alias. CHM compilation/rendering
is still a packaging qualification requirement.

Validation: focused and full v143 x64 Debug/Release builds/tests passed
(build/p41-application-{debug,release}.stdout.log and
build/p41-{debug,release}-full.stdout.log); final stderr logs are empty. Both
configurations passed five serial application-mode repetitions. All 21 pairs of
conflicting focused switches are rejected before building. All 263 tracked C/C++
files pass formatting; PowerShell/project XML syntax and staged diff checks pass.

tests/coverage.md now maps every active feature group from the source/help/resource
audit to executable evidence, including previous action/event/scheduling/native
file suites. Plans 38-41 add 392 scenarios. This is not a measured 100% branch or
statement claim. Visible OS startup/painting, real device registration, native
privilege/autorun effects, browser/picker/help execution, external update servers
and installation, other providers and the actual archive DLL remain runtime
qualification limits. Existing symbolic-link cases remain privilege-limited (1314).

Commit: cover startup main window updates and help routing.
