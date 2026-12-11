#pragma once

#include <array>
#include <cstdint>
#include <memory>

namespace mainsvrt {

struct CharacterProfile;

struct PlayerTradeOffer {
    std::uint32_t itemId;
    std::int32_t quantity;
};

// The original trade retains both player objects until its final release.
// Participant order is fixed by the acceptance call, independently of who confirms last.
struct PlayerTrade {
    struct Participant {
        std::uint32_t sessionId;
        std::shared_ptr<CharacterProfile> profile;
    };
    std::array<Participant, 2> participants;
    bool ending = false;
    bool canceled = false;
    bool deleted = false;
};

} // namespace mainsvrt
