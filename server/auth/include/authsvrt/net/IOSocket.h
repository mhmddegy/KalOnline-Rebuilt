#pragma once

#include <winsock2.h>

#include "authsvrt/net/IOObject.h"

namespace authsvrt { namespace net {

class CIOBuffer;

class CIOSocket : public CIOObject {
public:
    explicit CIOSocket(SOCKET socket);
    void Initialize();
    void Close();
    void GracefulClose();
    void Read(DWORD bytesLeft);
    // Takes exclusive ownership of the block, including on a failed send.
    void Write(CIOBuffer* buffer);
    void Write(const char* data, DWORD size);
    LONG PendingWrite() const;
    static LONG RunningWorkers();
    static void DumpStack();

    enum class WorkerRetirement { Join, Suspend };
    static bool CreateIOThread(int count, WorkerRetirement retirement = WorkerRetirement::Join);
    static unsigned int AddIOThread();
#ifdef AUTHSVRT_ODBC_FIXTURE
    static void FailWorkerCreationAtSlotFixture(unsigned int slot);
    enum class PoolSetupFailure { None, TimerEvent, CompletionPort, TimerWait };
    static void FailPoolSetupFixture(PoolSetupFailure stage);
    static bool WaitForWorkerExitFixture(unsigned int slot, DWORD timeout, DWORD& exitCode);
    static void FailNextSocketAssociationFixture();
#endif
    static bool CloseIOThread();
    // Application startup enters this loop after service registration.
    static void WaitThread();

protected:
    ~CIOSocket() override;
    void OnIOCallback(BOOL success, DWORD transferred, OVERLAPPED* overlapped) override;
    virtual void OnCreate();
    virtual void OnClose();
    virtual void OnRead() = 0;

    CIOBuffer* ReadBuffer() const { return m_readBuffer; }
    bool SocketOpen() const { return static_cast<SOCKET>(m_socket) != INVALID_SOCKET; }
    enum class WriteTail { Merge, Append };
    void Write(CIOBuffer* buffer, WriteTail tail, const char* diagnostic);

private:
    friend class CPeerConnector;
    enum class CloseMode { Abortive, Graceful, Direct };
    bool Associate(SOCKET socket);
    void CloseSocket(CloseMode mode);
    void ReadCallback(DWORD transferred);
    void WriteCallback(DWORD transferred);
    void SubmitWrite(CIOBuffer* buffer, const char* diagnostic);
    void EnterWriteLock();
    void LeaveWriteLock();
    static unsigned __stdcall IOThread(void*);
    static HANDLE CreateWorker(unsigned int slot, unsigned int* id);
    static void DrainTimers();

    volatile LONG m_socket;
    CRITICAL_SECTION m_lock;
    DWORD m_lockEip[2];
    OVERLAPPED m_readOverlap;
    OVERLAPPED m_writeOverlap;
    CIOBuffer* m_readBuffer;
    CIOBuffer* m_writeHead;
    CIOBuffer* m_writeTail;
    volatile LONG m_pendingWrite;
};

static_assert(sizeof(CIOSocket) == 0x6C, "CIOSocket must retain its original Win32 layout");

} } // namespace authsvrt::net
