# Plan 19: sync overlap and stale deletion safety (P1)

Status: pending; follows plan 18.

Findings:
- Root overlap is checked only using final pathname strings. Provider aliases
  (for example different SMB share names) need not resolve to equal strings;
  supplement names with directory identities and ancestor comparisons. This is
  a code-level gap; real alternate-share reproduction needs an SMB fixture.
- Pruning uses the initial source scan even if the source changes during copy.
  A newly present source counterpart can therefore lose its target copy.
- Target entries are deleted by names from an old manifest, including entries
  replaced since enumeration. Only the originally inspected object is eligible.

Implementation: record handle identities, compare root/ancestor identities before
mutation, verify source metadata/identity at copy and rescan before pruning,
check source counterparts immediately before deletion, and bind deletion to the
scanned target identity. Recheck exclusion changes and root accessibility.

Regression coverage: source additions/replacements during a run, replaced target
files/directories, alias/nested-root rejection, and preserved target/progress on
failure. All filesystem fixtures stay under build/tests.

Limits: a mirror is not a cross-filesystem transaction. Continuously changing
inputs can fail safely and require retry; namespace changes after the final
individual check cannot be made atomic with ordinary Vista file APIs.

Validation: x64 v143 Debug/Release regressions, formatting, staged diff check;
v120/Vista and real SMB/provider qualification remain open.
