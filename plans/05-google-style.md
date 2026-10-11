# Semantic Google C++ style migration

Status: in progress; broad semantic naming audit pending.

1. Audit naming, const correctness, override markers, conversion warnings,
   unnecessary macros, include dependencies and dead code in project-owned files.
2. Rename members, locals/parameters, typedefs, enums and project-owned types in
   declaration/reference groups. Use semantic edits and build after each group;
   never strip Hungarian prefixes across the repository with regex replacement.
3. Preserve MFC override names, Win32/COM ABI, resource identifiers, vendor public
   interfaces, registry values, JSON keys and language IDs. Follow .clang-format
   overrides where they differ from Google's defaults.
4. Replace remaining suitable temporary malloc buffers with vectors/string
   storage and resolve size conversions with bounds checks. Keep Vista/v120 source
   compatibility; std::filesystem and newer Windows APIs are outside this target.
5. Assess dormant source files separately from the supported vcxproj build before
   renaming their APIs. Record which files are build-validated and which are not.
6. Run Debug/Release builds and regressions after each coherent group, then commit
   each completed group using a lowercase message. Finish with a repository-wide
   style audit and default-toolset/Vista qualification when that environment exists.

Already completed by plan 03: standard owning/value containers, RAII locks,
explicit pointer-sized conversions, atomic completion, checked stream transfers,
exception-safe cloning and descriptive names for replacement storage fields.
Plan 04 provides the mechanical formatting checkpoint. Plan 06 resolves warnings
in the supported x64 build and migrates shell-copy/date/time temporary buffers.
Remaining Hungarian names are not considered Google-style compliant. Completing
plan 06 does not complete this repository-wide semantic migration.
