# x64-only Windows Vista and later

Status: implementation completed (2026-10-12); target-runtime qualification pending.

1. Keep the Vista-capable v120 toolset and C++11-compatible source; convert both
   solution configurations, MIDL targets and output directories to x64 only.
2. Require _WIN64, set WINVER/_WIN32_WINNT to 0x0600 and PE subsystem to 6.00;
   embed an amd64 manifest with Vista and later compatibility declarations.
3. Audit pointer-sized window/list data, SDK callbacks and byte-count conversions.
4. Retire the VC6 x86 build files. Ensure build output does not copy the old x86
   7z.dll. Document the need for an ABI-compatible Vista-capable x64 DLL.
5. Provide repeatable local build/PE checks; compile Debug and Release with a v143
   override where available. Run default-toolset validation and report absence.
6. Commit with a lowercase message after these source/build changes are validated.

Qualification gate: build with v120 plus MFC on an appropriate host, supply and
test an x64 7z.dll, then run Vista x64 and modern Windows smoke tests for startup,
save/reload, scheduling, copy, delete and archive/restore. Local v143 builds must
never be described as Vista-qualified binaries.

Implemented x64-only solution/project, isolated outputs, amd64 manifest, Vista API
and subsystem baseline, pointer-sized list data/timers/dialog results/RichEdit
cookies, safe file-handle conversion and checked JSON byte counts. Removed the
obsolete VC6 x86 projects and invalid x86 optimization pragma. Build copies language
resources without legacy DLLs. scripts/build.ps1 checks PE architecture/subsystem.

Validation: v143 Debug and Release builds passed with explicitly allowed legacy
warnings. No pointer-truncation C4302/C4311/C4312 warnings remained. Extracted the
release manifest and verified amd64, common controls, asInvoker and supported OS
declarations. Default v120 build reports MSB8020 (toolset absent). Remaining size
and legacy style warnings are recorded for the std/style plans. No application
actions were executed against user data; Vista execution and archive DLL remain
the qualification gate above.
