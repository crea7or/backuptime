# Plan 28: bound temporary stream and guard resources (P2)

Status: complete; follows plan 27.

Measure retained directory/alternate-stream handles. Release completed native
stream handles after checked flushing while preserving required file identity
protection. Add resource-budget diagnostics before mutation; preserve directory
guards instead of dropping handles to satisfy a cap.

Test many alternate streams/directories, empty/read-only streams, injected handle
exhaustion, cleanup and failed-copy pruning suppression. Record handle/memory
measurements, validate Debug/Release and formatting, then commit lowercase.

Native copy now flushes and checks closure of each completed stream at the next
stream-switch callback, retaining at most one duplicate stream handle regardless
of alternate-stream count. Final flush/close remains mandatory before publishing;
callback cancellation/allocation failure removes only owned temporary output.

Directory guards have a scoped per-execution-thread ledger and a default ceiling
of 16384 handles. Reservation precedes opening a guard and creating each missing
destination directory; failures release reservations. Existing guards stay held
until their normal release. Exhaustion reports a bilingual diagnostic and fails
closed. A scoped limit override supports deterministic qualification, and usage
statistics record current/peak guards and retained copy streams.

Regression fixtures hit a 12-guard ceiling while scanning 32 child directories,
assert no copy/prune/progress and zero leaked guards, then retry successfully.
Another fixture copies 24 populated and one empty alternate stream from a
read-only hidden file while retaining exactly one stream handle (previously up
to 26), verifies every stream and injects callback allocation failure. Source
and previous target bytes survive with no retained stream/guard handles.
Actual kernel handle exhaustion and process peak memory remain plan 31 work.
One initial Debug run hit the pre-existing intermittent force-Sync replacement
failure; the retained log is build/p28-debug.log, and a serial full rerun passed.

Validation: full v143 x64 Debug/Release regression suites passed; formatting of
all 248 tracked C/C++ files and staged diff checks passed. Vista/v120 and remote
providers remain unqualified. Counters measure adapter resources, not all process
or provider-owned handles.

Commit: bound directory guards and release completed copy streams.
