#pragma once

// Test-only relay between Main and the existing Auth SQL fixture. It runs on
// the already guarded ClientSessionTests executable path. Auth 15/17 are
// captured instead of being forwarded to the unrelated Auth implementation;
// all other frames pass through unchanged. The test explicitly injects Auth14
// only after character entry, so packet timing is controlled by the driver.
class AuthRewardProxy {
public:
    explicit AuthRewardProxy(std::uint16_t upstreamPort)
        : listener_(socket(AF_INET, SOCK_STREAM, IPPROTO_TCP)), upstreamPort_(upstreamPort)
    {
        port_ = BindEphemeral(listener_.value);
        if (!port_ || listen(listener_.value, 1) != 0) {
            failed_.store(true);
            return;
        }
        worker_ = std::thread([this] { Run(); });
    }

    ~AuthRewardProxy()
    {
        stopping_.store(true);
        if (worker_.joinable()) worker_.join();
    }

    AuthRewardProxy(const AuthRewardProxy&) = delete;
    AuthRewardProxy& operator=(const AuthRewardProxy&) = delete;

    std::uint16_t Port() const { return port_; }
    bool Failed() const { return failed_.load(); }

    std::vector<Bytes> Queries() const
    {
        const std::lock_guard<std::mutex> guard(stateMutex_);
        return queries_;
    }

    std::vector<Bytes> Acknowledgements() const
    {
        const std::lock_guard<std::mutex> guard(stateMutex_);
        return acknowledgements_;
    }

    bool Inject(const Bytes& frame)
    {
        if (frame.size() != 19 || frame[0] != 19 || frame[1] != 0 || frame[2] != 14) return false;
        const std::lock_guard<std::mutex> guard(sendMutex_);
        if (mainSocket_ == INVALID_SOCKET || !SendFrame(mainSocket_, frame)) {
            failed_.store(true);
            return false;
        }
        return true;
    }

private:
    void Run()
    {
        while (!stopping_.load()) {
            fd_set ready;
            FD_ZERO(&ready);
            FD_SET(listener_.value, &ready);
            timeval timeout{0, 100000};
            const int selected = select(0, &ready, nullptr, nullptr, &timeout);
            if (selected == SOCKET_ERROR) { failed_.store(true); return; }
            if (!selected) continue;
            Socket downstream(accept(listener_.value, nullptr, nullptr));
            Socket upstream(socket(AF_INET, SOCK_STREAM, IPPROTO_TCP));
            auto address = LoopbackAddress(upstreamPort_);
            if (!downstream.IsOpen() || !upstream.IsOpen() ||
                !SetSocketTimeouts(downstream.value) || !SetSocketTimeouts(upstream.value) ||
                connect(upstream.value, reinterpret_cast<const sockaddr*>(&address), sizeof address) != 0) {
                failed_.store(true);
                return;
            }
            {
                const std::lock_guard<std::mutex> guard(sendMutex_);
                mainSocket_ = downstream.value;
            }
            Relay(downstream.value, upstream.value);
            {
                const std::lock_guard<std::mutex> guard(sendMutex_);
                mainSocket_ = INVALID_SOCKET;
            }
            return;
        }
    }

    void Relay(SOCKET downstream, SOCKET upstream)
    {
        while (!stopping_.load()) {
            fd_set ready;
            FD_ZERO(&ready);
            FD_SET(downstream, &ready);
            FD_SET(upstream, &ready);
            timeval timeout{0, 100000};
            const int selected = select(0, &ready, nullptr, nullptr, &timeout);
            if (selected == SOCKET_ERROR) { failed_.store(true); return; }
            if (!selected) continue;
            if (FD_ISSET(downstream, &ready)) {
                const auto frame = ReadFrame(downstream);
                if (frame.empty()) return;
                if (frame[2] == 15 || frame[2] == 17) {
                    const std::lock_guard<std::mutex> guard(stateMutex_);
                    (frame[2] == 15 ? queries_ : acknowledgements_).push_back(frame);
                } else if (!SendFrame(upstream, frame)) {
                    failed_.store(true);
                    return;
                }
            }
            if (FD_ISSET(upstream, &ready)) {
                const auto frame = ReadFrame(upstream);
                if (frame.empty()) return;
                const std::lock_guard<std::mutex> guard(sendMutex_);
                if (!SendFrame(downstream, frame)) { failed_.store(true); return; }
            }
        }
    }

    Socket listener_;
    const std::uint16_t upstreamPort_;
    std::uint16_t port_ = 0;
    std::thread worker_;
    std::atomic<bool> stopping_{false};
    std::atomic<bool> failed_{false};
    mutable std::mutex stateMutex_;
    std::mutex sendMutex_;
    SOCKET mainSocket_ = INVALID_SOCKET;
    std::vector<Bytes> queries_;
    std::vector<Bytes> acknowledgements_;
};
