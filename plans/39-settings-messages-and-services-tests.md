# Plan 39: settings, messages and supporting services

Status: complete.

Close uncovered settings/profile, message model/list, localization presentation
and shared utility behaviors. Add --services / -ServicesOnly and include it in
full regressions. Use isolated INI profiles, hidden controls, synthetic language
data and disposable files. Add a startup-registration boundary so interface
settings tests never modify machine autorun keys. Validate every persisted system,
interface and window field, size-invalid profile binaries, message icons/clones/
JSON, automatic list append/trim/reset, menu/combo/tooltip translation, Unicode
conversion, path/size/time helpers and representative file wrapper operations.

Add regressions before narrowly correcting demonstrated defects. Validate both
builds and full/focused tests, formatting and staged diff checks; record limits
and commit separately with a lowercase message.

Added 40 focused service scenarios and tests/coverage.md, mapping active app
features to existing tests and follow-up plans 40/41. All system/interface fields
and twelve window settings round-trip through an isolated UTF-16 INI profile.
Startup registration is mocked through a protected boundary, including failure.
Message tests cover all seven icons, post-2038 timestamps, Unicode/clones/JSON,
automatic list append, trimming, clearing and observer synchronization.
Localization tests cover discovery, case-insensitive activation, English/Russian
switching, menus, combos and allocated tooltips. Utility cases exercise Unicode,
digit filtering, splitting/trimming, paths/URL escaping and native file wrappers.

Regressions exposed and fixed: saved language was never loaded when neither old
language build macro was defined; malformed binary window data partially replaced
placements; list removal/clear left stale observer indices; RemoveNonDigits used
the wrong predicate; trailing-space trimming indexed one character past the end.
CEHelper now owns returned profile bytes and requires the exact destination size.
Normal saved fields/IDs and native autorun behavior are preserved.

Focused/full v143 x64 Debug and Release builds and tests passed (build/p39-*.stdout.log);
the four final stderr logs are empty. Formatting passes for 258 C/C++ files and
staged diff checks pass. No machine autorun, network or native destructive action
was invoked; actual external providers/archive DLL and interactive OS effects
remain qualification limits. Symbolic-link fixtures in the full suite remain
privilege-limited (1314).

Commit: cover settings messages localization and service utilities.
