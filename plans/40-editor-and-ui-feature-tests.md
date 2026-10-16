# Plan 40: editor and UI feature coverage

Status: complete.

Audit and exercise every active editor: all actions, time/device events, folder
types, filters, schedules, settings, add-entry selection and message viewing.
Use hidden resource copies and valid data to check initialization, accepted field
mapping, cancellation, validation rejection and option control state. Preserve
existing event-time, Sync and schedule validation tests. Cover observer-safe list
selection/reordering and shared checkbox dependencies. Fix demonstrated bugs,
including loss of registry configuration when constructing its folder editor.
No live action, interactive native picker, help/browser process or power operation.

Add --editors / -EditorsOnly, document coverage, validate focused/full Debug and
Release, formatting and staged diff checks, then make a lowercase commit.

Added 33 hidden-resource scenarios in tests/editor_tests.cpp and the focused
-EditorsOnly / --editors runner. All nine action editors, normal/dynamic/custom
folders, filters, device events, settings, schedules, add-entry cloning, message
viewing and checkbox dependencies are covered. Existing hidden time/Sync/schedule
validation tests complement the new suite. Hibernation capability is controlled
through a narrow read boundary; no native action, picker or help process runs.

The suite reproduced ignored DDX rejection. ActionDialog's shared validation
path and device/filter/folder/settings OK handlers now return before publishing
when validation fails. Custom-folder constructors retain registry configuration.
FolderDialog owns a deep draft, so checkbox/filter previews are discarded on
cancel; acceptance copies the draft while retaining original UI observer identity.
The symbolic-link checkbox and OK handler now use its own flag. Power initialization
no longer consumes the model's hibernate setting. FilterDialog's header includes
the actual name_filter.h rather than an unrelated SDK header.

Focused and full v143 x64 Debug/Release builds/tests passed (build/p40-*.stdout.log),
with empty final stderr logs. All 260 tracked C/C++ files pass formatting and staged
diff checks pass. Actual rendering/input, shell help/pickers, hardware hibernation,
external providers and the native archive DLL remain qualification boundaries;
these assertions exercise hidden controls and production editor decisions.

Commit: test editor workflows and preserve validated drafts.
