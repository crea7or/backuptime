# Release qualification

Phase 9 has two work items: [local evidence](../plans/61-local-release-qualification.md)
and [real Windows qualification](../plans/62-real-windows-release-qualification.md).
[Plan 49](../plans/49-phase-1-windows-qualification.md) remains pending. A disposable
VM is still unavailable; development-host runs install no services, tasks or
accounts and register no credentials.

Run from an x64 Windows PowerShell process in the repository:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/qualify-release.ps1
```

The runner checks formatting, runs complete Debug and Release builds/tests, then
runs serial file stress, measured file workloads and child-process crash/recovery
in each configuration. It also collects read-only service feasibility probes and
creates a release package with archive support explicitly excluded. Historical
x86 archive DLLs are never loaded or packaged. The default is five stress runs
and two benchmark runs per configuration. `-StressRuns` and `-BenchmarkRuns` must
each be at least one. `-StepTimeoutMs` bounds each of the eight top-level steps;
there is no switch to skip builds or required steps.

Evidence is retained under `build/qualification/release-<guid>/report.json`, with
logs, nested reports, measurement CSVs and the package. The index records native
exits, timeout/cleanup outcomes, source revision and repository-input digest,
component versions/hashes, toolset, OS and process-tree accounting. Retained
artifacts include lengths and SHA-256 hashes, rechecked before index publication.
Nested report catalogs, crash exits, binary provenance and all sixteen measured
layout/phase combinations are validated independently of producer pass flags.
Evidence reads reject traversal, reparse points and hard links. A source change
during the run fails the local gate; an uncommitted tree adds a pending candidate
gate. Test fixtures and reports are preserved for diagnosing failures.

Each step starts behind an event gate and enters a Windows job before executing
its script. A timeout terminates that job and waits for its processes to exit.
After normal root exit, the harness allows one second for the tree to drain,
including console-host exit/accounting; a surviving child then fails the step and
is terminated. This never repeats a test or alters its native exit code. The job
reports peak committed memory and aggregate CPU time; the file benchmark also
retains its own 5 ms sampled handle, private-memory and working-set peaks. These
are different measurements. Windows job inheritance and accounting are described
in [Microsoft's job-object documentation](https://learn.microsoft.com/en-us/windows/win32/procthread/job-objects).

Exit zero means the required **local** checks passed. The report still says
`pending_external_qualification` and `qualified: false`. `-RequireQualified` writes
the evidence and then fails while any external gate is pending. No imported JSON
boolean can grant real release qualification. Hashes detect changed evidence;
they do not authenticate the producer or prove a binary was built from a claimed
revision. Review the retained logs and provenance, and rehash artifacts before
using a saved report. Missing or changed reports must not be treated as a pass.

The current supported build target is x64 Windows 10+, VS 2022/v143, Windows 10
SDK, static release MFC/CRT. Local evidence applies only to the recorded host and
its disposable local filesystem fixtures. The cache is uncontrolled: source data
is recently created, and unchanged/prune phases are warm. Timings are observations,
not a performance comparison against a qualified baseline.

Real owner/admin isolation, restricted service rights, logged-off password tasks,
boot/logoff/recovery, repeated interrupted deployment, network/EFS/profile/device
providers, an actual compatible x64 7-Zip COM byte roundtrip, a matched performance
baseline and the supported configuration matrix still require reviewed evidence
under plan 62. Process termination does not qualify power loss, disk failure or
VSS writer consistency.

The harness regressions run independently with
`scripts/test-release-qualification.ps1` and are included in `scripts/test.ps1`.
They use disposable files and contained children, including an actual timeout and
surviving-grandchild case. They never run live installation hooks.
