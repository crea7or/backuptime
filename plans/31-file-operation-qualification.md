# Plan 31: reproducible file-operation performance and qualification (P2/P3)

Status: P2 tooling/local fixture phase complete. External qualification and
identification of the intermittent host actor remain open.

Update: plan 34 reproduces the read-only Sync retry failure with a mapped reader
on an owned temporary, fixes legacy cleanup/publication semantics using Windows
10 APIs and records serial qualification. The x64 Windows 10+ baseline supersedes
the historical Vista requirement below. No named external actor was identified;
its identity is separate from the reproduced API/cleanup defect.

Promote isolated audit fixtures into repeatable benchmarks: small/large files,
flat/deep/wide trees, unchanged mirrors, actual pruning, alternate streams,
peak memory/handles and cancellation. Separate cold/warm results, durable native
copy from unflushed baselines, and local from SMB/removable/provider measurements.
Add disk-full, disconnect, permission, process-crash and recovery scenarios.

Record real x64 Vista/v120 and compatible 7z.dll qualification separately from
v143 host regressions. Use only disposable datasets and avoid universal speed
claims from one machine. Validate test tooling and make lowercase commits for
each completed, independently reviewable qualification phase.

P1 validation exposed an intermittent native replacement failure: serial Debug
stress runs sometimes receive ERROR_ACCESS_DENIED from FileRenameInfo during
ordinary Copy/Sync replacement, while the same fixtures usually pass. Old target
bytes remain intact and failure suppresses pruning/progress. Unchanged persistence
fixtures also occasionally fail replacement/save. A diagnostic delete-access
probe succeeded immediately after one rename failure, so an external handle is
not a confirmed cause. Investigate with filesystem/handle traces on this host;
keep these failures distinct from passing functional runs. Do not weaken guards
or hide them with blind retries. Qualify any bounded retry with identity checks,
stable source snapshots, retained temporary ownership and deterministic tests.

The bundled SDK's CFileBase::GetFileInformation assigns dwFileAttributes to
VolumeSerialNumber. The hardened archive adapter reads native handle information
directly and does not rely on this result. Audit remaining SDK consumers before
any identity use; preserve vendor attribution if a separate fix is required.

Added scripts/qualify-files.ps1 and regression executable modes for serial file
stress, measured workloads and abrupt disposable child-process loss/recovery.
The runner retains stdout/stderr and native exit codes, fails on any unexpected
result, enforces per-child timeouts, writes JSON/CSV and rejects unsafe crash
fixture IDs. No user data, real power actions or unrelated processes are touched.
Only the child created by the runner may be terminated on timeout. A crash exits
that child without unwinding; the next process loads/saves the intact published
JSON and leaves the abandoned partial temporary untouched.

Reproduce after a build with:

```powershell
scripts/qualify-files.ps1 -Configuration Release -PlatformToolset v143 -StressRuns 5 -BenchmarkRuns 3
```

Use -SkipBuild only with an already built regression executable. Reports record
the requested toolset, whether a build was performed, and the binary SHA-256;
an existing binary is not independently compiler-qualified by its filename.
Initial datasets have just been created and remain in the OS cache. The runner
does not evict caches or label these samples cold. Native staging includes flush;
there is no comparison against an unflushed baseline. Memory and process handles
are sampled every 5 ms, so brief peaks can be missed; adapter ledger peaks are
exact for its guarded directories/retained copy streams.

Local Release results: report run 970fafa8c9ce40fba749dc13925020ff under
build/qualification contains five passing serial stress runs, three complete
benchmark passes (48 measurement rows), successful expected exit 77/crash recovery
and rejected unsafe ID exit 1. The earlier f5d5a10e0e4a45a596ca9df925071487 run
also passed five stress runs, 16 rows and crash recovery. Stress covers owned
persistence, archive faults, Copy/Sync/Delete safety, cancellation, resource
limits, stream fidelity, traversal and both editors. Disk-full/write/flush/close,
inaccessible/locked and missing/replaced sources use deterministic fixtures and
injection; this does not qualify a physical disconnect or full disk.

Three-run local ranges (milliseconds):

| Workload | Initial | Unchanged | Prune 16 real target-only files |
| --- | --- | --- | --- |
| 128 flat 1 KiB files | 335.65–858.78 | 15.40–27.37 | 23.35–40.82 |
| 16-level deep tree | 65.95–127.05 | 9.71–17.92 | 11.22–20.11 |
| 32 directories, 64 files | 167.22–323.82 | 20.70–46.74 | 23.78–46.74 |
| Four 4 MiB files | 21.81–40.05 | 2.12–2.96 | 4.57–61.20 |
| File with eight named streams | 15.41–58.93 | 1.66–3.96 | 4.94–24.18 |

Cancellation during a native 4 MiB transfer took 5.22–8.00 ms in these samples and
retained old output/target-only data. Guard peaks were at most 80, retained copy
streams at most one, sampled process handles 191–273, sampled private bytes at
most 2433024 and sampled working set at most 11776000. These are small local
datasets; do not generalize the figures to other providers or concurrent jobs.

Failure evidence is now durable across cleanup/reporting: per-thread diagnostics
capture stage, Win32 error, path and attributes. Native copy/flush and persistence
errors are preserved rather than replaced by successful close calls. A regression
keeps a target reader open with read/write/delete sharing and a read-only mapped
view: replacement fails with access denied, even though another DELETE-access
open succeeds, and old bytes survive. Publication succeeds after releasing that
reader/view. A view alone need not block replacement on this host. This proves
that the earlier successful delete-access probe does not rule out another shared
reader. It does not identify which process/filter caused the intermittent runs.

Retained failed full-suite evidence includes build/p31-debug.log (archive short
write success case rejected at native_rename, error 5, ordinary attributes 32)
and build/p31-release-final.log (Sync retry rejected at the same native stage).
Final full Debug and Release reruns passed; the failures remain recorded and no
blind retry or relaxed guard was added. Follow-up host investigation should trace
the named file's open reader/filter lifetime at the exact failure. Do not claim
the intermittent actor has been identified or the host is free from contention.

SDK audit found no callers of CFileBase::GetFileInformation in tracked sources;
its incorrect serial-number assignment remains isolated unused vendor code.
The adapter's identities continue to come directly from Win32 handles.

Validation: full v143 x64 Debug/Release suites passed on final runs, all 248
tracked C/C++ files pass formatting, the runner passed real child-process/JSON/CSV
checks and PowerShell parsing, and staged checks pass. Attempting v120 still
reports MSB8020. Vista, real x64 7z.dll, EFS/ACL/sparse round trips, remote/removable/
cloud providers, writer/VSS, actual disconnect/disk-full and power loss are open.

Commit: add repeatable file qualification and preserve failure diagnostics.
