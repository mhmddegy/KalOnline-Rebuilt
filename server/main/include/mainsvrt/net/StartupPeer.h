#pragma once

#include <winsock2.h>

#include "mainsvrt/net/CompletionPort.h"

#include <array>
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <vector>

namespace mainsvrt {

class CPeerObserver {
public:
    virtual bool OnPeerFrame(const std::vector<std::uint8_t>& frame);
    virtual void OnPeerDisconnected() = 0;

protected:
    ~CPeerObserver() = default;
};

class CStartupPeer final : private CIOCompletionTarget {
public:
    enum class Result { Connected, ResolveFailed, ConnectFailed, Stopped };
    enum class Delivery { FramesAndDisconnect, DisconnectOnly };

    CStartupPeer();
    CStartupPeer(const CStartupPeer&) = delete;
    CStartupPeer& operator=(const CStartupPeer&) = delete;
    ~CStartupPeer();

    Result Connect(const char* host, int port, HANDLE stop);
    bool UseCompletionPort(const CIOCompletionPort& port);
    bool ReadFrame(std::vector<std::uint8_t>& frame, HANDLE stop);
    void RejectFrame();
    void Observe(CPeerObserver& observer, Delivery delivery = Delivery::FramesAndDisconnect);
    bool Write(const std::uint8_t* bytes, int size);
    unsigned PendingOutput() const { return pendingOutput_.load(); }
    void RequestClose(std::uint8_t opcode, HANDLE stop);
    void Close(bool reset = false);

private:
    void OnCompletion(bool success, DWORD transferred, OVERLAPPED* overlapped) noexcept override;
    void PostDispatch();
    void Dispatch(std::unique_lock<std::mutex>& lock);
    void CollectFrames(DWORD transferred);
    void Receive();
    bool QueueOutput(const std::uint8_t* bytes, int size);
    void StartWrite();
    void CompleteWrite(bool success, DWORD transferred);
    void DiscardOutput();
    void Disconnect(bool reset);

    std::mutex mutex_;
    std::condition_variable idle_;
    SOCKET socket_ = INVALID_SOCKET;
    HANDLE ready_;
    HANDLE closed_;
    const CIOCompletionPort* port_ = nullptr;
    CPeerObserver* observer_ = nullptr;
    Delivery delivery_ = Delivery::FramesAndDisconnect;
    OVERLAPPED read_ = {};
    OVERLAPPED write_ = {};
    std::array<std::uint8_t, 8000> buffer_;
    std::size_t buffered_ = 0;
    std::deque<std::vector<std::uint8_t>> frames_;
    std::deque<std::vector<std::uint8_t>> output_;
    std::atomic<unsigned> pendingOutput_{0};
    DWORD sentOutput_ = 0;
    bool reading_ = false;
    bool writing_ = false;
    bool dispatchPosted_ = false;
    bool dispatching_ = false;
    bool disconnected_ = false;
    bool closing_ = false;
};

} // namespace mainsvrt
