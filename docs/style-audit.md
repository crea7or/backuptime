# Semantic style audit

The supported baseline is Windows 10+, x64, Visual Studio 2022/v143. The root
`.clang-format` supplies the Google layout rules and repository overrides.

## Supported source

The audit inventories the solution's application, libraries, workers and test
projects (161 translation units, including bundled SDK units). Project-owned
variable declarations and references were resolved with the Visual Studio
bundled Clang parser, rather than a repository-wide text substitution. Declaration
collisions, dependent template references and Win32 macro arguments were checked
with the native compiler. Both configurations must pass the full regression gate.

- Legacy fields use descriptive snake_case names with a trailing underscore for
  class storage; locals and parameters use snake_case. Existing `kName` constants
  retain their Google spelling. Persisted JSON/registry names are unchanged.
- Public domain enum/record names and pointer aliases use CamelCase. Fifty pointer
  aliases use `using`; their underlying pointer types retain the original const
  semantics. Window placement and packed filter flags retain their binary layout.
- Compiler-resolved virtual overrides are explicitly marked `override`. MFC
  message maps use explicit member addresses. Framework callback names remain
  compatible with MFC, Win32 and COM.
- Localization keys live in `language_ids.h`; dynamic menus, controls, timers and
  commands use shared defines. Numeric values in persisted files and language files
  remain stable. A historical Russian-only tooltip has an explicit legacy name.
- Rich-edit text extraction returns an owned `std::wstring`, including empty,
  Unicode/CRLF, invalid-window and null-output handling. Tooltip allocations retain
  the MFC `malloc`/`free` ownership contract and check allocation failure.
- Redundant member qualifications and unused per-dialog `THIS_WND` macros were
  removed. Native transfer conversions retain their checked size boundaries.

Const and include review preserves mutable MFC editor/control interfaces and
virtual execution callbacks. Domain snapshots and read-only headless queries
retain their existing const interfaces. Translation units keep `stdafx.h` first;
MFC bootstrap and archive GUID instantiation keep the documented include-order
exceptions. This audit does not replace stateful virtual APIs with speculative
const overloads.

## Compatibility boundaries

Keep Windows/COM structure members, SDK interface names, HRESULTs, resource `IDD`
members, ClassWizard/message-map internals and inherited MFC `m_*` fields intact.
Enum constant values/names used by the existing domain adapters remain compatible.
Methods adapting picojson retain that library's public naming convention. `CE*`
and MFC `C*` public adapter class names remain recognizable to their callers.

The 7-Zip SDK and `picojson.h` are third-party interfaces; `7zip/CE7Zip.*` is the
owned adapter. Keith Rule's licensed `CEMemDC.h` keeps its public/protected DC
interface and copyright. Borrowed/framework spelling is not a naming failure.

Six top-level historical implementation files are outside supported project
membership: `CEFileEntry.cpp`, `CEFilesList.cpp`, `CEHelpDlg.cpp`, `CEMailSlot.cpp`,
`CEMailSlotMessage.cpp`, and `CENewScheduleDlg.cpp`. Their APIs were inspected and
references to renamed shared aliases were updated. Their own old resource names,
ownership conventions and unused adapters are not build-qualified or activated
by this migration. `asprotect.h` is likewise an external legacy ABI. Reintroducing
these components requires a separate build/safety review. The legacy ANSI helper's
caller-freed buffer contract remains for the dormant mailslot caller.

## Regression gates

`scripts/test.ps1` checks numeric UI identifiers, bilingual key compatibility and
resources, builds the solution, and runs the active feature suites. Identifier
checker fixtures exercise numeric command/control/timer/localization rejection.
The existing serialization, profile, clone, hidden-editor and service-client
tests exercise renamed declaration/reference groups. Rich-edit regression checks
verify owned text and stale-output clearing; compile-time assertions protect the
two persisted native layouts. Run `scripts/format.ps1 -Check` as the final layout
gate. Local tests do not qualify service accounts/providers or an archive DLL.
