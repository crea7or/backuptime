# Preserve Core during job shutdown

Status: pending. Priority: P1. Findings: B01.

Wait for all job workers while the global Core observer still points to the live
object, then destroy Core. Keep repeated deletion harmless. Inspect final settings
save ordering and document any additional UI/updater lifetime work in plan 15.

Regression: start a real job, wait until its action is active, delete Core while
the action sleeps, and prove the action can still access Core and log its result.
Assert shutdown joins the worker and clears Core only afterward. Run Debug and
Release regression suites and formatting checks. Commit: fix core lifetime during
job shutdown.
