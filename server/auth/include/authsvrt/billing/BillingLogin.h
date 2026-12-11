#pragma once

#include <winsock2.h>
#include <cstdint>

namespace authsvrt { namespace billing {

class CBillingLogin {
public:
    struct Pending {
        LONG socketId;
        std::int32_t uid;
        std::uint32_t clientId;
        in_addr address;
        std::uint32_t port;
        std::int32_t type;
    };

    enum class QueueResult { Queued, Duplicate, SessionError };

    static void Start(unsigned int systemFlags);
    static QueueResult Queue(const char* account, const Pending& login, char (&session)[33],
                             const DWORD* deadline = nullptr);
    static bool Take(const char* account, Pending& login);
};

} } // namespace authsvrt::billing
