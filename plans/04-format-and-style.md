# Repository C++ formatting

Status: completed (2026-10-12).

1. Add a repeatable format/check script using the supplied .clang-format.
2. Format every C/C++ source/header, including bundled sources, without altering
   license notices, assets, help prose, language files or persisted schema keys.
   Keep stdafx.h first for MSVC precompiled headers.
3. Build Debug and Release, check formatter idempotence and commit formatting with
   a lowercase message before semantic naming changes.
4. Continue semantic Google style work separately in plan 05 so its behavior and
   identifier changes remain reviewable after the formatting checkpoint.

Google style is broader than clang-format. Mechanical formatting alone does not
complete the naming, ownership or API design migration.

Validation: all 241 tracked C/C++ files (including unused legacy sources and
bundled SDK/picojson) are formatted with clang-format 19.1.5. The supplied
.clang-format is unchanged. scripts/format.ps1 normalizes formatting with two
passes to stabilize clang-format 19's access-padding/trailing-comment alignment;
its --dry-run --Werror check passes, and a subsequent apply produces identical
source files. Translation units use the lowercase stdafx.h include spelling
required by the existing priority rule.

Compile dependency repairs: Action7zip includes its AdvancedFilter base directly;
JobsContainer uses the forward-declared Schedule pointer rather than a later
typedef; the file-pointer macro is guarded against SDK redefinition. Two narrowly
marked include-order exceptions retain the MFC bootstrap and the 7-Zip GUID
instantiation order. Both x64 v143 builds and Debug/Release regression groups
pass after formatting. Unsupported/dormant sources are formatter-checked, but
not covered by the application build. Legacy warnings remain for plan 05.
