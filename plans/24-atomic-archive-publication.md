# Plan 24: preserve the last good archive (P1)

Status: complete; follows plan 23.

The adapter opens the final archive with CREATE_ALWAYS before compression; a
later read/compression/write failure destroys an existing archive. Existing DLL
factory checks cover only failures before this point.

Create an exclusive owned temporary output in the destination directory. Check
compression result, callback failures, flush and close before publishing through
verified handles. Keep previous output unchanged on every failure. Guard archive
destinations, reject source/output overlap and keep adapter changes separate from
bundled SDK code. Add deterministic adapter/stream failure injection without
requiring a compatible real archive DLL for regression execution.

Test partial writes, compression/source failures, failed publication, read-only
hard links and successful publication/cleanup. Run both builds/format/staged
checks. Real compatible x64 7z.dll and Vista qualification remain separate.

The adapter now retains an exclusive StagedFile beside the final output. Native
input streams verify captured identities/metadata without following reparse
points and deny source writes/deletion while read. Output streams check partial
writes, zero progress, seek/resize, flush and close; read/write/callback failures
remain sticky even if a compressor returns S_OK. Exceptions remove only owned
temporary output. A successful guarded rename publishes the completed archive.
Read-only output is preserved; replacing an ordinary output hard link changes
only that name. Source/output identity aliases are rejected before staging.

Archive actions reuse Copy's root preflight before any destination creation and
pass the active destination guard to the adapter. Root overlap, missing nested
outputs and junction destinations fail closed. Directory links remain excluded;
source file reparse points and side-volume output are explicitly unsupported
rather than following links or creating unguarded output. No bundled SDK files
were changed. Shared temporary naming/publication now preserves a drive-root
parent as C:\\ instead of the drive-relative C: spelling.

Regression coverage uses a COM compressor fixture through real application
callbacks/streams: successful seek/resize and short writes, compression failure,
partial disk-full and zero writes, flush/close errors, missing/replaced sources,
read errors, callback errors, side-volume requests, invalid seeks, exceptions,
locked publication, foreign temporary names, read-only output, hard links and
source aliases. Every failed scenario preserves the previous archive and cleans
only owned output. Additional action tests reject equal/nested/ancestor roots and
junctions before another destination is created. Missing DLL/export tests pass.

Qualification: real compression format/round trips require a compatible x64 DLL;
the deterministic compressor fixture does not qualify that ABI/runtime. Native
replacement and unchanged persistence tests showed intermittent host failures
during stress runs; plan 31 records the evidence and investigation scope.

Validation: v143 x64 Debug and static Release builds and all regression groups
passed, including all 19 adapter fault/success scenarios and destination
preflight cases. All 248 tracked C/C++ files pass scripts/format.ps1 -Check;
staged diff check passed. The v120 build was attempted and fails with MSB8020
because the Visual Studio 2013 tools are absent. Vista runtime, real x64 archive
DLL, physical/remote providers and crash/power-loss durability remain unqualified.

Commit: publish archives only after checked completion.
