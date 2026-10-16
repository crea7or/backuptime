# Plan 44: exercise editor DDX and service/application failures

Status: complete.

Review findings: editor rejection is injected before production DDX and modifies
members rather than actual controls, so assertions do not prove rejection after
field exchange. Successful action editor checks cover only alias/description for
several actions. Language combo order, menu IDs/captions and tooltip content are
claimed but only count/nonempty are asserted. Startup catalog checks stop after
two entries; corrupt startup data is not compared after failed save. HTTP disk
tests use uniform bytes and cover no short reads or failures after partial input.

Reject after real DDX, edit actual controls, add independent action option/payload
checks and unavailable-hibernation initialization/cancel coverage. Assert exact
localized presentation, all catalog entries and corruption preservation. Add
patterned short-read, partial-error, cancellation, invalid-reader and output-open
failure cases. Correct the inventory's gap-closure claims and document remaining
UI/native qualification limits. Validate full Debug/Release and formatting, then
make a lowercase commit.

Rejection now follows real field exchange and uses actual controls; independent
payload and Copy/Sync/Archive/Power option assertions cover previously unchecked
values. Three native DDV boundary cases capture expected MFC prompts through the
regression CWinApp and verify earlier fields are not published. Unavailable
hibernation initialization/cancel is covered. Test bootstrap initializes the font
snapshot as well as loaded settings. Editor scenarios increased from 33 to 41.

Localized menu captions/IDs/separators, combo values/order and tooltip text are
checked explicitly, including preservation after failed language activation.
Message clones/loads check text independently and reject malformed loads without
changing saved state. Startup checks all action types/order and exact corrupt
bytes after a rejected save. Download tests use 20,000 patterned bytes in 37-byte
chunks, then partial-read/count/cancellation failures, invalid callbacks, locked
output and empty EOF. Application scenarios increased from 25 to 31.

Validation: full v143 x64 Debug/Release passed (build/p44-{debug,release}.log).
Final additional message assertions passed focused Debug services and full
Release; formatting passes all 264 tracked C/C++ files. Coverage documentation
now distinguishes scenario inventory from measured coverage and records native
DDV/picker, disk-full/flush, visible startup and external-provider limits.

The nested file-action cancellation gap found during this review is recorded in
plan 46 for its own production fix and regression commit.

Commit: strengthen editor validation and service failure coverage.
