# Join updater workers and consume complete HTTP responses

Status: pending. Priority: P2. Findings: B19, B20; UI lifetime follow-up to B01.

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
