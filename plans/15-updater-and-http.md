# Join updater workers and consume complete HTTP responses

Status: complete. Priority: P2. Findings: B19, B20; UI lifetime follow-up to B01.

Own updater workers, cancel/finish them before service/Core/window destruction,
and use the proper MFC/COM worker initialization. Avoid deadlocking shutdown on
worker-to-UI messages. Save final settings after running backup jobs complete.
Read memory HTTP responses until EOF with checked capacity and errors; never
report a truncated response as complete.

Regressions: shutdown during an active controlled updater, cancellation/error
paths, multi-chunk/empty/oversized/interrupted responses through a deterministic
reader seam or local server. No live updates or user-profile mutation. Run
Debug/Release tests and formatting checks.
Commit: own updater lifetime and read complete http responses.

Implemented an owned MFC worker (created suspended with auto-delete disabled),
COM initialization, a stop event and idempotent join. Workers use snapshots and
raw file I/O without Core access, dialogs or synchronous window messages. The UI
timer consumes completed results and owns update dialogs. Accepted exit stops the
updater before destroying its window; service destruction also joins. Application
shutdown waits for backup jobs before its final settings save.

HTTP memory reads continue through successful EOF, use a spare NUL byte and probe
EOF when capacity is reached. Oversized, failed and cancelled reads clear partial
content; LastReadSucceeded distinguishes empty success from error. Updater build
responses require exactly five digits, and release notes use the actual response
length. Network calls have connection/send/receive timeouts and cooperative
cancellation between calls; shutdown still waits for any in-flight synchronous
WinINet operation to return. Failed installer downloads remove the temporary file;
replacement is checked instead of deleting the old installer first.

Validation: Debug/Release v143 application builds and all regressions passed;
formatting and staged diff checks passed. Deterministic readers cover multiple
chunks, exact capacity, empty EOF, overflow, malformed lengths, interruption and
cancellation. Controlled MFC workers cover active/repeated shutdown, duplicate
start, completion and exceptions. Tests perform no live update requests or UI
prompts. Live network/download UI, v120 and Vista remain unqualified.

References: [MFC worker creation](https://learn.microsoft.com/en-us/cpp/parallel/multithreading-creating-worker-threads)
and [WinINet EOF contract](https://learn.microsoft.com/en-us/windows/win32/api/wininet/nf-wininet-internetreadfile).
