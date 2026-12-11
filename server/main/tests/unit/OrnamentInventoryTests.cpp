#include "mainsvrt/protocol/CharacterInventory.h"
#include "mainsvrt/protocol/ItemDestruction.h"
#include "mainsvrt/protocol/ItemPrefixChange.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/world/ItemDefinitions.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <vector>

namespace {
using namespace mainsvrt;

constexpr protocol::PersistedItemRow richRow{{
    0x22,0xec,0xaa,0xbb,0x0d,0,7,200,0,0,0,1,0,0,0,
    13,12,145,1,2,3,4,1,6,7,8}};
constexpr std::array<std::uint8_t,15> clientRow{{
    0xaa,0xbb,0x0d,0,0x22,0xec,7,200,0,0,0,1,0,0,0}};

bool RegisterOrnaments(CItemDefinitions& definitions)
{
    for (int slot = 0; slot < 3; ++slot) {
        const OrnamentDefinition ornament{static_cast<OrnamentSubtype>(slot+9)};
        if (!definitions.RegisterOrnament(static_cast<std::uint16_t>(60450+slot),2,ornament)) return false;
    }
    CItemDefinitions::Prefix prefix;
    prefix.level = 1;
    return definitions.RegisterPrefix(7,prefix);
}

bool DecodeOne(const protocol::PersistedItemRow& row, const CItemDefinitions& definitions,
               protocol::InventoryItem& result)
{
    std::array<std::uint8_t,27> packet{};
    packet[0] = 1;
    std::copy(row.begin(),row.end(),packet.begin()+1);
    const auto* cursor = packet.data();
    std::vector<protocol::InventoryItem> items;
    std::vector<std::uint8_t> corrections;
    if (!protocol::DecodeCharacterInventory(cursor,packet.data()+packet.size(),definitions,1,items,nullptr,&corrections) ||
        cursor != packet.data()+packet.size() || items.size() != 1 || !corrections.empty()) return false;
    result = items.front();
    return true;
}

bool PersistedSchema()
{
    CItemDefinitions definitions;
    if (!RegisterOrnaments(definitions)) return false;
    for (int slot = 0; slot < 3; ++slot) {
        auto row = richRow;
        protocol::WriteU16(row.data(),static_cast<std::uint16_t>(60450+slot));
        protocol::InventoryItem item{};
        if (!DecodeOne(row,definitions,item) || !item.ornament || item.currency || item.stackable ||
            item.weapon.present || item.armor.present || item.id != 900010 || item.index != 60450+slot ||
            item.prefix != 7 || item.info != 200 || item.quantity != 1 || item.version != 145 ||
            protocol::ClientInventoryRowSize(item) != 15) return false;

        // Every gear-extension byte may be nonneutral without becoming live
        // armor/weapon state or generating modifier-correction writes.
        std::fill(row.begin()+15,row.end(),std::uint8_t{255});
        row[17] = 222;
        protocol::WriteU32(row.data()+7,137);
        protocol::WriteU32(row.data()+11,3);
        if (!DecodeOne(row,definitions,item) || !item.ornament || item.version != 222 ||
            item.info != 137 || item.quantity != 3 || item.weapon.maximumEndurance ||
            item.weapon.extraAttack || item.armor.currentEndurance || item.armor.extraDefense) return false;
    }
    return true;
}

bool ClientRowsAndMetadata()
{
    CItemDefinitions definitions;
    if (!RegisterOrnaments(definitions)) return false;
    protocol::InventoryItem item{};
    if (!DecodeOne(richRow,definitions,item)) return false;
    std::array<std::uint8_t,17> output;
    output.fill(0xcc);
    if (protocol::EncodeClientInventoryRow(item,output.data(),15) != 15 ||
        !std::equal(clientRow.begin(),clientRow.end(),output.begin()) || output[15] != 0xcc || output[16] != 0xcc) return false;
    output.fill(0xcc);
    if (protocol::EncodeClientInventoryRow(item,output.data(),14) ||
        !std::all_of(output.begin(),output.end(),[](std::uint8_t value) { return value == 0xcc; })) return false;
    constexpr std::array<std::uint8_t,18> notice{{
        18,0,92,0xaa,0xbb,0x0d,0,0x22,0xec,7,200,0,0,0,1,0,0,0}};
    const auto encoded = protocol::EncodeItemPrefixNotice(item);
    if (encoded.size() != notice.size() || !std::equal(notice.begin(),notice.end(),encoded.begin())) return false;
    constexpr std::array<std::uint8_t,19> inventory{{
        19,0,4,1,0xaa,0xbb,0x0d,0,0x22,0xec,7,200,0,0,0,1,0,0,0}};
    std::array<std::uint8_t,19> encodedInventory{};
    if (protocol::EncodeCharacterInventory({item},encodedInventory.data(),encodedInventory.size()) != 19 ||
        encodedInventory != inventory) return false;

    const auto metadata = protocol::MakeItemDestructionMetadata(item);
    if (metadata.words != std::array<std::uint32_t,3>{{0x07009100u,0,0}}) return false;
    constexpr std::array<std::uint8_t,30> deletion{{
        30,0,3,0xaa,0xbb,0x0d,0,0x95,0x20,0,0,0x22,0xec,1,0,0,0,27,
        0,0x91,0,7,0,0,0,0,0,0,0,0}};
    if (protocol::EncodeItemDeletion(8341,item,27,metadata) != deletion) return false;
    // A live DWORD prefix retains its identity; row/audit packing takes its low byte.
    item.prefix = -1;
    if (protocol::MakeItemDestructionMetadata(item).words !=
        std::array<std::uint32_t,3>{{0xff009100u,0,0}}) return false;
    const auto wideNotice = protocol::EncodeItemPrefixNotice(item);
    return item.prefix == -1 && wideNotice.size() == 18 && wideNotice[9] == 255;
}

bool PrefixAndKindBoundaries()
{
    CItemDefinitions definitions;
    if (!RegisterOrnaments(definitions)) return false;
    auto row = richRow;
    row[6] = 99;
    protocol::InventoryItem item{};
    if (!DecodeOne(row,definitions,item) || item.prefix || !item.ornament || item.version != 145) return false;
    CItemDefinitions::Prefix effectful;
    effectful.attributes.emplace("strength",std::vector<std::int32_t>{1});
    if (!definitions.RegisterPrefix(8,effectful)) return false;
    row[6] = 8;
    std::array<std::uint8_t,27> packet{}; packet[0] = 1;
    std::copy(row.begin(),row.end(),packet.begin()+1);
    const auto* cursor = packet.data();
    std::vector<protocol::InventoryItem> unchanged;
    // Positive prefix-stat consumers remain an explicit unsupported scope;
    // this refusal is not presented as matching Original behavior.
    if (protocol::DecodeCharacterInventory(cursor,packet.data()+packet.size(),definitions,1,unchanged) ||
        cursor != packet.data() || !unchanged.empty()) return false;
    const OrnamentDefinition unknown{static_cast<OrnamentSubtype>(12)};
    return !definitions.RegisterOrnament(60459,2,unknown);
}
} // namespace

bool RunOrnamentInventoryTests()
{
    return PersistedSchema() && ClientRowsAndMetadata() && PrefixAndKindBoundaries();
}
