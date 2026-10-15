# Plan 30: explicit backup fidelity and live-data policies (P2/P3)

Status: pending; follows safety plans; design and provider qualification required.

Make decrypted-destination fallback explicit, preserving existing readable
settings. Define per-action treatment of EFS, ACLs, alternate streams, sparse
files, links, timestamps and attributes. Offer optional content verification for
equal-size/time files; keep the documented incremental comparison available.
Design optional VSS writer-coordinated snapshots for live application data.

Add policy/round-trip tests and provider integration fixtures. Distinguish simple
file completeness from application-consistent snapshots and power-loss durability.
Use Vista-compatible APIs/source and bilingual UI; document unsupported cases.
Commit independently reviewable implementation phases after their tests pass.
