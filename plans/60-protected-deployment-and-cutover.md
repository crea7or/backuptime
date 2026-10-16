# Plan 60: protected deployment and cutover

Status: in progress; plan 59 engineering complete. Child of plan 56.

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
