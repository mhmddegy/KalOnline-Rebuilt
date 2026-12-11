# Game Server Block And Free

The game dispatcher at `0x416A50` subtracts one before indexing its opcode table. It routes wire opcode 9 through `0x416DB1` to `CSocket::Block` at `0x419030`, and opcode 10 through `0x416DE2` to `CSocket::Free` at `0x419200`. Both requests use `dd` for the request ID and account UID.

- System bit `0x08` selects NMLogin. The other path uses Login. Block uses OR 2, and Free uses AND -3, by signed UID. If `ExecuteNoData` returns false, the handler finishes without a reply.
- A successful update writes `LOG_DB(8, 19, uid, 0, 0, 0, 0, 0, 0)` for Block or subtype 20 for Free. It then resets the same statement and binds the account ID as a character column with capacity 17 for NMLogin and 13 for Login.
- A fetched row sets the reply flag to 1 and evicts that account ID from the Login cache. A failed lookup retains flag 0. The handlers do not alter the active-user map or emit a disconnect request.
- The reply uses opcode 5 for Block or 6 for Free. Its `dbds` payload is request ID, result flag, UID and NUL-terminated account ID. The statement wrapper stays alive through reply submission.

The rebuild bounds the request reads and keeps the reply string terminated. It emits an empty ID for a failed lookup. Native ODBC writes and reply bytes beyond the valid-row and no-row cases require an original-runtime trace.

The disposable fixture uses the same UID in Login and NMLogin with distinct IDs and type values. It verifies both wire replies, cache reload, active-user retention, subtype 19 and 20 writes and a silent missing UID. An NMLogin trigger removes a selected row after the primary update to verify the flag-zero reply.
