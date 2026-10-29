# Official 7-Zip dependency

Version **26.05**, released 2026-10-21, obtained from the
[official download page](https://www.7-zip.org/download.html), which links the
[ip7z/7zip release](https://github.com/ip7z/7zip/releases/tag/26.05).
No forks, repackaged distributions or unofficial download sites are used.

- `sdk/`: unmodified upstream headers, preserving their original layout, and
  upstream license notices. Only the transitive header dependencies needed by
  the adapter are included. Its local formatting policy preserves upstream bytes.
- `runtime/x64/7z.dll`: official archive engine; copied beside BackUp.exe by both
  MSBuild configurations. `7z.exe` is the official CLI used for independent
  integrity/extraction regression checks; it is not copied into application output.
- `upstream/7z2605-src.tar.xz`: the complete corresponding official source archive,
  including build instructions, preserved alongside the binaries for source access.
- `provenance.json`: exact URLs and SHA-256 records. The downloaded source,
  installer and extraction-tool hashes were also checked against the official
  GitHub release asset `digest` fields. These pins establish reproducible inputs;
  a locally calculated hash alone does not authenticate an upstream publisher.
- `seven_zip_archive.*` and `com_support.h`: application-owned adapter, separate from the SDK.

The application loads `7z.dll` with `LoadLibraryExW` and obtains the archive factory
through `CreateObject`. The compression engine is a separate shared library;
no compression engine sources or static library are linked into BackUp.exe.

See [upstream License.txt](sdk/License.txt), [LGPL terms](sdk/copying.txt) and
[unRAR restriction](sdk/unRarLicense.txt). Preserve these notices and access to the
corresponding source when redistributing the runtime. This repository's complete
source archive is also available from the pinned official URL in the manifest.
Both builds copy the notices, license texts and corresponding source archive into
`licenses/7zip/` beside the application output. Distribute them with the DLL.
The [official developer FAQ](https://www.7-zip.org/faq.html) describes the 7-Zip
acknowledgment, GNU LGPL notice and source-website link required in documentation.

`scripts/check-7zip.ps1` checks every vendored input and both runtime PE versions
and architectures before every MSBuild build. The build is offline.
`scripts/restore-7zip.ps1` explicitly downloads the pinned official installer and
extractor, checks both hashes **before execution**, extracts only the runtime files,
verifies their hashes and restores them without installing software or changing
registry settings. Download/extraction evidence remains under `build/vendor/`.

The adapter has no automated tests on this branch. To check it by hand, archive a
few files from the application and run `7zip/runtime/x64/7z.exe t <archive>`.
