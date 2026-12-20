#pragma once

#include "mainsvrt/protocol/MovementPackets.h"

#include <array>
#include <cstddef>
#include <cstdint>

namespace mainsvrt {
namespace protocol {

namespace client_to_main { namespace cocoon_transform {
enum class Mode : std::uint8_t { Prepare, Activate, Exit };
constexpr std::uint8_t lightningBlastSkill = 64;
constexpr std::uint8_t tempestSkill = 65;
constexpr std::uint8_t fatalBlowSkill = 67;
constexpr std::uint8_t demolitionSkill = 68;
constexpr std::uint8_t furySkill = 69;
constexpr std::uint8_t dexterityStrikeSkill = 70;
constexpr std::uint8_t shadowFangSkill = 71;
constexpr std::uint8_t sureCriticalSkill = 72;
} }
namespace main_to_client { namespace cocoon_transform {
enum class Action : std::uint8_t { Prepare = 12, Activate = 13 };
enum class Refusal : std::uint8_t { SlotOccupied = 10, InsufficientRage = 66, ForbiddenTerrain = 67, RelocationDenied = 68 };
} }

struct CocoonTransformRequest {
    client_to_main::cocoon_transform::Mode mode;
    std::uint8_t tier;
};
struct ShadowFangRequest {
    std::uint8_t targetKind;
    std::uint32_t targetId;
    MovementDelta delta;
};
bool DecodeShadowFangRequest(std::uint8_t row, const std::uint8_t* bytes, std::size_t size, ShadowFangRequest& request);
bool DecodeCocoonTransformRequest(std::uint8_t row, const std::uint8_t* bytes, std::size_t size,
                                  CocoonTransformRequest& request);
bool DecodeCocoonSkill(std::uint8_t row, const std::uint8_t* bytes, std::size_t size, std::uint8_t& slot);
std::array<std::uint8_t, 9> EncodeCocoonTransformAction(std::uint32_t actor,
    main_to_client::cocoon_transform::Action action, std::uint8_t value);
std::array<std::uint8_t, 4> EncodeCocoonTransformRefusal(main_to_client::cocoon_transform::Refusal refusal);

} // namespace protocol
} // namespace mainsvrt
