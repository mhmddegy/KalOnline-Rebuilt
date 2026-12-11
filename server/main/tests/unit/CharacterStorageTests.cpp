#include "mainsvrt/protocol/CharacterInventory.h"
#include "mainsvrt/protocol/StorageTransfers.h"
#include "mainsvrt/world/ItemDefinitions.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <vector>

namespace {

bool Check(bool passed, const char* step)
{
    if (!passed) {
        std::fprintf(stderr, "Character storage test failed to %s\n", step);
    }
    return passed;
}

bool CheckCocoonWithdrawal()
{
    using namespace mainsvrt;
    using namespace mainsvrt::protocol;
    CItemDefinitions definitions;
    if (!definitions.Register(61000, InventoryItemKind::Cocoon, 1u << 2)) return false;
    const PersistedItemRow stored{{
        0x48, 0xee, 0x34, 0x12, 0, 0, 0, 0x11, 0, 0, 0, 0x10, 6, 0, 0,
        1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
    }};
    InventoryItem output{};
    output.id = 7;
    if (!Check(!DecodeStoredTransferItem(stored, definitions, 2, output) && output.id == 7,
               "refuse cocoon withdrawal without publishing a carried item")) return false;

    const StoredInventory inventory{{0x1234, stored}};
    std::array<std::uint8_t, 30> packet{};
    return Check(EncodeStoredInventory(inventory, packet.data(), packet.size()) == packet.size() &&
                 std::equal(stored.begin(), stored.end(), packet.begin() + 4),
                 "retain the complete stored cocoon row in the storage snapshot");
}

bool CheckQuestWithdrawalBound()
{
    using namespace mainsvrt;
    using namespace mainsvrt::protocol;
    CItemDefinitions definitions;
    if (!definitions.Register(361, InventoryItemKind::QuestCommon, 1u << 2, true)) return false;
    PersistedItemRow row{};
    row[0] = 0x69; row[1] = 1; row[2] = 7;
    row[7] = item_info::stored; row[11] = 2;
    InventoryItem unchanged{}; unchanged.id = 123;
    return Check(!DecodeStoredTransferItem(row, definitions, 2, unchanged) && unchanged.id == 123,
                 "leave quest-common withdrawal untouched until its ownership path is recovered");
}
} // namespace

bool RunCharacterStorageTests()
{
    if (!CheckQuestWithdrawalBound()) return false;
    using mainsvrt::protocol::DecodeStoredInventory;
    using mainsvrt::protocol::EncodeStoredInventory;
    mainsvrt::protocol::StoredInventory inventory;
    const std::array<std::uint8_t, 26> ordinary{{
        0xeb, 0xfd, 0x34, 0x12, 0x00, 0x00, 0xf1, 0x10, 0x29, 0x38, 0x47, 0x56, 0x65,
        0x74, 0x83, 0x92, 0xa1, 0xb0, 0xcf, 0xde, 0xed, 0xfc, 0x15, 0x26, 0x37, 0x48
    }};
    const std::array<std::uint8_t, 26> highBit{{
        0x37, 0xe8, 0x36, 0x12, 0x00, 0x80, 0x00, 0xf0, 0x02, 0x04, 0x06, 0x08, 0x0a,
        0x0c, 0x0e, 0x01, 0x03, 0x05, 0x07, 0x09, 0x0b, 0x0d, 0x0f, 0x81, 0x91, 0xa1
    }};
    auto duplicate = ordinary;
    duplicate.front() = 0x77;
    duplicate.back() = 0x88;

    std::vector<std::uint8_t> load{3};
    load.insert(load.end(), ordinary.begin(), ordinary.end());
    load.insert(load.end(), highBit.begin(), highBit.end());
    load.insert(load.end(), duplicate.begin(), duplicate.end());
    const auto sectionSize = load.size();
    load.push_back(0x5a);  // The next section begins here.

    const auto* cursor = load.data();
    if (!Check(DecodeStoredInventory(cursor, load.data() + load.size(), inventory) &&
               cursor == load.data() + sectionSize && inventory.size() == 2,
               "consume only the storage section, retaining both unique rows")) {
        return false;
    }

    constexpr auto signedHighBitId = (std::numeric_limits<std::int32_t>::min)() + 0x1236;
    auto item = inventory.cbegin();
    if (!Check(item->first == signedHighBitId && item->second == highBit,
               "retain the exact high-bit row first in signed instance-ID order")) {
        return false;
    }
    ++item;
    if (!Check(item->first == 0x1234 && item->second == ordinary,
               "keep the complete first row for a duplicate instance ID")) {
        return false;
    }

    std::vector<std::uint8_t> expected{56, 0, 88, 2};
    expected.insert(expected.end(), highBit.begin(), highBit.end());
    expected.insert(expected.end(), ordinary.begin(), ordinary.end());
    std::array<std::uint8_t, mainsvrt::protocol::maxStoragePacketSize> packet;
    constexpr std::uint8_t sentinel = 0xa5;
    packet.fill(sentinel);
    if (!Check(EncodeStoredInventory(inventory, packet.data(), expected.size() - 1) == 0 &&
               std::all_of(packet.begin(), packet.end(), [sentinel](std::uint8_t byte) { return byte == sentinel; }),
               "leave the destination untouched when the frame does not fit") ||
        !Check(EncodeStoredInventory(inventory, packet.data(), expected.size()) == expected.size() &&
               std::equal(expected.begin(), expected.end(), packet.begin()) && packet[expected.size()] == sentinel,
               "emit the exact storage reply with both raw rows in signed instance-ID order")) {
        return false;
    }

    const auto beforeFailure = inventory;
    load[3] = 0xfe;  // Change the first IID so partial ingestion would alter storage.
    cursor = load.data();
    if (!Check(!DecodeStoredInventory(cursor, load.data() + sectionSize - 1, inventory) &&
               cursor == load.data() && inventory == beforeFailure,
               "preserve cursor and storage after a truncated final row") ||
        !Check(!DecodeStoredInventory(cursor, load.data(), inventory) &&
               cursor == load.data() && inventory == beforeFailure,
               "preserve cursor and storage when the count is absent")) {
        return false;
    }

    const std::array<std::uint8_t, 2> empty{{0, 0x5a}};
    cursor = empty.data();
    const std::array<std::uint8_t, 4> emptyReply{{4, 0, 88, 0}};
    return Check(DecodeStoredInventory(cursor, empty.data() + empty.size(), inventory) &&
                 cursor == empty.data() + 1 && inventory.empty(), "clear storage and consume only the zero count") &&
        Check(EncodeStoredInventory(inventory, packet.data(), emptyReply.size()) == emptyReply.size() &&
              std::equal(emptyReply.begin(), emptyReply.end(), packet.begin()), "send the exact empty storage reply") &&
        CheckCocoonWithdrawal();
}
