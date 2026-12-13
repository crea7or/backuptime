# Active Jobs

1. Inspect the main-tab layout and the schedule runner's job lifecycle.
2. Expose thread-safe snapshots of running schedules and their current actions, with cancellation by job ID.
3. Add Active Jobs immediately before Messages, with the action icon and a per-row icon-only Stop button.
4. Add regression coverage for job progress and cancellation, then build and run the tests.

## Follow-up

- Refresh the tab on job lifecycle notifications and apply the shared grid preference.
- Cancel at safe checkpoints, join workers before releasing their state, and move worker requests for UI and settings persistence onto the controlling thread.
