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
