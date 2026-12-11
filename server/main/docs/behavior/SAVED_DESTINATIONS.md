# Saved destinations after world entry

After entry, `CPlayer::GameStart` asks DataSvrT for the character's saved destinations at `0x458515`. Main-to-DB opcode 70 carries the live correlation ID and the persistent character ID.

The rebuilt DataSvrT `LoadTeleport` handler replies with DB opcode 22, the correlation ID, and a byte count. Each row contains the NUL-terminated name, map byte, and three little-endian coordinate values. The original dispatch at `0x40D65E–0x40D6D3` looks up the owning player. `CPlayer::OnGetMyTelPt` at `0x46C100` stores the positions and sends opcode 31 with just the count and names in received order. An empty list has no client response.

The rebuild allocates a request ID for each activation and accepts one reply while that lookup is pending. It inserts missing names into the cache and preserves names that the client created while waiting for the list. It writes only the reply's names to opcode 31. Restart and logout cancel the request and release the stored destinations. The Win32 synthetic tests deliver an earlier activation's reply during re-entry and verify that only the current names reach the client. Database opcode 23 acknowledges a separate create request.

The Debug and Release Win32 loopback fixture checked the request IDs and two saved destinations in DB order. Both component harnesses also received the seeded names from rebuilt Release DataSvrT and verified that the disposable SQL rows stayed unchanged. The live fixture accepts either row order because the sibling query has no ordering clause. The matching-original byte audit remains open. Delete, rename, and the separate create acknowledgment are tracked in the edit contract. [Saved destination edits](SAVED_DESTINATION_EDITS.md)
