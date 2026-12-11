#include "mainsvrt/protocol/StorageTransfers.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PacketOpcodes.h"

#include <algorithm>

namespace mainsvrt {
namespace protocol {

bool DecodeStoredTransferItem(const PersistedItemRow& row, const CItemDefinitions& definitions, int country,
                              InventoryItem& item)
{
    std::array<std::uint8_t, 1 + PersistedItemRow{}.size()> rows{};
    rows[0] = 1;
    std::copy(row.begin(), row.end(), rows.begin() + 1);
    const auto* cursor = rows.data();
    std::vector<InventoryItem> decoded;
    // Unsupported transfers leave their raw storage snapshot rows in place.
    if (!DecodeCharacterInventory(cursor, rows.data() + rows.size(), definitions, country, decoded) ||
        decoded.size() != 1 || decoded.front().questCommon || !decoded.front().SupportsGenericItemOperations()) {
        return false;
    }
    item = decoded.front();
    item.info &= ~item_info::stored;
    return true;
}

PersistedItemRow MakeDepositedStorageRow(const InventoryItem& item)
{
    if (!item.weapon.present && !item.armor.present) {
        auto row = MakeDepositedGeneralItemRow(item);
        if (item.currency) row[17] = 0;
        return row;
    }
    std::array<std::uint8_t, weaponInventoryRowSize> client{};
    EncodeClientInventoryRow(item, client.data(), client.size());
    PersistedItemRow row{};
    WriteU16(row.data(), item.index);
    WriteU32(row.data() + 2, item.id);
    std::copy(client.begin() + 6, client.end(), row.begin() + 6);
    return row;
}

std::vector<std::uint8_t> EncodeStorageItemAddition(const InventoryItem& item)
{
    std::vector<std::uint8_t> frame(3 + ClientInventoryRowSize(item));
    WriteU16(frame.data(), static_cast<std::uint16_t>(frame.size()));
    frame[2] = main_to_client::itemAdded;
    EncodeClientInventoryRow(item, frame.data() + 3, frame.size() - 3);
    return frame;
}

} // namespace protocol
} // namespace mainsvrt
