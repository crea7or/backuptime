# Plan 59: owner-bound legacy migration

Status: engineering complete. Child of plan 56; account/VM qualification remains pending in plans 49/57.

1. Validate a complete bounded legacy schedule collection. Reject authority fields
   in input; never infer ownership from file paths, aliases or embedded JSON.
2. Add one atomic owner-bound import mutation with durable exact-envelope replay.
   Imports start disabled; foreign-owner import requires an elevated administrator
   and explicit owner confirmation. Retain payloads, filters, options and order.
3. Provide an authenticated migration CLI and explicit offline staging/export for
   the elevated deployment workflow. Preserve original bytes in private no-follow
   snapshots with SHA-256 manifests before changing service state. Reject unsafe
   links, oversized data and active/uncertain workers. Never write backup payloads.
4. Export owner-scoped legacy-compatible configuration; preserve source receipts
   and review requirements. Interrupted or expired requests require explicit
   reconciliation, never a new automatic request ID.
5. Test malformed ownership/schema, multi-owner isolation, atomic validation and
   store faults, replay/restart, unchanged payload/order, disabled imports, snapshots
   and export using disposable fixtures. Run Debug/Release and formatting, then
   make a lowercase commit. Real multi-account qualification remains pending 49/57.

Implemented atomic disabled imports, authenticated owner-scoped export, immutable
private migration bundles, exact-envelope replay, SHA-256 manifests and elevated
offline multi-owner staging. Duplicate owner collections require explicit operator
reconciliation rather than an ambiguous merge. The CLI never accepts a server-side
source path or modifies backup payloads.

Validation: full Debug/Release passed (`build/p59-full-debug-1.log`,
`build/p59-full-release-1.log`); final CLI smoke and Debug build passed separately.
Focused IPC passed 722 checks/12 groups; final host Debug/Release passed 488 checks/
12 groups including the last duplicate-owner guard. Native fixtures prove private
ACL refusal, pinned snapshots and cross-process execution-gate exclusion under the
current token. They do not qualify real service/account rights, logged-off execution,
network/EFS providers or an actual x64 archive DLL. Formatting checked 361 files.
