# Plan 49: phase 1 isolated Windows qualification

Status: pending disposable VM.

Parent: plan 47. Dependencies: plan 48; explicit disposable Windows VM.

## Scope

Use an explicitly designated disposable Windows VM with two ordinary accounts and elevated/unelevated administrator sessions. Qualify the LocalService/service-SID broker, task ACLs and password-enrolled owner workers while logged off. Record local/domain/Microsoft-account support separately. User selected harness preparation with VM qualification pending; do not create accounts, install services or register credentialed tasks on the development host.

## Regression and validation gates

Harness validates evidence for both owners and administrator roles, no cross-owner visibility, task/pipe ACLs, logged-off worker identity, network/EFS/profile behavior, service lifecycle and device source; absent evidence fails the qualification gate. Keep credentials out of artifacts.

Use disposable fixtures only. Keep native account/provider qualification distinct
from synthetic or current-token tests. Record exact commands, logs and limitations.
Stage only this plan's intended files, run formatting and staged diff checks, and
make a lowercase completion commit. Never mark a parent phase complete while its
required qualification evidence remains pending.

## Prepared collection harness

Run `powershell -NoProfile -ExecutionPolicy Bypass -File scripts/qualify-service.ps1
-Configuration Release` in each of these real VM sessions: ordinary account A,
ordinary account B, administrator without elevation and elevated administrator.
Keep each unique report directory with the VM/build identity and test transcript.
The script changes no accounts, credentials, tasks or services. It records the
actual token SID/admin status, executable SHA-256, SCM/Task Scheduler connectivity
and device-notification registration result. A normal collection run succeeds
while explicitly recording pending gates; `-RequireQualified` fails closed.
The regression script verifies both behaviors and report provenance.

This harness is the collection baseline, not the complete VM automation. Plan 49
also owns the thin VM-only SCM fixture and task-enrollment/launch driver needed
to exercise the gates below; these must be built and reviewed before their first
explicitly authorized installation. They must execute only disposable probes,
not real backup, deletion, process or power actions. Do not mark a service/task
registration test passed using the read-only capability probe instead.

## Evidence required to complete this plan

1. Record the VM snapshot, Windows version, binary hashes and two distinct owner
   SIDs. Test all ownership commands/read scopes using those actual identities,
   not merely changing names in JSON. A normal user cannot read foreign rows,
   counts, history, paths, exports or notifications, including by guessing IDs.
2. Demonstrate elevated admin visibility and non-elevated/deny-only behavior with
   actual tokens. The Owner column/data resolves stable SIDs and never assigns
   an administrator's identity to a job run on someone else's behalf.
3. Install only the reviewed thin qualification host in the VM as LocalService
   with a service SID. Verify store/pipe/task ACLs, first-instance protection and
   server identity checks. No implicit LocalSystem fallback. Capture native errors
   and exact granted permissions, including denial of client pipe-instance rights.
4. Enroll password-logon, least-privilege owner probes in Task Scheduler using
   Windows credential handling. No credentials in command lines, scripts, JSON or
   logs. Grant the broker only required read/run rights and verify changed task
   principal/executable definitions are rejected.
5. Log owners off, boot/start the broker without UI, launch probes and record the
   resulting worker SID/token and session. A successful service account launch
   under a different SID is a failure. Test expired/incorrect credentials and
   absent batch-logon rights without falling back to another identity.
6. Exercise disposable UNC access, EFS and owner HKCU/profile/environment paths.
   Test S4U's restricted access and interactive enrollment's sign-in requirement;
   qualify local/domain/Microsoft-account combinations separately. Unsupported
   combinations remain explicitly unavailable, not silently weakened.
7. Test start, stop during startup/work, cancellation, worker join, state flush,
   service crash/recovery and actual volume arrival/removal in the VM. Record
   callback/SCM timing and pending/terminal states. Device registration success
   alone is not arrival/removal evidence.
8. Restore the VM snapshot or remove only the explicitly named owned fixtures;
   retain sanitized evidence. Review the evidence before marking phase 1 qualified
   and starting phase 2. No current development-host report can satisfy these gates.
