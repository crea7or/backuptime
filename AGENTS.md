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
