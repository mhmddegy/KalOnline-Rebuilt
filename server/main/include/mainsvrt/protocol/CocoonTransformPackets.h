#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace mainsvrt {
namespace protocol {

namespace client_to_main { namespace cocoon_transform {
enum class Mode : std::uint8_t { Prepare, Activate, Exit };
constexpr std::uint8_t fatalBlowSkill = 67;
constexpr std::uint8_t demolitionSkill = 68;
constexpr std::uint8_t furySkill = 69;
} }
namespace main_to_client { namespace cocoon_transform {
enum class Action : std::uint8_t { Prepare = 12, Activate = 13 };
enum class Refusal : std::uint8_t { SlotOccupied = 10, InsufficientRage = 66, ForbiddenTerrain = 67 };
} }

struct CocoonTransformRequest {
    client_to_main::cocoon_transform::Mode mode;
    std::uint8_t tier;
};
bool DecodeCocoonTransformRequest(std::uint8_t row, const std::uint8_t* bytes, std::size_t size,
                                  CocoonTransformRequest& request);
bool DecodeCocoonSkill(std::uint8_t row, const std::uint8_t* bytes, std::size_t size, std::uint8_t& slot);
std::array<std::uint8_t, 9> EncodeCocoonTransformAction(std::uint32_t actor,
    main_to_client::cocoon_transform::Action action, std::uint8_t value);
std::array<std::uint8_t, 4> EncodeCocoonTransformRefusal(main_to_client::cocoon_transform::Refusal refusal);

} // namespace protocol
} // namespace mainsvrt
