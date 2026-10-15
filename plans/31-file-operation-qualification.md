# Plan 31: reproducible file-operation performance and qualification (P2/P3)

Status: pending; follows safety plans and accompanies later optimizations.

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
