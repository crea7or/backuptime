# Semantic Google C++ style migration

Status: complete for supported project-owned code; documented framework/vendor
interfaces and dormant source boundaries are retained.

1. Audit naming, const correctness, override markers, conversion warnings,
   unnecessary macros, include dependencies and dead code in project-owned files.
2. Rename members, locals/parameters, typedefs, enums and project-owned types in
   declaration/reference groups. Use semantic edits and build after each group;
   never strip Hungarian prefixes across the repository with regex replacement.
3. Preserve MFC override names, Win32/COM ABI, resource identifiers, vendor public
   interfaces, registry values, JSON keys and language IDs. Follow .clang-format
   overrides where they differ from Google's defaults.
4. Replace remaining suitable temporary malloc buffers with vectors/string
   storage and resolve size conversions with bounds checks. The supported target
   is Windows 10+/x64/v143; earlier Vista/v120 restrictions are superseded.
5. Assess dormant source files separately from the supported vcxproj build before
   renaming their APIs. Record which files are build-validated and which are not.
6. Run Debug/Release builds and regressions after each coherent group, then commit
   each completed group using a lowercase message. Finish with a repository-wide
   style audit. Native account/provider qualification remains in plans 49/57.

Already completed by plan 03: standard owning/value containers, RAII locks,
explicit pointer-sized conversions, atomic completion, checked stream transfers,
exception-safe cloning and descriptive names for replacement storage fields.
Plan 04 provides the mechanical formatting checkpoint. Plan 06 resolves warnings
in the supported x64 build and migrates shell-copy/date/time temporary buffers.
Remaining Hungarian names are not considered Google-style compliant. Completing
plan 06 does not complete this repository-wide semantic migration.

## Implemented audit

See `docs/style-audit.md` for source membership, semantic edit boundaries and
framework/vendor/dormant-source exceptions. The supported declaration/reference
groups now cover variable naming, 68 domain/alias type names, 50 modern pointer
alias declarations, 299 explicit override annotations, explicit MFC bindings,
shared named localization keys and owned rich-edit text. JSON keys, enum values,
registry names, native layouts and bilingual resource bytes remain compatible.

Regression additions cover owned Unicode/empty/null/stale text, persisted native
layout assertions, 11 identifier-policy cases and bilingual catalog membership.
The first variable group and subsequent type group each passed native Debug
builds. Final full suites passed in `build/p05-final-debug.log` and
`build/p05-release.log`; formatting passed for 354 tracked C/C++ files in
`build/p05-format-check.log`. Release compilation also checked and corrected two
Release-only field references while preserving their registry key strings.

An earlier final Debug attempt failed before action execution while opening the
exclusive directory test fixture. A captured failure excerpt is retained in
`build/p05-fixture-failure.log`; the complete initial stdout was superseded by the
final run. Fixture setup now retains native error/path diagnostics. The focused
diagnostic run passed (`build/p05-engine-diagnostic.log`) and subsequent full
Debug/Release runs passed without adding retries or weakening guards. This does
not identify an external actor or qualify service/provider behavior.
