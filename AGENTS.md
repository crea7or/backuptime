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
