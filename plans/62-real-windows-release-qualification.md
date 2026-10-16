# Plan 62: real Windows release qualification

Status: pending designated disposable VM, compatible x64 archive DLL and baseline.
Child of plan 57; depends on plan 49 and plan 61's evidence harness.

1. Record the VM snapshot, OS/SDK/toolset and exact source/binary/package hashes.
   Exercise ordinary A/B and elevated/filtered admin with real tokens. Retain
   owner-only reads/writes/counts/history/export/notification denial evidence.
2. In that VM only, qualify protected install/enrollment, LocalService restricted
   SID, SCM/task/pipe/store/metadata ACLs and logged-off password owner launch.
   Verify the broker cannot poison elevated rollback tools or change task actions.
3. Qualify supported local/domain/Microsoft-account types separately, credential
   expiry and batch-logon denial, owner profile/HKCU/environment, UNC/EFS, sparse/
   stream/ACL/read-only fidelity and actual device arrival/removal.
4. Exercise boot without UI, logoff/session switching, SCM recovery, graceful stop
   during copy/archive/pause/message, real process termination and durable uncertain
   intents. Reconnect never replays accepted destructive work. OS power loss and
   unsupported providers remain explicit limits unless tested separately.
5. Test install/upgrade/migration, repeated interrupted cutover, owner enrollment,
   stopped rollback and retained-data uninstall against verified original fixtures.
   Capture policy denial attempts as well as positive operation. Never use real
   user backup/delete/process/power data or persist credentials in evidence.
6. Run an actual compatible x64 7z COM adapter creation/extraction/byte round trip,
   error/cancel handling and owner/provider scenarios; PE checks or mocks alone do
   not qualify ABI or fidelity. Never load an untrusted DLL on the development host.
7. Compare throughput and sampled resources against a reviewed qualified baseline
   on matched hardware, filesystem, datasets, build and cache conditions. Review
   all evidence and publish supported configurations/limitations before release.

Current development-host reports cannot complete this plan. No VM, account,
service, task, credential or startup mutations are authorized on that host.
