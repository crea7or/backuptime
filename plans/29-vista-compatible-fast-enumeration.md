# Plan 29: optional faster enumeration with Vista fallback (P2)

Status: pending; follows safety plans.

Benchmark FindFirstFileEx with FindExInfoBasic/large-fetch on supported systems.
Use capability-based fallback to standard enumeration on Vista or unsupported
providers. Do not require Windows 7+ APIs or weaken fresh handle identity checks.
Test unsupported flags, empty/inaccessible directories, EOF errors, masks,
Unicode/case collisions and remote/provider behavior. Measure cold/warm runs;
validate both builds, formatting and staged checks before committing.
