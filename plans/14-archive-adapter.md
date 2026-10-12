# Isolate archive destinations and validate the DLL interface

Status: complete. Priority: P2. Findings: B17, B18.

Use fresh archive state for each destination; never accumulate entries across
outputs. Check DLL loading and CreateObject before invoking it or opening an
output archive destructively. Preserve existing output on adapter initialization
failure. Add a narrow test seam for archive factory/destination preparation.

Regressions: two destinations get exactly one source set each; absent DLL/export
returns an error without crashing or modifying an existing target. Run
Debug/Release tests and formatting checks. State real archive/Vista qualification
limits. Commit: fix archive destination state and factory checks.

Implemented a fresh CE7Zip per destination and factory/interface validation before
creating the output stream. Library lifetime encloses COM object lifetime. The
optional library path permits deterministic absent-library/export tests.
Regressions cover two destinations, repeated runs and existing-output preservation
using a missing DLL and the system kernel32 DLL (which has no CreateObject export).
Debug/Release v143 application builds and all regression groups passed; formatting
and staged diff checks passed. Controlled output tests exercise the action without
a compatible x64 7z.dll; real compression, v120 and Vista remain unqualified.
