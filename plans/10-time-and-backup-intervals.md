# Correct time representation and interval decisions

Status: complete. Priority: P1 first. Findings: B06, B07, B08, B09, B12, B25.

Represent every hour without truncation; preserve persisted minute-based event
dates. Pack FILETIME with bitwise operations. Handle unset/legacy 0/1 timestamps,
correct elapsed-time comparison and day duration, and measure full-backup timing
from the last full backup. Add a backward-compatible last-full timestamp if
needed. Validate periodic values and guard division, signed conversion and future
start times even when configuration validation is bypassed.
Correct Unix conversion to use 64-bit multiplication and reject pre-epoch unsigned
underflow. This additional finding surfaced while tracing the calendar conversion.

Regressions: all 24 hours, minute/date/weekday round trips, FILETIME round trip,
unset and legacy timestamps, interval boundaries for minutes/hours/days/counts,
incremental backups between full backups, zero/invalid/large periods and future
events. Run Debug/Release tests and formatting checks.
Commit: fix event times and full backup intervals.

Implemented: internal calendar data now uses 33 bits in uint64_t, while JSON keeps
the same Unix-minute representation. Invalid/unrepresentable times are rejected.
FILETIME packing retains both halves; legacy 0/1 values become unset. The optional
time_of_last_full_backup key measures elapsed time from a successful full backup;
old files without it establish a full baseline on the next configured interval.
Count mode means N successful incremental backups between full backups. Interval
math uses 64-bit seconds and guarded subtraction; zero values, invalid enums and
future activation dates cannot crash or trigger early. The event dialog honors
failed validation. Unix conversion no longer truncates post-2038 seconds.

Debug and Release v143 suites pass, including all-hour save/load, maximum year,
leap date, post-2038 and pre-epoch conversions, zero/negative/overflowing periods,
future/yearly events, minute/hour/day/count boundaries, clock rollback, incremental
backups between full backups, FILETIME round trips and legacy migration. Formatting
passes for all 242 tracked C/C++ files. v120/Vista runtime and interactive MFC
dialog validation remain unqualified on this host.
