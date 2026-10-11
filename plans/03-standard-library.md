# Standard library ownership and container optimization

Status: pending.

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
