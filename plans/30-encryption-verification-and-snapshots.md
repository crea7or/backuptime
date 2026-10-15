# Plan 30: explicit backup fidelity and live-data policies (P2/P3)

Status: P2 phase complete. P3 VSS/provider
qualification remains pending and is separate from this implementation phase.

Make decrypted-destination fallback explicit, preserving existing readable
settings. Define per-action treatment of EFS, ACLs, alternate streams, sparse
files, links, timestamps and attributes. Offer optional content verification for
equal-size/time files; keep the documented incremental comparison available.
Design optional VSS writer-coordinated snapshots for live application data.

Add policy/round-trip tests and provider integration fixtures. Distinguish simple
file completeness from application-consistent snapshots and power-loss durability.
Use Vista-compatible APIs/source and bilingual UI; document unsupported cases.
Commit independently reviewable implementation phases after their tests pass.

P2 implementation: Copy and Sync expose bilingual verification and decrypted
destination options, preserve them through JSON, deep copies/jobs and editors,
and reject invalid types. New actions disallow unencrypted EFS fallback; loading
an older action without the key preserves its historical allowed fallback.
Metadata-only incremental behavior remains the default. Native copies pass the
decryption flag only when explicitly allowed by the resolved action setting.
This flag allows an unencrypted destination if encryption cannot be retained;
it does not request decryption when encryption succeeds. See Microsoft's
[CopyFileEx documentation](https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-copyfileexa).

Verified skipping pins both files, checks metadata/identity and compares primary
data in bounded 64 KiB chunks with cancellation. If either file has named
streams or stream enumeration is unavailable, recopy the complete native file
instead of declaring equality from primary data alone. Tests cover equal-size/
time target edits, unchanged skips, named/target-only streams, 200000-byte
chunked data, persistence/defaults/cloning and hidden editors. Restoring an old
editor rectangle clamps to the new template minimum so controls do not overlap.

Review also found ItemFile's Copy call still passed nullptr instead of its
captured source snapshot. It now supplies GetSnapshot(); a changed source after
enumeration fails and leaves the previous backup intact. This closes the missing
Copy call-site enforcement from plan 23 without changing the stored schema.

Current fidelity policy:

| Property | Copy / Sync | Archive |
| --- | --- | --- |
| Main data | Native staged copy; optional verification before skipping | Logical file data through verified read handles |
| Named streams | Native copy; verification recopies rather than skipping | Not included by this adapter |
| EFS | Try native encrypted copy; unencrypted fallback requires the setting | Logical decrypted input; no archive password protection is configured |
| ACLs / security | Native OS/provider behavior; no portable ACL round-trip guarantee | Not configured by the adapter |
| Sparse allocation / compression | Logical contents retained; allocation fidelity unqualified | Logical contents only |
| File links | Copy clones supported symbolic links without following them; Sync rejects managed links | Reparse files rejected |
| Directory links | Not followed | Not followed |
| Times / attributes | Native file metadata; directory metadata is not a full fidelity clone | Exposes enumerated file times/attributes to the SDK |
| Consistency | Per-file guarded reads; no cross-file application snapshot | Per-file guarded reads; no writer-coordinated snapshot |

Security resource-property copying differs by Windows version; the application
does not claim a Vista-to-current security-descriptor backup. The native API
behavior and version boundary are documented in the linked Microsoft reference.
Existing unencrypted archives must not be treated as encryption merely because
their source files used EFS. Real EFS, ACL, sparse/provider and SDK round trips
require independent fixtures under plan 31.

P3 VSS design: use a dedicated COM worker to create one snapshot set containing
all source volumes, gather writer metadata/status, prepare writers, create the
set, map source roots to snapshot devices and release the set on every exit.
Validate original source/target overlap before remapping. Keep target paths live;
preserve original labels/relative paths. Missing privileges/providers, failed
writers and snapshot errors must fail before copying/pruning, never silently fall
back to live data. Snapshot-to-live identity differs, so preserve both identities.
A later Delete action must not delete live files changed since the snapshot;
design cross-action verification before enabling such chains with VSS. Qualify
Vista x64, writer timeout/failure, multi-volume coherence and crash recovery on a
disposable Windows VM before offering this as a supported application snapshot.

Validation: v143 x64 Debug/Release builds and all regression groups passed;
all 248 tracked C/C++ files pass formatting and staged diff checks. New/legacy
settings, both editors, older saved sizes and source mutation are covered.
Real EFS/unencrypted-filesystem fallback, ACLs, Vista/v120, compatible x64 SDK and
VSS/provider integration are not qualified by these host regressions.

Commit: expose copy fidelity policies and verify unchanged contents.
