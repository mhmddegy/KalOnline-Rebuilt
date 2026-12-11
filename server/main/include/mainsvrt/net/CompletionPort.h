#pragma once

#include <windows.h>

#include <atomic>
#include <ctime>
#include <condition_variable>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace mainsvrt {

class CIOCompletionTarget {
public:
    virtual void OnCompletion(bool success, DWORD transferred, OVERLAPPED* overlapped) noexcept = 0;

protected:
    ~CIOCompletionTarget() = default;
};

class CIOCompletionPort {
public:
    CIOCompletionPort();
    CIOCompletionPort(const CIOCompletionPort&) = delete;
    CIOCompletionPort& operator=(const CIOCompletionPort&) = delete;
    ~CIOCompletionPort();

    bool Open(int threadCount);
    DWORD AddThread();
    // Callers stop submissions and drain associated I/O before closing the port.
    void Close();
    bool Associate(HANDLE handle, CIOCompletionTarget& target) const;
    bool Post(CIOCompletionTarget& target, DWORD id) const;
    bool PostOwned(std::shared_ptr<CIOCompletionTarget> target, DWORD id);
    // Covers queued/executing owned work and its release, not associated socket I/O.
    // Do not wait from an owned completion callback or its retained destructor.
    bool WaitForOwnedCompletions(DWORD timeout = INFINITE) const;

    unsigned RunningThreads() const;
    bool DumpWorkerStacks(const std::wstring& directory, std::time_t serverStarted) const;

private:
    static unsigned __stdcall RunThread(void* parameter);
    DWORD StartThread();
    struct OwnedCompletion;
    std::unique_ptr<OwnedCompletion> TakeOwned(ULONG_PTR key);
    void FinishOwned() noexcept;

    mutable std::mutex lifecycle_;
    HANDLE port_ = nullptr;
    std::vector<HANDLE> threads_;
    std::atomic<unsigned> runningThreads_{0};
    bool closing_ = false;
    std::map<ULONG_PTR, std::unique_ptr<OwnedCompletion>> owned_;
    std::size_t executingOwned_ = 0;
    std::size_t releasingOwned_ = 0;
    mutable std::condition_variable ownedDrained_;
};

} // namespace mainsvrt
