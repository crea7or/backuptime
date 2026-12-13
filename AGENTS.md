# Agent guidelines

## File naming

Source files use lowercase names with `_` as the word separator, without
prefixes or suffixes (no `CE` prefix, no `Dlg`-style abbreviations).
Examples: `CEFileError.cpp` -> `file_error.cpp`, `CEItemFile.h` -> `item_file.h`.

When renaming a file, use `git mv` and update every `#include`,
`BackUp.vcxproj` and `BackUp.vcxproj.filters`.

The rule covers `.cpp`/`.h` sources. Project, solution and resource files
(`BackUp.sln`, `BackUp.vcxproj`, `BackUp.rc`, `res/`), help files, docs and the
vendored `7zip/sdk`, `7zip/runtime` and `7zip/upstream` keep their names.

## Schedule runner

Scheduling is meant to move into a Windows service later, so it stays free of UI code.

- `ScheduleRunner` (`schedule_runner.*`) decides which schedules run (`HandleEvent`,
  `RunNow`), runs each as a `Job` on its own thread and deletes "delete after event"
  schedules. Its methods are called from one controlling thread (the UI thread today).
- A `Job` (`job.*`) runs on copies of the schedule's actions. Jobs never write into
  live schedules; `CollectFinishedJobs` hands progress (last backup time) back to the
  originals that still exist, matched by `Entry::GetRuntimeId()`. Schedules and actions
  may therefore be edited or deleted while their job runs.
- The host (`ScheduleRunnerHost`, implemented by `CBackUpDlg`) feeds time and device
  events, removes list items of deleted schedules and shows messages for the "show
  message" action. Without a host such messages go to the log.
- Do not call `AfxGetMainWnd`, dialogs or windows from the runner, jobs or actions'
  `StartAction`; add a host method instead.

Still tied to the application before a service can host the runner: the `Core()`
singleton (settings, language, log, images), action editors (`Edit`) living in the
model classes, and the power action saving settings through `Core()`.

## .gitignore filter

"Respect .gitignore" (`FiltersContainer::GetRespectGitIgnore`, JSON key
`respect_gitignore`, off by default) leaves out what the `.gitignore` files inside a
source folder ignore, for copy, sync and archive actions. `GitIgnore` (`gitignore.*`)
parses and matches; `ItemRoot`/`ItemFolder` apply it while enumerating, the sync scanner
applies the source rules to both trees so ignored target items are kept.

- Folder walks do not enter ignored folders, so they call `IsIgnoredEntry`; use
  `IsIgnored` when parents were not checked.
- A `.gitignore` that cannot be read stops the action for that folder: copying without
  all rules could publish files the user wanted left out.
- `.gitignore` files are read and closed at once; never keep them open during a run.
- The matcher must stay linear (tokens x name length) without shared budgets; add a
  test with large rule sets when changing it.

## Build output and language files

The build is x64 only and lands in `x64\Debug` and `x64\Release` (`BackUp.exe`,
`backup_tests.exe`, `7z.dll`, `Languages\`, `licenses\`). Edit language files only in
`languages\`; both projects copy them into `x64\<Configuration>\Languages` after building.
They are UTF-16 LE with a BOM and CRLF line ends.

Release links MFC and the VC runtime statically but takes the C runtime from Windows
(`ucrt.lib` instead of `libucrt.lib`, the "hybrid CRT"), so `BackUp.exe` needs no
redistributable. It also defines `_USE_STD_VECTOR_ALGORITHMS=0`. Both keep the exe small;
check its size and imports when changing link settings.

## Logging

Use `Logging` (`logging.h`) for diagnostics; it is thread safe and writes to the log
(Messages tab, `messages.json`).

- Every action logs what it is about to do (folders, options), a summary when it ends,
  and every failure with the path and `Logging::WindowsError` reason. Read
  `GetLastError()` right after the failing call, before cleanup calls replace it.
- Never stop or fail without a log line saying why.
- Per file and per rule lines go through `Logging::Detail`; they appear only with
  "Include successful operations in log".
- New diagnostic texts are English; user-facing texts stay in the language files.

## Tests

Tests use GoogleTest and live in `tests/` (`backup_tests.vcxproj`, part of
`BackUp.sln`, x64 only). Run them with `scripts/run_tests.ps1` (add
`-Configuration Release` or `--gtest_filter=...` as needed).

- The test project compiles the application sources itself, except `backup.cpp`;
  `tests/test_main.cpp` provides the `CWinApp`, creates the core and loads the
  English language file, so tests can call application code directly.
- When an application `.cpp` is added that `BackUp.vcxproj` does not build, add
  it to the `Exclude` list in `tests/backup_tests.vcxproj`.
- GoogleTest is not vendored: the build unpacks the package that ships with the
  Visual Studio "Test Adapter for Google Test" component into `build/googletest`.
- Name test files `<unit>_test.cpp`. Tests that touch the disk derive from
  `TempFolderTest` (`tests/test_utils.h`) and work only inside its folder.
- Add a test with every bug fix or new feature.
