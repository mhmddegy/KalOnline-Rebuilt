# Operator status view

Command 32787 selects the status view at `0x434A7E`, calls `CStatus::Update` at `0x434A8E`, and starts timer 1 with a 3,000 ms interval at `0x434AA0`. Timer 1 calls the same updater at `0x434C7C`. Command 32786 restores the activity log and cancels timer 1 at `0x434A4F`. Flush, worker addition, and successful stop also restore the activity log in the original.

`CStatus::Update` at `0x4961B0` reads active I/O workers, pending DB and Auth output, currency change, peak and current connections, and monster and NPC counts. The original worker count brackets completion callback execution at `0x423EF7` and `0x423F19`. `CServer::Add` updates the peak after incrementing the live count at `0x47E683`, before the client capacity check. `CSocket::OnClose` removes the client from that count at `0x49470D`.

The original's Win32 window capture showed peak and current both zero on selection. Both stayed zero immediately after a loopback client received its greeting. After the next refresh both read one. Following disconnect and another refresh, the current count was zero and the peak stayed one. The other counters were zero throughout the empty-world trace. Selecting the activity view replaced the status counters with the normal server log.

Debug and Release matched the four counter snapshots and the switch back to the activity log. The rebuild groups the counters under Connections, I/O activity, and World state. The comparison requests a fresh paint before saving each window and its recognized text. The capture step leaves the status refresh timer in control of the counter values.

The rebuild counts active completion callbacks and records peak connections before applying the admission limit. Its peer output counters read the [overlapped queue's pending byte count](PEER_OUTPUT.md). The status trace verified zero output with idle peers. Nonzero status snapshots against the original and populated-world counters remain open.
