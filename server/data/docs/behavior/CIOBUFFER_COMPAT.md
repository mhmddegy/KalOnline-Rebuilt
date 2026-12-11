# CIOBuffer Compatibility Notes

## Evidence

- `CIOBuffer::Alloc` at `0x40b500`
- `CIOBuffer::Free` at `0x40b5b0`
- `CIOBuffer::FreeAll` at `0x40b610`
- `CIOBuffer::Release` at `0x40c530`
- `CIOBuffer::AddRef` at `0x41b030`
- Direct packet-buffer callsites such as `CSocket::LoadPlayer` at `0x412bb1` and `CIOSocket::Write(CIOBuffer*)` at `0x413c7d`

## Recovered Behavior

- `CIOBuffer` has a fixed packet payload capacity of `8000` bytes (`0x1f40`).
- Original field offsets are:
  - data starts at offset `0`
  - `m_dwSize` at offset `0x1f40`
  - `m_nRef` at offset `0x1f44`
  - `m_pNext` at offset `0x1f48`
- `Alloc` uses `InterlockedIncrement(&g_nAllocBuffer) & 0x0f` to pick one of 16 free-list buckets.
- `Alloc` pops from the chosen free list when possible; otherwise it creates a new `0x1f4c`-byte buffer object.
- Allocated buffers are reset to size `0`, refcount `1`, and no next pointer.
- `Free` uses `InterlockedDecrement(&g_nFreeBuffer) & 0x0f` to choose a bucket and pushes the buffer onto that free list.
- `Release` decrements the refcount and calls `Free` only when the count reaches zero.
- `FreeAll` walks all 16 free lists and deletes every pooled buffer.

## Current Rebuild Boundary

The rebuild now preserves the fixed capacity, refcount helpers, 16-bucket free-list reuse, and direct `CIOSocket::Write(CIOBuffer*)` ownership transfer. `CIOSocket::Write(CIOBuffer*)` now feeds the recovered write queue with pending-byte accounting, tail-buffer coalescing, overlapped `WSASend`, completion callback release, and `CIOBuffer::Free` ownership return.

Remaining parity work for this area is runtime golden tracing of close/write races and exact crash/fatal behavior when socket operations fail in unusual states.
