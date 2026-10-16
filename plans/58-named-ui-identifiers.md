# Plan 58: named UI identifiers

Status: complete.

Replace application command/control/timer number literals with meaningful shared
defines. Cover dynamic service controls and menus, legacy localized context menus,
message dispatch and hidden regression fixtures. Preserve existing numeric values
and language/resource compatibility. Keep list indices, dimensions, durations and
Win32 allocation/sentinel values distinct from identifiers. Persist the naming
rule in AGENTS.md and add a source audit plus behavioral regression assertions.

Validate formatting and Debug/Release suites, then make a lowercase completion
commit. Plan 05 subsequently audits semantic naming and localization identifiers;
plan 56 remains the next service implementation phase. Plan 49 stays pending.

Completed: shared resource.h defines cover service controls/commands, tray,
schedule/action/folder menus and the main timer. Hidden fixtures use named control
IDs. Creation, dispatch, menu state and command switches share the same definitions.
AGENTS.md records the requirement. scripts/check-ui-identifiers.ps1 runs in the
full/focused test entry point; seven positive/negative checker fixtures pass.

Validation: full v143/x64 Debug and Release suites passed (build/p58-debug.log,
build/p58-release.log), including hidden service-client and localized menu tests.
All 353 tracked C/C++ files pass formatting (build/p58-format-check.log), and
staged whitespace checks pass. No services/tasks/real user actions were installed
or executed. Plan 49 remains pending.

Completion commit: `replace numeric ui identifiers with shared defines`.
