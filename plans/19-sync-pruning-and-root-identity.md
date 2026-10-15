# Plan 19: sync overlap and stale deletion safety (P1)

Status: complete; follows plan 18.

Findings:
- Root overlap is checked only using final pathname strings. Provider aliases
  (for example different SMB share names) need not resolve to equal strings;
  supplement names with directory identities and ancestor comparisons. This is
  a code-level gap; real alternate-share reproduction needs an SMB fixture.
- Pruning uses the initial source scan even if the source changes during copy.
  A newly present source counterpart can therefore lose its target copy.
- Target entries are deleted by names from an old manifest, including entries
  replaced since enumeration. Only the originally inspected object is eligible.
- The unchanged fast path accepts equal-metadata target hard links, including a
  link directly to the corresponding source file. Later target edits then alter
  source data. Such links must be replaced even when size and time match.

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

Implemented handle identities for manifest entries and root/ancestor comparisons.
Providers without usable identities fail closed. Source files must still match
their scanned identity/metadata when opened. A fresh source scan, including
exclusions, must match before pruning. Each deletion rechecks source absence and
the original target identity/metadata; file/directory removal uses that handle.
Pruning stops on the first stale/inaccessible entry. Equal-metadata target hard
links are replaced; source read handles close after native copying so replacing a
target link to that same source is possible without writing source data.

Validation: full x64 v143 Debug/Release builds and all regression groups passed.
Eleven deterministic fixtures cover source additions, modifications/replacement,
changed exclusions, changes before opening a later source file, late counterparts
before file/directory deletion, replaced target files/directories and in-place
target edits. A same-source hard-link fixture verifies that editing the target
after Sync no longer changes the source. Existing tests cover equal/nested roots,
short-path aliases, missing descendants and junction rejection; identity overlap
checks run before the supplementary path comparison. All 246 tracked C/C++ files
pass formatting; staged diff check passed. Only build/tests fixtures were used.

Real alternative SMB-share names were not reproduced locally. Physical volume,
drive/DOS-device remapping and remote-provider behavior remain qualification
limits; this is not a guarantee against privileged mount/namespace manipulation.

Commit: validate sync identities before pruning targets.
