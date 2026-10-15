# Plan 24: preserve the last good archive (P1)

Status: pending; follows plan 23.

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
