# Isolate archive destinations and validate the DLL interface

Status: pending. Priority: P2. Findings: B17, B18.

Use fresh archive state for each destination; never accumulate entries across
outputs. Check DLL loading and CreateObject before invoking it or opening an
output archive destructively. Preserve existing output on adapter initialization
failure. Add a narrow test seam for archive factory/destination preparation.

Regressions: two destinations get exactly one source set each; absent DLL/export
returns an error without crashing or modifying an existing target. Run
Debug/Release tests and formatting checks. State real archive/Vista qualification
limits. Commit: fix archive destination state and factory checks.
