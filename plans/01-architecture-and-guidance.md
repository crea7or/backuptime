# Architecture and contributor guidance

Status: completed (2026-10-12).

1. Inventory application entry points, domain objects, UI, persistence, threading,
   Windows dependencies and bundled SDKs.
2. Record build commands, compatibility constraints, ownership rules and style in
   the repository's root AGENTS.md.
3. Define the following independently reviewable implementation plans.
4. Validate the documentation against source and commit this plan with a lowercase
   message. Existing user changes to Git configuration remain untouched.

Findings: BackUp.cpp starts CBackUpApp and CoreObject; BackUpDlg.cpp is the main UI.
CoreObject owns action/event prototypes, schedules, messages, settings, images,
languages and jobs. AbstractContainer owns polymorphic Entry objects. Schedules
compose events, actions and folders/filters. JobsContainer launches MFC workers.
Settings use MFC registry profiles; schedules/messages use picojson UTF-8 JSON in
the roaming user profile. 7zip/CE7Zip.cpp wraps a legacy bundled 7-Zip COM SDK and
loads 7z.dll. HtmlHelp contains bilingual help; Debug/Release contain language data
and old DLLs. There is no installer project or automated test suite in this tree.

The checked-in solution is x86, toolset v120, Unicode MFC. StdAfx.h targets XP.
The manifest and both supplied 7z.dll files are x86. The only installed compiler
is VS2022 v143; it cannot qualify Vista execution. The user-supplied formatter
configuration is based on Google with explicit overrides.

Validation: inspected solution/project, startup/core, domain collections,
thread/message code, runtime paths, archive adapter and help/resources. Confirmed
VS2022 v143/MFC and clang-format 19.1.5 are installed; v120 is absent. Root AGENTS.md
and plans 02-04 describe the observed architecture and remaining migration gates.
