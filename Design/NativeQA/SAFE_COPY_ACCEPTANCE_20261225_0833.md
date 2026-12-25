# Native local adventure backup acceptance — 25 Dec 2026 08:33 UTC

Astra #161 pinned source `c49972dd7e1c1453d11fc449fe7d213fc30f1204` tested only in the disposable Christmas quest QA project. Both original QA fixture files were backed up before any simulated damage. No real player files or active launcher modified.

## Native D3D12
- 19/19 compile actions succeeded; subsequent witness builds 4/4 and 5/5 succeeded.
- Actual title with Journey flag omitted: `needs_book=1 empty=0 writable=0 next=1`. Slot 1 unavailable with the correct explanation; source QA A/B hashes unchanged.
- Deliberately flipped one last byte of the old disposable A side. Genuine B was still readable, read only. Actual ReviewBackup/CopyBackup actions: immediate click rejected, Cancel returned without writing. First timed automation fired early due to startup hitch; witness corrected to wait for the actual real-time confirmation guard, not bypass it.
- Successful copy `pass=1 stage=copy sequence=1 money=10 colour=2 original=1`. Slot 2 created A only with new identity, exact source damaged A/valid B hashes unchanged.
- Cold-open slot 2 and normal SaveActive wrote B, sequence 2, money £10 and completed Christmas festival receipt won=4/fir=7/show=3 persisted; original A/B and copied A byte-identical. The prior #159 tested the no-repeat Christmas reward; this test specifically establishes receipt preservation, not a new reward claim attempt.
- Actual occupied space 2 refused after debounce, no slot 3 file, all four QA save hashes unchanged. Remaining: stale empty destination becoming occupied while dialog open, both alternate valid sides, transient read, concurrent writer, new-build final visual/controller checks.
- Native slot card captions overlapped when the backup action was present. The included minimal UI patch splits card status lines into individual measured rows, preserves all callbacks, and was reverse-apply checked. Native screenshot after occupied check visibly confirms date and status no longer overlap.

## Release guard
Observed four Journey-enabled desktop previews have distinct project roots and no save-directory override. Older ride/map aliases point to the same old Rivercrest build, not a cross-build Journey slot. No actual player data read or copied. This is a source/QA receipt, not a new deployed copy. Add #161's source, after_155 and freshly emitted menu patch plus caption spacing in a later isolated connected build; keep recovery switch off until the remaining release gates are accepted. No private assets, maps, or save bytes committed.
