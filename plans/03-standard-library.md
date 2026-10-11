# Standard library ownership and container optimization

Status: implementation completed (2026-10-12); v120/Vista qualification pending.

1. Audit actual usage and deletion/copy semantics before replacing classes.
2. Replace CEOArray and unused CEPtrArray/CEPtrAutoArray with standard owning
   containers and explicit iteration. Use vector<unique_ptr<T>> for stable object
   addresses and compact ordered iteration. Preserve schedule/action order and
   deep-copy semantics. Avoid repeatedly erasing element zero during destruction.
3. Replace suitable MFC arrays (control IDs, window observers, temporary strings)
   with vectors. Retain MFC window classes, CString at Windows/UI boundaries,
   registry/CTime adapters and 7-Zip COM SDK types where std is not equivalent.
4. Replace manual critical-section locking with std::recursive_mutex and RAII;
   audit worker publication/lifetime and atomic flags. Preserve reentrant locking.
5. Replace the HTTP malloc buffer with vector storage; retire unused buffer code.
6. Optimize language lookup after checking duplicates and ordering. Measure
   representative sizes/lookups; do not introduce hash maps without a benefit.
7. Add focused ownership/order/lookup tests, build both configurations, and commit
   validated replacements with a lowercase message.

Implemented replacements:

| Legacy use | Selected representation | Reason |
| --- | --- | --- |
| CEOArray entry/tree/job/language owners | vector<unique_ptr<T>> | Ordered traversal and stable object addresses; linear destruction |
| LanguageLine owner array | vector<LanguageLine> | Values avoid one allocation per line |
| Language ID linear search | Sorted vector of (ID, original index) | Compact lookup; preserves first duplicate and menu order |
| MFC control/window/string arrays | vector<int>, vector<CWnd*>, vector<CString> | Explicit value/observer ownership |
| CECriticalSection and manual Enter/Exit | recursive_mutex and lock_guard/unique_lock | Reentrant and exception-safe locking |
| Job flag and auto-deleting thread observer | atomic<bool>, unique_ptr<CWinThread> | Publish suspended workers safely, join before deletion |
| HTTP/RichEdit malloc storage | vector<BYTE> | Scoped storage, geometric growth, checked transfer sizes |
| CEMMtimer | chrono::steady_clock | Removes global 1 ms timer-period changes |
| Core's owning service pointers | unique_ptr<T> | Constructor-failure cleanup and explicit shutdown order |

Retained: MFC windows/controls, CString for Unicode UI/API strings, CTime and
registry adapters, Win32 file/handle/error wrappers, RichEdit EDITSTREAM adapter,
picojson and 7-Zip COM SDK types. std::filesystem is unavailable in v120; std::thread
does not provide MFC worker initialization. Dormant mailslot/help classes are not
part of the supported build and need a separate retirement decision rather than
an unvalidated API rewrite.

Further optimization: bulk log-prefix erase, remove_if job reclamation, retained
job capacity and clone-then-swap strong exception safety. Copying no longer mutates
the source iterator; deleting the first scheduled entry no longer skips its next
entry. Message persistence uses the same recursive lock as producers. Retired
eight legacy array, critical-section, buffer and timer files only after staging
tested replacements and checking that no source callers remained.

Validation: Debug and Release v143 regression groups pass (actual application
objects/resources): ownership/deep copy/self-assignment/failed clone, deletion
iteration, duplicate/missing/reloaded language IDs and file order, truncated
UTF-16, x64 stream cookies/EOF/negative sizes/overflow, HTTP buffer bounds,
recursive locking, log trimming, parallel harmless workers and shutdown joining.
The 1000-entry/100000-lookup fixture measured Release linear 10 ms versus indexed
3 ms; Debug checked-iterator timing was slower for the index (51 versus 60 ms).
These are fixture observations, not OS/runtime or production qualification.
