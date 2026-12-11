#include "mainsvrt/protocol/CharacterBuffs.h"
#include "mainsvrt/net/ClientHandshake.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PacketOpcodes.h"

#include <cstddef>

namespace mainsvrt {
namespace protocol {
namespace {

constexpr std::size_t buffRowSize = 1 + sizeof(std::uint32_t);

} // namespace

bool DecodePaidDeathBuffRequest(std::uint8_t row, const std::uint8_t* payload, std::size_t size,
    PaidDeathBuffRequest& request)
{
    if (!payload || size < 2) return false;
    request = {CClientHandshake::DecodeByte(row,payload[0]), CClientHandshake::DecodeByte(row,payload[1])};
    return true;
}

std::uint64_t PaidDeathBuffMask(StateMarkerType type) noexcept
{
    switch (type) {
    case StateMarkerType::DeathExperienceProtection: return deathExperienceProtectionMask;
    case StateMarkerType::DeathCountProtection: return deathCountProtectionMask;
    default: return 0;
    }
}

std::uint64_t TimedCombatBuffMask(StateMarkerType type) noexcept
{
    if (type == StateMarkerType::DamageBuff51) return 0x200u;
    if (type == StateMarkerType::MonsterDefenseBuff52) return 0x400u;
    if (type == StateMarkerType::MonsterHitBuff56) return 0x4000u;
    if (type == StateMarkerType::HealthBuff107) return std::uint64_t{0x400000000};
    return 0u;
}

std::uint64_t EpochStateMask(StateMarkerType type) noexcept
{
    switch (type) {
    case StateMarkerType::Epoch30: return 2;
    case StateMarkerType::Epoch31: return 4;
    case StateMarkerType::Epoch32: return 8;
    case StateMarkerType::PlayerRenameCooldown: return 0x800000;
    case StateMarkerType::GuildRenameCooldown: return 0x1000000;
    case StateMarkerType::AppearanceCooldown: return 0x10000000;
    default: return 0;
    }
}
bool IsEpochStateMarker(StateMarkerType type) noexcept { return EpochStateMask(type) != 0; }
std::array<std::uint8_t, 7> EncodeExtendedState(std::uint32_t state)
{
    std::array<std::uint8_t, 7> frame{7, 0, main_to_client::extendedState};
    WriteU32(frame.data() + 3, state);
    return frame;
}
std::array<std::uint8_t, 16> EncodeEpochStateAdd(std::uint64_t mask, std::uint32_t remaining)
{
    std::array<std::uint8_t, 16> frame{};
    auto* out = WriteU16(frame.data(), 16);
    *out++ = main_to_client::messageWithValue; *out++ = 74;
    out = WriteU64(out, mask); WriteU32(out, remaining);
    return frame;
}
std::array<std::uint8_t, 12> EncodeEpochStateRemove(std::uint64_t mask)
{
    std::array<std::uint8_t, 12> frame{};
    auto* out = WriteU16(frame.data(), 12);
    *out++ = main_to_client::messageWithValue; *out++ = 75;
    WriteU64(out, mask);
    return frame;
}

StateMarker* StateMarkers::Find(StateMarkerType type) noexcept
{
    for (auto& entry : entries_) if (entry.type == type) return &entry;
    return nullptr;
}
const StateMarker* StateMarkers::Find(StateMarkerType type) const noexcept
{
    for (const auto& entry : entries_) if (entry.type == type) return &entry;
    return nullptr;
}
bool StateMarkers::Attach(StateMarkerType type, std::uint32_t value)
{
    if (Find(type)) return false;
    entries_.insert(entries_.begin(), StateMarker{type, value});
    return true;
}
void StateMarkers::AttachLoadedEpoch(std::uint32_t expiry)
{
    AttachLoadedEpoch(StateMarkerType::PlayerRenameCooldown, expiry);
}
void StateMarkers::AttachLoadedEpoch(StateMarkerType type, std::uint32_t expiry)
{
    AttachLoaded(type,expiry);
}
void StateMarkers::AttachLoaded(StateMarkerType type, std::uint32_t value)
{
    entries_.insert(entries_.begin(), StateMarker{type, value, type == StateMarkerType::HealthBuff107 ? 1 : 0});
}
bool StateMarkers::AttachHealthBuff107(std::uint32_t remaining, std::int32_t magnitude)
{
    if (Find(StateMarkerType::HealthBuff107)) return false;
    entries_.insert(entries_.begin(), StateMarker{StateMarkerType::HealthBuff107, remaining, magnitude});
    return true;
}
bool StateMarkers::AttachMovementBuff12(std::uint32_t deadline, std::int32_t magnitude)
{
    if (Find(StateMarkerType::MovementBuff12)) return false;
    entries_.insert(entries_.begin(), StateMarker{StateMarkerType::MovementBuff12, deadline, magnitude});
    return true;
}
bool StateMarkers::AttachAttackBuff(StateMarkerType type, std::uint32_t deadline, std::int32_t magnitude)
{
    if ((type != StateMarkerType::PhysicalAttackBuff && type != StateMarkerType::MagicAttackBuff) || Find(type)) return false;
    entries_.insert(entries_.begin(), StateMarker{type, deadline, magnitude});
    return true;
}
bool StateMarkers::AttachGroupTwoBuff(StateMarkerType type, std::uint32_t deadline, std::int32_t magnitude)
{
    if (!IsGroupTwoBuff(type) || Find(type)) return false;
    entries_.insert(entries_.begin(), StateMarker{type, deadline, magnitude});
    return true;
}
bool StateMarkers::AttachStoneShield(std::uint32_t deadline, std::int32_t absorption, std::int32_t defense)
{
    if (Find(StateMarkerType::StoneShield)) return false;
    entries_.insert(entries_.begin(), StateMarker{StateMarkerType::StoneShield, deadline, absorption, defense});
    return true;
}
bool StateMarkers::AttachOrRefreshLinkedRevivalWeakness(std::uint32_t deadline, bool& created)
{
    if (auto* current=Find(StateMarkerType::LinkedRevivalWeakness)) {
        current->remainingSeconds=deadline;
        created=false;
    } else {
        entries_.insert(entries_.begin(),StateMarker{StateMarkerType::LinkedRevivalWeakness,deadline,-50});
        created=true;
    }
    return true;
}
bool StateMarkers::AttachOrRefreshRestBuff(StateMarkerType type, std::uint32_t deadline, std::int32_t magnitude, bool& created)
{
    if (type != StateMarkerType::RestHpBuff && type != StateMarkerType::RestMpBuff) return false;
    if (auto* current = Find(type)) {
        current->remainingSeconds=deadline;
        current->magnitude=magnitude;
        created=false;
    } else {
        entries_.insert(entries_.begin(),StateMarker{type,deadline,magnitude});
        created=true;
    }
    return true;
}
void StateMarkers::RemoveAt(std::size_t index) noexcept
{
    entries_.erase(entries_.begin() + index);
}
void StateMarkers::Remove(StateMarkerType type) noexcept
{
    for (std::size_t i = 0; i < entries_.size(); ++i)
        if (entries_[i].type == type) { RemoveAt(i);return; }
}
bool DecodeStateMarkers(const std::uint8_t*& cursor, const std::uint8_t* end, StateMarkers& markers)
{
    if (!cursor || !end || cursor >= end) return false;
    const auto count = *cursor;
    if (static_cast<std::size_t>(end - cursor) < 1 + count * buffRowSize) return false;
    StateMarkers decoded;
    auto* row = cursor + 1;
    for (unsigned i = 0; i < count; ++i, row += buffRowSize) {
        const auto type = static_cast<StateMarkerType>(*row);
        if (IsEpochStateMarker(type) || PaidDeathBuffMask(type) || TimedCombatBuffMask(type) || type == StateMarkerType::ProtectionCharges58) decoded.AttachLoaded(type, ReadU32(row + 1));
        else if (type == StateMarkerType::Knockout || type == StateMarkerType::PlayerKillerDefeat || type == StateMarkerType::PlayerKillerDeath)
            decoded.Attach(type, ReadU32(row + 1)); //Same-type legacy replacement discards the new clone.
        else return false;
    }
    markers = decoded;
    cursor = row;
    return true;
}

StateMarkerPacket EncodeStateMarker(std::uint32_t characterId, StateMarkerType type,
    std::uint32_t remainingSeconds, main_to_db::StateMarkerMode mode)
{
    StateMarkerPacket packet{};
    auto* out = WriteU16(packet.data(), static_cast<std::uint16_t>(packet.size()));
    *out++ = main_to_db::saveBuffRemain;
    out = WriteU32(out, characterId);
    *out++ = static_cast<std::uint8_t>(type);
    out = WriteU32(out, remainingSeconds);
    *out = static_cast<std::uint8_t>(mode);
    return packet;
}

} // namespace protocol
} // namespace mainsvrt
