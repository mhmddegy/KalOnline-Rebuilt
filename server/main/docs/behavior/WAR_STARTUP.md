# War startup batches

DB opcode 18 enters the War result handler at `0x40D5A2`. The handler reads the one-byte batch count and calls `CWar::Load` at `0x40D5B1`. A zero count signals the startup event at `0x41C4AC`. For each nonzero record, `0x41C513` through `0x41C53F` read three little-endian 32-bit fields. The calls at `0x41C555` and `0x41C56D` read two null-terminated names into separate 17-byte buffers.

The first integer is looked up as the Castle ID at `0x41C584`. For an absent Castle, the handler logs `CWar::Load() not find castle (cid:%d)` at `0x41C5AE` and stops processing that batch. The successful record is appended to the Castle's list at `0x41C614` or `0x41C62B`. At `0x41C5F0` the original associates an existing guild object when the second integer matches its Castle guild reference. A later zero-count frame can still complete startup after the missing-Castle diagnostic.

The supplied original accepted a fragmented two-row batch after loading synthetic Castle 9001. The first row referenced 9001 and the second referenced absent Castle 9002. It logged the missing ID, had no ready row before the independent `04 00 12 00` terminator, then reached readiness and shut down normally.

Debug and Release matched the fragmented batch, missing-Castle diagnostic, terminator gate, and normal shutdown. The rebuild stores rows under each Castle in receive order and releases the records with that Castle. The names are read within the frame bounds and capped at the original buffers' 16-character payload capacity. Guild association to a live guild object and effects of War state on world objects remain open.

The rebuilt DataSvrT fixture selected one synthetic War row and its names from disposable Guild and Player rows. It sent the same one-row batch and terminator to the original and both builds. Each reached readiness with the rebuilt AuthSvrT listener, closed both peers in order, and left the Castle and War rows unchanged.

## Combined startup replies

At `0x40CD84`, the original DB receiver posts each complete frame and returns for the next frame in the same received span. The matching original passed a one-worker fixture that sent the Castle row and its terminator together, then sent the War batch and its terminator together. The server advanced through opcode 58, matched the missing-Castle diagnostic for 9002, reached readiness, and completed ordinary shutdown.

The rebuild's framed transport already queues each complete frame separately and retains partial tails. Its combined-state runtime comparison is pending. Run `Compare-Bootstrap.ps1 -CasePattern startup-combined-db-state` to reproduce the fixture.
