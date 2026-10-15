# Plan 25: owned persistence temporaries (P2)

Status: pending; follows P1 plans 21–24.

Replace GetTempFileName plus unverified OPEN_EXISTING with exclusive owned
creation. Reuse verified-handle publication and cleanup; preserve current JSON
schema, failed-load save guards, checked flush/close and atomic replacement.
Test name substitution, partial writes, flush/close/rename failures and recovery,
including exceptions. Preserve old configuration on failure. Validate both
builds, formatting and staged diff checks, then make a lowercase commit.
