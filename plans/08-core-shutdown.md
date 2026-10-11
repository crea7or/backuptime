# Preserve Core during job shutdown

Status: complete. Priority: P1. Findings: B01.

Wait for all job workers while the global Core observer still points to the live
object, then destroy Core. Keep repeated deletion harmless. Inspect final settings
save ordering and document any additional UI/updater lifetime work in plan 15.

Regression: start a real job, wait until its action is active, delete Core while
the action sleeps, and prove the action can still access Core and log its result.
Assert shutdown joins the worker and clears Core only afterward. Run Debug and
Release regression suites and formatting checks. Commit: fix core lifetime during
job shutdown.

Implemented: DeleteCore joins jobs before unique_ptr::reset clears the global
observer. The regression starts an active action that logs during shutdown and
checks both completion and repeated deletion. Debug and Release v143 suites pass;
all 242 tracked C/C++ files pass formatting. Updater/UI lifetime and final save
ordering remain explicitly assigned to plan 15. Vista/v120 runtime qualification
is unavailable on this host.
