# Plan 26: compact Sync manifests and prune preparation (P2)

Status: pending; follows safety plans.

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
