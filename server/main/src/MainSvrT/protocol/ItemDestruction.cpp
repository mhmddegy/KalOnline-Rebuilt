#include "mainsvrt/protocol/ItemDestruction.h"

#include "mainsvrt/net/ClientHandshake.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PacketOpcodes.h"

namespace mainsvrt { namespace protocol {
bool DecodeItemDestruction(std::uint8_t row, const std::uint8_t* data, std::size_t size, std::uint32_t& itemId)
{
    if (!data || size < sizeof(std::uint32_t)) return false;
    itemId = CClientHandshake::DecodeDword(row, data);
    return true;
}

bool DecodeEquipmentOperation(std::uint8_t row, const std::uint8_t* data, std::size_t size, EquipmentOperation& request)
{
    if (!data || size < 5) return false;
    const auto mode = CClientHandshake::DecodeByte(row, data[0]);
    if (mode > static_cast<std::uint8_t>(EquipmentOperationMode::Enhance)) return false;
    request = {static_cast<EquipmentOperationMode>(mode), CClientHandshake::DecodeDword(row, data + 1)};
    return true;
}

std::array<std::uint8_t, 8> EncodeItemDestructionRemoval(std::uint32_t itemId, std::uint8_t reason)
{
    std::array<std::uint8_t, 8> frame{8, 0, main_to_client::itemRemoved};
    WriteU32(frame.data() + 3, itemId);
    frame[7] = reason;
    return frame;
}

std::array<std::uint8_t, 8> EncodeWeaponEnhancementDestroyed(std::uint32_t itemId)
{
    std::array<std::uint8_t, 8> frame{8, 0, main_to_client::messageWithValue, main_to_client::weapon_enhancement::destroyed};
    WriteU32(frame.data() + 4, itemId);
    return frame;
}

ItemDeletionMetadata MakeItemDestructionMetadata(const InventoryItem& item) noexcept
{
    if (item.currency) return {};
    const auto version = std::uint32_t{item.version} << 8;
    const auto prefix = static_cast<std::uint32_t>(item.prefix) << 24;
    if (item.ornament) return {{version | prefix, 0, 0}};
    if (item.weapon.present) {
        const auto& w = item.weapon;
        return {{std::uint32_t{w.extraAttack} | version | (std::uint32_t{w.maximumEndurance} << 16) | prefix,
                 (std::uint32_t{w.extraHit} << 8) | (std::uint32_t{w.extraMagic} << 24),
                 (std::uint32_t{w.upgradeRate} << 8) | (std::uint32_t{w.upgradeLevel} << 16) | (std::uint32_t{static_cast<std::uint8_t>(w.protection)} << 24)}};
    }
    if (item.armor.present) {
        const auto& a = item.armor;
        return {{version | (std::uint32_t{a.maximumEndurance} << 16) | prefix,
                 std::uint32_t{a.extraDodge} | (std::uint32_t{a.extraDefense} << 16),
                 std::uint32_t{static_cast<std::uint8_t>(a.protection)} << 24}};
    }
    return {{version, 0, 0}};
}
} } // namespace mainsvrt::protocol
