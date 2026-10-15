# Plan 28: bound temporary stream and guard resources (P2)

Status: pending; follows safety plans.

Measure retained directory/alternate-stream handles. Release completed native
stream handles after checked flushing while preserving required file identity
protection. Add resource-budget diagnostics before mutation; preserve directory
guards instead of dropping handles to satisfy a cap.

Test many alternate streams/directories, empty/read-only streams, injected handle
exhaustion, cleanup and failed-copy pruning suppression. Record handle/memory
measurements, validate Debug/Release and formatting, then commit lowercase.
