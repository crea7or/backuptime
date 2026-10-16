# Plan 60: protected deployment and cutover

Status: engineering complete; VM/account/provider qualification pending in 49/57.
Child of plan 56. No machine installation performed on the development host.

1. Add a protected machine execution-owner gate shared by service and offline
   migration. A deployment lock serializes installers; a durable pending marker
   prevents admission after incomplete replacement. Verify build/protocol before
   activation and retain previous state/configuration/package evidence.
2. Build explicit elevated install/upgrade/enroll/rollback/uninstall entry points.
   Use fixed protected Program Files/ProgramData roots and quoted absolute SCM
   paths. Use LocalService with a restricted service SID; refuse unsafe existing
   paths, binary/provider mismatches and unverified legacy scheduler quiescence.
3. Provision fixed owner task actions at least privilege with protected ACLs and
   no triggers. Store passwords only through Task Scheduler, never files or logs.
   Verify stopped tasks/processes before upgrade and retain original user/backup
   data on uninstall. Keep downloaded updates behind explicit installer invocation.
4. Stage and validate before cutover; stop admission, cancel/join workers, retain
   rollback data, publish, then activate. Failures stay stopped/pending. Rollback
   exports compatible owner configurations and never starts a monolith on its own.
5. Add injected workflow/crash/rollback/ACL/package tests and native gate/path
   fixtures. Never apply machine installation on this development host. Run both
   builds/regressions/format and make a lowercase completion commit. Actual VM,
   task/account/provider and x64 archive-DLL qualification remain in plans 49/57.

Implemented fixed-root elevated install/upgrade/enroll/rollback/uninstall, a
read-only default entry point with explicit disposable-VM live gate, bounded
hash/resource-version packages, protected SCM/owner task policy, machine execution
ownership and strict active-marker/build negotiation. Offline checks never admit
or replay jobs. Complete candidate/recovery packages precede replacement/pending
ID changes; interrupted files remain separate evidence. Recovery digests bind to
protected intent/markers; unsafe ACL/access failures stop selection. Rollback
exports current owners and leaves execution disabled; uninstall retains all user,
backup, configuration, package and migration evidence.

Runtime state permissions are distinct from privileged deployment policy. The
broker cannot mutate binaries/activation/configuration, replace admin metadata
through parent rights, or poison elevated rollback journals. New files have
explicit protected owner/DACL policy, without SACL privilege. Native host pins now
participate in directory delete sharing while permitting checked child publication;
native diagnostics survive handle cleanup. Gate/config pins release only after
executors/store close and before SCM reports stopped.

Validation: full Debug/Release regressions plus focused deployment/host checks.
Final full logs: `build/p60-complete-debug.log`, `build/p60-complete-release.log`.
Deployment tests cover 482 checks; host 511 checks/12 groups; IPC 722/12; hidden
client 150. Formatting checks all 365 tracked C/C++ files. The release package
builder was exercised with explicit archive exclusion; five resource versions
match. Early failed logs are retained separately, including the attributes-only
directory-pin regression and an unwanted audit-privilege request fixed by limiting
security-descriptor sections to owner/DACL.

Native tests use disposable current-token files; machine hooks are injected.
They do not qualify actual SCM/task registration, restricted-token filesystem
rights, logged-off/multiple accounts, credential/batch-logon policy, boot/recovery,
OS power loss, network/EFS/device providers or a real x64 archive DLL. Unmanaged
legacy scheduler shutdown remains an explicit verified operator precondition;
historical binaries cannot honor the new execution gate. See docs/deployment.md.
