# Peer output queue

`CIOSocket::Write` at `0x424760` releases empty buffers and checks the 8,000-byte buffer limit. At `0x4247B3` it adds the buffer length to pending output. The first buffer owns the in-flight overlapped send at `0x424820`. Later buffers keep their order. The branch at `0x4248B9` allows appending to the tail only when that tail is distinct from the in-flight head and the combined size fits.

`CIOSocket::WriteCallback` at `0x4245E0` subtracts a completed buffer's full length at `0x424653`, advances to the next buffer, and starts that buffer at `0x4246CF`. The retired buffer is freed at `0x424754`. The status counter reads the pending total at `0x4962ED`. The original logs a differing transfer length at `0x424626`.

The matching original's empty-world shutdown trace provides wire evidence for the Auth registration, Castle and War requests, and the ordered peer close frames. The idle fixture holds Auth open after its close request and checks that DB close follows Auth retirement.

The rebuild copies each submitted buffer into the peer queue and keeps the active buffer alive through its send completion. A normal shutdown appends the close request after any earlier output. Socket cancellation drops the unsent tail and drains the in-flight read, write, and posted dispatch before releasing the peer. A short successful transfer resumes the remaining bytes. The original's short-write diagnostic and subsequent queue behavior remain unverified.

The focused test holds one IOCP worker at a completion gate, queues 6,503 bytes, and checks the pending total. After releasing the worker it verifies the entire stream in order and the final zero count. A second run closes while the worker is gated. It verifies that only the 3-byte head remains counted until its completion and that close waits for the outstanding operations. These queue and cancellation checks are rebuilt verification.

After the queue change, the disposable Castle and War fixture checked the same startup, Auth re-registration, and ordered close frames for the matching original, Debug, and Release with both rebuilt sibling peers.
