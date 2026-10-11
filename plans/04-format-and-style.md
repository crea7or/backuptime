# Repository formatting and Google C++ style

Status: pending.

1. Add a repeatable format/check script using the supplied .clang-format.
2. Format every C/C++ source/header, including bundled sources, without altering
   license notices, assets, help prose, language files or persisted schema keys.
   Keep stdafx.h first for MSVC precompiled headers.
3. Build Debug and Release, check formatter idempotence and commit formatting with
   a lowercase message before semantic naming changes.
4. Perform Google naming/style migration in small declaration/reference groups:
   project-owned types, members, parameters and locals; use scoped semantic edits,
   never global Hungarian-prefix stripping. Keep MFC overrides, Win32/COM ABI,
   resources, third-party public names and on-disk keys compatible.
5. Build after each group, audit all project-owned files, document required API
   exceptions, and commit each completed style group with a lowercase message.

Google style is broader than clang-format. Mechanical formatting alone does not
complete the naming, ownership or API design migration.
