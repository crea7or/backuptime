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
