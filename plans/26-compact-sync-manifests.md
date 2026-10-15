# Plan 26: compact Sync manifests and prune preparation (P2)

Status: complete; follows plan 25.

Measure file/directory scan time, peak memory and metadata calls. Replace full
WIN32_FIND_DATA records with compact attributes, size/time and identity fields.
Compare the source verification scan against the existing manifest without
retaining a third full tree. Compute eligible deletion candidates first. Preserve
fresh verification before any deletion and explicitly retain the promised
post-copy consistency behavior on runs with no candidates.

Benchmark ordered maps versus sorted contiguous records before choosing a new
container; preserve ordinal case comparison, duplicate detection, exclusions and
child-before-parent deletion. Run safety regressions and both builds. Record
before/after measurements and qualification limits before a lowercase commit.

Additional model-size finding from the P1 snapshot work: ItemFile inherits the
base no-op SetSize/GetSize implementation. Folder-size estimates therefore do
not retain enumerated file lengths, although copy/delete byte statistics use
fresh metadata independently. Add real file-size storage and large-file
regressions when qualifying manifest/resource estimates.

Retained records now contain one identity/metadata snapshot plus a verification
bit: 56 bytes instead of 644 on this x64 build. The verification scan matches
each existing record once, rejects duplicate/changed/new/missing names and retains
no third tree. Deletion candidates are prepared before verification; empty
candidate sets still trigger source verification when mirroring is enabled.
Read-only/exclusion/link/order and stale-deletion checks are unchanged. Scan
statistics expose record bytes, retained/verified records and metadata calls.

ItemFile now stores full 64-bit enumerated lengths. A real 5 GiB + 17 byte sparse
fixture plus a small file verifies total/largest estimates without allocating or
copying gigabytes. A 160-file mirror asserts two retained trees (320 records),
160 verification visits and 480 metadata reads on an unchanged run. Existing
mutation/pruning regressions and a new no-candidate source-change case pass.

Measured Release on this host: 160-file copy 455 ms, unchanged mirror 54 ms.
A 4000-key ordered-map/sorted-vector comparison measured build 1659/1136 us and
32000 lookups 6761/6164 us; Debug favored the map. Retain the ordered map: the
small host-dependent lookup difference does not justify rewriting streaming
duplicate detection, stable deletion iterators and verification mutation. The
large record/third-tree reduction is independent of that choice. These are warm
local samples, not provider throughput or a claim of end-to-end speedup.

Validation: v143 x64 Debug/Release builds and all regression groups passed;
formatting of all 248 tracked C/C++ files and staged checks passed. Vista/v120,
provider and process peak-memory qualification remain open under plan 31.

Commit: compact sync snapshots and retain file size estimates.
