# Owned IOCP timer completions

Upfront recovery precedes production edits. The isolated base is915ea33, composing GeneralState/autosave/owning-registry production equivalent toe93589b with root ground-clock fixtures. Twenty-nine complete functions and two six-slot vtables independently match the section-mapped Clean Repack PE and active Main IDB. SHA-256 is `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. [Bytes, instructions and decompiles](../reverse/timer-completion-evidence.json).

## Original boundary and references

Player-manager constructor47A8B0 installs vtable4BBF54 over CIO constructor401FA0's total/generic references1/1 and timer references0. Startup450730 registers kind1 after1000ms. RegisterTimer423B40 retains total+4 and timer+8, samples GetTickCount, adds the delay moduloDWORD and pushes a three-DWORD deadline/target/kind record under the heap lock. An earlier deadline signals the wait event.

Wait thread423D10 samples GetTickCount once, drains heap entries due against that sample and invokes target virtual+12. The player manager's slot is423C00, which posts IOCP completion bytes=kind, key=manager, overlapped=null. It does not execute44FDD0 inline and does not take another timer reference: pending ownership transfers to the queued completion. Worker423EC0 invokes virtual+20/423C40; that invokes virtual+8/44FDD0(kind) and only afterward releases total/timer+8.

Kind1 traverses the owning player registry and calls452620. Only after those visits does44FDD0 call423B40(1000,1). This is relative completion-time rearm. No fixed absolute cadence, catch-up loop or shortened wake interval is authorized. Existing64-bit wait-loop tick arithmetic and other timer families are not claimed identical by this slice.

Global stop4238F0 atomically sets the stop flag and signals the event.423D10 exits its wait, releases pending heap references through+8, then uses401590 to post a borrowed static worker-stop object/countdown and waits for its event.423CD0 propagates the remaining count and suspends each current worker. The rebuild's existing graceful worker-close choreography remains distinct; it must retain/drain queued ownership safely rather than copy unsafe suspension into new code. No individual physical CancelTimer API was found in this path.

Failed PostQueuedCompletionStatus in423C00 calls optional diagnostic422D80, then401DE0. The instructions of401DE0 explicitly release generic+12, not timer+8. This odd original channel is preserved as a static finding, not described as a balanced failure release. Safe rebuilt queue-failure ownership is a documented difference; forced matching-Original failure behavior is not claimed.

## Implementation ownership

The completion port gains owned posting separately from its borrowed/raw associated-socket contract. A per-post retained wrapper remains tracked until its callback and retained payload finish; failed submission releases it. Close rejects further submissions, joins/drains worker callbacks and releases any unprocessed owned wrappers, including an opened zero-worker port. A generic idle fence covers both queued and executing owned completions; it does not claim associated socket I/O is drained.

A modular completion timer retains its state while armed, transfers it through owned IOCP posting at expiry, and invokes its callback on a worker. Cancellation clears the callback and prevents later invocation. Waiting for active callbacks is separate from logical cancellation and must not hold the listener mutex. Pending and canceled queued states remain alive until the wait-loop/port ownership releases them; user payloads and owner callbacks are released safely. The port outlives uncanceled timer submissions, matching the existing target lifetime contract.

Cancellation and expiry submission share the state mutex. Expiry checks the active callback and calls `PostOwned` under that gate; only then may cancellation complete. The captured raw port pointer is dereferenced solely inside the active gated branch. After Cancel and WaitForCallbacks, pending canceled closures can run without accessing a destroyed port. Lock order is state then port, and port payload release occurs outside its lifecycle mutex. This closes a review-discovered check/use race in the initial1642f39 implementation; the normal application shutdown order previously joined the loop before destroying the port, but the generic timer contract also needs this stronger boundary.

Normal player recovery is the first consumer. The listener preserves its generation invalidation and relative1000ms rearm. Stop invalidates/cancels under its mutex, closes admissions/transports, then waits outside that mutex for active callbacks before clearing registry ownership. Raw network completion targets keep their existing lifecycle. Other inline timer consumers are separate deliveries.

The native injected-clock barrier currently proves only that wait-loop callbacks ran. After the corrected boundary it proves expiry/posting, not completion of the player visit. The fixture must wait on the generic owned-completion fence before advancing its clock. No visit-specific counter hook, test-only product API, sleep or faster wake is permitted.

## Acceptance before code

- A due timer is posted through a real completion port and runs on its worker, forwarding its full DWORD kind and null overlapped.
- Blocked owned callbacks do not execute inline on the wait loop; independent wait events/callbacks still proceed.
- A due timer behind a blocked worker remains queued/owned. Its callback rearms relative to actual completion time, with no early absolute-deadline or catch-up visit.
- Pending cancellation, cancellation after posting and cancellation while executing preserve target/payload lifetime and prevent stale owner callbacks. Wait-for-active cannot hold a listener lock.
- A failed submission to an unopened/closed port returns false and releases retained ownership. Open-with-zero-workers followed by Close releases unprocessed posts. The fence covers executing callbacks as well as queued ones.
- Normal listener recovery,599/600 autosave/KO/vital/promotion boundaries, retirement/sweep census, GeneralState and existing game flows retain exact effects under the corrected fixture fence.
- Both complete Win32 builds and native suites are required. Normal unmodified Original/rebuilt process observations measure cadence, timer counts and shutdown; they must retain any difference instead of assuming the new boundary explains the prior roughly6-second drift. Relevant sibling SQL regression follows coordinated peer reservation; stable siblings are not changed.

Original queue-failure diagnostics/reference-channel behavior, exact scheduler timing and other timer families remain explicitly separate. Capturing a shared helper or changing a worker boundary does not establish whole-runtime parity.

## Owned component stage

Both complete Debug/Release solutions build with0warnings/errors. Before adopting player recovery, the existing borrowed completion tests and the new owned component cases pass in both configurations: worker dispatch, retained execution/payload fence, failed submissions, zero-worker Close, queued Close behind a blocked worker, pending/queued/active cancellation, wait-loop progress during a blocked callback and delayed relative rearm. No normal recovery or cadence result is claimed by this stage. [Component proof](../reverse/timer-completion-verification.json).

## Normal recovery adoption

The listener now owns one completion timer for recovery kind1. Expiry transfers retained state into the completion port; a worker runs the unchanged player visit and relative1000ms rearm. Stop cancels and invalidates under the listener mutex, then releases that mutex before waiting for an already claimed callback. A canceled queued packet retains only inert state until dequeued or released by port Close. Borrowed socket completions retain their existing contract.

Both full Win32 solutions build successfully, and both complete native wrappers pass67 checks. Generic fixture barriers now wait for queued and executing owned completions after proving wait-loop expiry. The first full runs exposed an UpperSlash fixture assumption: its raw-loaded MP recovery and monster generation shared a deadline, and the first exact frame was the monster creation rather than MP31. The corrected fixture visits game4999 for MP recovery and game5000 for generation. It validates both frames explicitly; no packet is discarded and no production ordering is invented between independent timer families.

Eight connected SQL pairings pass: both Main configurations against both stable peer configurations, in separate legacy mixed and GeneralState/autosave groups. Each mixed runner has63 PASS markers and each state runner32, retaining exact saves, skill costs, items, foreign sentinels and audit assertions. An earlier launch supplied the ordinary Auth executable to the dedicated fixture argument and failed before Main started; the successful rerun uses AuthSvrT.ConfigTests.exe. That invocation error is retained separately from server behavior.

Natural observations are separate from injected-clock acceptance. Six unique-copy loaded/KO autosave observers measure actual wall arrivals and exact DB25/DB2 order. Optional hourly census is accepted only after validating its complete typed DB74, natural boundary timestamp and23 literal census log rows; all other unexpected traffic still fails. A separate parent-owned three-copy GeneralState observer retains the strict DB2-before-FishTrap requirement. These observations do not assume that restoring the worker boundary removes the previously observed cadence difference.

The six natural autosave comparisons pass with independently equal full per-profile contracts and ordinary process exits. Original loaded/KO arrivals are599864/599814ms; Debug605633/605512ms; Release602624/601644ms. Every process also passes the exact22:00 census validation and23-row reconciliation. Rebuilt wall lateness remains observable after the worker change. [Raw natural proof](../reverse/timer-autosave-natural-runtime.json).

The parent-owned concurrent strict GeneralState observation at `mainsvrt-state-parallel-594f1bb73a834c63b5635ceed1c2023a` passes Original and fails Debug/Release: FishTrap DB6 arrives with zero periodic saves observed beforehand. The original DB2-before-DB6 requirement remains unchanged. Restoring owned worker dispatch does not resolve that natural ordering gap; neither a causal scheduler explanation nor exact timing parity is established. The result and trace hashes are retained in the verification manifest.

## Cancellation follow-up verification

Review identified the initial expiry check/use lifetime gap and the shared state gate now closes it. Test-only port storage is protected PAGE_NOACCESS after destruction, then retained until later wait-loop barriers prove all pending closures returned. One event-controlled case destroys the port before releasing expiry;256 further iterations race32 ready expiries against cancellation and teardown. Ten focused repetitions per configuration and both full67-check native suites pass. This is bounded concurrency coverage, not a claim that every interleaving occurred. Both complete solutions build with0warnings/errors. Existing natural/process/SQL proofs remain tied to their1642f39 image hashes; the cancellation-only images have their own hashes and build/native evidence in the verification manifest. No natural600s repetition or timing claim is added.
