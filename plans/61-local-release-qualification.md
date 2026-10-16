# Plan 61: local release qualification and evidence integrity

Status: complete (local engineering/evidence only). Child of plan 57; plan 49
remains pending. Real Windows release qualification is retained in plan 62.

1. Collect repeatable Debug/Release, formatting, file stress/crash and measured
   workloads without service/task/account/credential changes. Preserve unique
   logs, exact exit codes, binary/source hashes and host/toolset/cache provenance.
2. Bound each qualification child and its descendants in a Windows job; start
   test code only after job assignment. Never kill unrelated processes. Retain
   diagnostics on timeout, unexpected surviving children or output failure.
3. Fail local evidence on absent/changed artifacts, missing scenarios, skipped
   stress/benchmark work, unexpected native exits or source drift. Keep local
   passes distinct from VM, archive ABI, provider and qualified-baseline gates.
4. Add regressions for provenance, hash/path substitution, incomplete/forged
   evidence, native process-tree lifetime and fail-closed qualification status.
5. Run full Debug/Release, formatting and serial qualification workloads; record
   outcomes/limitations and make a lowercase completion commit. Parent 57 stays
   unqualified until its external evidence is obtained and reviewed.

## Implementation

`scripts/qualify-release.ps1` runs an exact eight-step catalog without skip switches,
retains immutable hashed logs/snapshots and validates file/probe/package evidence.
`scripts/release/` provides checked evidence paths/creation, source fingerprints,
typed outcomes, fixed external gates and the bounded Windows job implementation.
`scripts/test-release-qualification.ps1` is included in the full test entry point.
Documentation and the coverage inventory describe provenance and qualification
limits. No application execution, installation policy or plan 49 status changed.

Native regressions exposed a process-lifetime race in the new harness: root exit
can precede console-host exit/job accounting. A bounded one-second natural tree
drain fixes that race without rerunning work, altering exits or accepting surviving
children. Tests cover repeated short-lived roots and actual timeout/lingering
grandchildren. Guarded output creation rejects junctions before creating children.

## Validation

Final command: `powershell -NoProfile -ExecutionPolicy Bypass -File scripts/qualify-release.ps1`.
Final evidence: `build/qualification/release-1c07c0a800ed4a91b3496f407fec4d68/report.json`.

- Complete Debug and Release x64/v143 builds and all regression groups passed,
  including 87 new harness checks in each configuration. The focused harness
  also passed independently. Format check passed all 365 tracked C/C++ files.
- Five serial file stress runs and two measured benchmark runs per configuration
  passed: ten stress runs and 64 layout/phase measurement rows in total. Both
  configurations passed crash-stage (77), recovery (0) and unsafe-path rejection
  (1); independently required exits were checked rather than trusting pass flags.
- Both read-only service probes retained identity/binary provenance and all pending
  VM gates. The 13-file release package plus manifest validated with archive support
  explicitly excluded; no legacy x86 archive DLL was loaded or packaged.
- After completion, all 16 top-level logs and 60 nested artifacts were rehashed,
  all eight native step outcomes rechecked and the repository-input digest found
  unchanged from the run's final fingerprint. No native failure/timeout occurred.
- The report records an uncommitted engineering worktree and retains a clean
  committed candidate gate. This completion note and plan statuses were updated
  after testing; the report does not claim qualification of a clean release commit.

The host was Windows NT 10.0.26300.0. Timings use recently created local disposable
fixtures with uncontrolled cache (unchanged/prune warm); they are not a qualified
baseline comparison. Actual multi-account/logged-off/SCM/task/credential/boot/
provider/compatible archive COM and supported-configuration qualification remains
pending. No service, task, account, credentials or startup setting was installed.
The report intentionally says `pending_external_qualification`, `qualified=false`.
