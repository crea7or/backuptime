# Correct event handling, editing and action results

Status: pending. Priority: P2. Findings: B14, B15, B16, B21, B22, B23, B24.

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
