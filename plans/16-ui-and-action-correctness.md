# Correct event handling, editing and action results

Status: complete. Priority: P2. Findings: B14, B15, B16, B21, B22, B23, B24, B28.

Implement coordinated delete-after-trigger with safe ownership and accepted-job
semantics. Dispatch device removal from cached context without querying a missing
volume; validate notification inputs. Reset disabled periodic settings and honor
dialog validation. Edit a schedule copy and publish only on OK. Propagate process
launch failures; pass power flags in the flags argument. Convert rich-edit text
using consistent UTF-16/byte sizes and a documented output contract.

Regressions: accepted/failed job start and schedule deletion, synthetic arrival/
removal notifications, periodic toggle, edit commit/cancel, mocked process/power
calls, Unicode/empty/multiline rich-edit conversion. Never execute power actions.
Run Debug/Release tests and formatting checks.
Commit: fix schedule editing events and action results.

Implemented accepted-job results from JobsContainer and Schedule. A failed or
throwing submission restores the matched event's activation time and leaves the
schedule intact, allowing same-minute retries. The schedules container removes
UI observers before releasing one-shot schedule ownership and handles adjacent
deletions without skipping entries. Both UI event entry points use this path and
save after automatic deletion. Jobs retain independent snapshots. Activation
metadata is prepared before submission and published only after acceptance.

Device notification handling validates null/short/non-volume headers and drive
masks, splits multi-volume messages, and caches names at startup/arrival. Removal
uses cached names without querying the departed volume. Unknown names are empty,
so explicitly named filters require known matching labels. EventDevice rejects
invalid context and clears stale results. Volume probing suppresses critical-error
prompts while preserving the previous process error mode.

Schedule editing uses a deep working copy and publishes only on OK. Schedule
dialog handlers honor failed UpdateData. Periodic configuration validates enabled
intervals and resets disabled settings; a default day radio selection permits
enabling periodicity on an existing one-time event. Process actions propagate
ShellExecute results with pointer-sized comparisons. Power actions validate the
operation, check preparation, put EWX_FORCE in flags and use a planned application
reason; failed exit/hibernate requests clear silent-shutdown state.

Rich-edit conversion now returns malloc-owned UTF-16LE, CRLF paragraph separators,
and a byte length excluding the wchar_t terminator. Empty text succeeds. Hidden
list creation exposed B28: GetColumnsCount dereferenced a missing header during
control initialization. The header lookup is now guarded and regression-covered.

Validation: Debug and Release v143 application builds and all regression groups
passed; formatting checked all 242 C/C++ files and staged diff checks passed.
Tests cover accepted/rejected/throwing submissions, neighboring deletion, retained
worker snapshots, same-minute retry, edit commit/cancel, synthetic cached-device
notifications and invalid headers/masks/context, periodic settings, actual hidden
dialog validation/toggling, mocked process and all power/hibernate results, and
hidden rich-edit Unicode/surrogates, CRLF, empty text, selection and invalid-window
behavior. Dialog templates have WS_VISIBLE removed and tests verify they stay
hidden. No real process launch, shutdown, hibernation or device removal is invoked.
Physical device notifications, interactive UI workflows, power requests, v120 and
Vista runtime remain unqualified.

References: [ExitWindowsEx arguments](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-exitwindowsex)
and [rich-edit text sizing](https://learn.microsoft.com/en-us/windows/win32/api/richedit/ns-richedit-gettextlengthex).
