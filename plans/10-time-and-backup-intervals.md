# Correct time representation and interval decisions

Status: pending. Priority: P1 first. Findings: B06, B07, B08, B09, B12.

Represent every hour without truncation; preserve persisted minute-based event
dates. Pack FILETIME with bitwise operations. Handle unset/legacy 0/1 timestamps,
correct elapsed-time comparison and day duration, and measure full-backup timing
from the last full backup. Add a backward-compatible last-full timestamp if
needed. Validate periodic values and guard division, signed conversion and future
start times even when configuration validation is bypassed.

Regressions: all 24 hours, minute/date/weekday round trips, FILETIME round trip,
unset and legacy timestamps, interval boundaries for minutes/hours/days/counts,
incremental backups between full backups, zero/invalid/large periods and future
events. Run Debug/Release tests and formatting checks.
Commit: fix event times and full backup intervals.
