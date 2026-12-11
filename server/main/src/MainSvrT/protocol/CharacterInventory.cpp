#include "mainsvrt/protocol/CharacterInventory.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PacketOpcodes.h"
#include "mainsvrt/world/ItemDefinitions.h"

#include <algorithm>
#include <iterator>
#include <limits>

namespace mainsvrt {
namespace protocol {
namespace {

// The DB row starts with the index, then the remaining 24 bytes read by the item factory.
constexpr std::size_t persistedInventoryRowSize = PersistedItemRow{}.size();
constexpr std::size_t persistedItemVersionOffset = 17;
constexpr std::size_t persistedItemInfoOffset = 7;
constexpr std::size_t persistedItemQuantityOffset = 11;
constexpr auto maxQuantity = static_cast<std::uint32_t>((std::numeric_limits<std::int32_t>::max)());

const std::uint8_t* ItemRowsEnd(const std::uint8_t* cursor, const std::uint8_t* end)
{
    if (!cursor || !end || cursor >= end) {
        return nullptr;
    }
    const auto size = 1 + *cursor * persistedInventoryRowSize;
    return size <= static_cast<std::size_t>(end - cursor) ? cursor + size : nullptr;
}

InventoryItem DecodeGeneralItem(const std::uint8_t* row, bool stackable)
{
    return {ReadU32(row + 2), ReadU16(row), row[6], ReadU32(row + 7), ReadU32(row + 11),
            row[persistedItemVersionOffset], stackable};
}

std::uint8_t ReadWeaponModifier(std::uint8_t value, std::uint8_t limit)
{
    return value <= limit ? value : 0;
}

WeaponItemDetails DecodeWeaponDetails(const std::uint8_t* row)
{
    return {true, row[15], row[16], ReadWeaponModifier(row[18], 20), ReadWeaponModifier(row[19], 20),
            ReadWeaponModifier(row[20], 10), ReadWeaponModifier(row[21], 20), ReadWeaponModifier(row[22], 1),
            row[23], row[24], row[25]};
}

void WriteGeneralItem(std::uint8_t* row, const InventoryItem& item)
{
    WriteU32(row, item.id);
    WriteU16(row + 4, item.index);
    row[6] = static_cast<std::uint8_t>(item.prefix);
    WriteU32(row + 7, item.info);
    WriteU32(row + 11, item.quantity);
}

void WriteWeaponDetails(std::uint8_t* row, const InventoryItem& item)
{
    const auto& weapon = item.weapon;
    const std::uint8_t details[] = {weapon.maximumEndurance, weapon.currentEndurance, item.version, weapon.extraAttack,
                                    weapon.extraMagic, weapon.extraDefense, weapon.extraHit, weapon.extraDodge,
                                    static_cast<std::uint8_t>(weapon.protection), weapon.upgradeLevel, weapon.upgradeRate};
    std::copy(std::begin(details), std::end(details), row);
}

GeneralItemAdditionFrame EncodeGeneralItemFrame(const InventoryItem& item, std::uint8_t opcode)
{
    GeneralItemAdditionFrame frame;
    WriteU16(frame.data(), static_cast<std::uint16_t>(frame.size()));
    frame[2] = opcode;
    WriteGeneralItem(frame.data() + 3, item);
    return frame;
}

std::uint8_t* WriteItemQuantityChange(std::uint8_t* output, std::uint16_t size, std::uint8_t opcode,
                                     std::uint32_t ownerId, const InventoryItem& item, std::uint32_t quantity,
                                     std::uint8_t reason)
{
    output = WriteU16(output, size);
    *output++ = opcode;
    output = WriteU32(output, item.id);
    output = WriteU32(output, ownerId);
    output = WriteU16(output, item.index);
    output = WriteU32(output, quantity);
    *output++ = reason;
    return output;
}

StackConsumptionFrame EncodeQuantityReduction(std::uint32_t ownerId, const InventoryItem& item, std::uint32_t amount,
                                               std::uint8_t reason, std::uint32_t deleteDetail)
{
    if (!ownerId || !item.SupportsGenericItemOperations() || !item.quantity || item.quantity > maxQuantity || amount > item.quantity) {
        return {};
    }

    StackConsumptionFrame frame{};
    const bool remove = item.quantity == amount;
    frame.size = static_cast<std::uint16_t>(remove ? frame.bytes.size() : ItemQuantityUpdateFrame{}.size());
    auto* output = WriteItemQuantityChange(frame.bytes.data(), frame.size,
                                          remove ? main_to_db::deleteItem : main_to_db::updateItemQuantity,
                                          ownerId, item, remove ? item.quantity : std::uint32_t{0} - amount, reason);
    if (remove) {
        WriteU32(output, deleteDetail);
    }
    return frame;
}

} // namespace

bool DecodeCharacterInventory(const std::uint8_t*& cursor, const std::uint8_t* end, const CItemDefinitions& definitions,
                            int country, std::vector<InventoryItem>& result, std::uint32_t* currencyItemId,
                            std::vector<std::uint8_t>* armorCorrections,
                            std::vector<std::uint32_t>* loadedOptionInfos)
{
    const auto* rowsEnd = ItemRowsEnd(cursor, end);
    if (!rowsEnd) {
        return false;
    }

    std::vector<InventoryItem> decoded;
    decoded.reserve(*cursor);
    std::vector<std::uint32_t> optionInfos;
    if (loadedOptionInfos) optionInfos.reserve(*cursor);
    std::uint32_t loadedCurrency = 0;
    for (const auto* row = cursor + 1; row != rowsEnd; row += persistedInventoryRowSize) {
        const auto index = ReadU16(row);
        const auto definition = definitions.Find(index, country);
        if (definition.kind == InventoryItemKind::Missing) {
            continue;
        }
        const auto info = ReadU32(row + 7);
        const bool currency = definition.kind == InventoryItemKind::Currency;
        const bool weapon = definition.kind == InventoryItemKind::Weapon;
        const bool armor = definition.kind == InventoryItemKind::Armor;
        const bool ornament = definition.kind == InventoryItemKind::Ornament;
        const bool cocoon = definition.kind == InventoryItemKind::Cocoon;
        const bool questCommon = definition.kind == InventoryItemKind::QuestCommon;
        const bool carriedOnly = definition.kind == InventoryItemKind::CarriedGeneral;
        const auto* prefix = cocoon ? nullptr : definitions.FindPrefix(static_cast<std::int32_t>(row[6]));
        const auto resolvedPrefix = prefix ? row[6] : std::uint8_t{0};
        //Only complete recovered maps reach the shared equipment consumers.
        const bool unsupportedEquipmentPrefix = prefix &&
            prefix->attributes.size() != prefix->modifiers.size();
        if ((!currency && !weapon && !armor && !ornament && !cocoon && !carriedOnly && !questCommon &&
             definition.kind != InventoryItemKind::General) ||
            ((weapon || armor || ornament) && unsupportedEquipmentPrefix) ||
            (weapon && definition.weapon.subtype == WeaponSubtype::Sword2h && ReadU32(row + 11) > 1) ||
            (armor && ReadU32(row + 11) > 1)) {
            return false;
        }
        auto item = DecodeGeneralItem(row, definition.stackable);
        item.currency = currency;
        item.questCommon = questCommon;
        item.ornament = ornament;
        item.carriedOnly = carriedOnly;
        item.prefix = resolvedPrefix;
        item.prefixResolved = prefix != nullptr;
        if (cocoon) {
            // 42E710 uses the stored quantity column for experience and keeps one live item.
            item.cocoon = {true, row[15], item.quantity, 0, definition.cocoonSpecies};
            item.quantity = 1;
            item.stackable = false;
            item.info |= item_info::cocoon;
        } else if (weapon) {
            item.weapon = DecodeWeaponDetails(row);
        } else if (armor) {
            item.armor = DecodeArmorItemDetails(row + 15);
            if (armorCorrections && item.armor.correctedModifiers) {
                armorCorrections->push_back(item.armor.correctedModifiers);
            }
        }
        if (currency && std::none_of(decoded.begin(), decoded.end(),
                                     [&](const InventoryItem& previous) { return previous.id == item.id; })) {
            loadedCurrency = item.id;
        }
        decoded.push_back(item);
        //456C40 applies options before map insertion: retain WIRE order and
        //duplicate-row effects, regardless of later wear requirements/slots.
        if (loadedOptionInfos && (info & item_info::equipped) && (info & item_info::wearBonuses))
            optionInfos.push_back(info);
    }

    // The original tree uses signed IIDs and keeps the first registration for an IID.
    std::stable_sort(decoded.begin(), decoded.end(), [](const InventoryItem& left, const InventoryItem& right) {
        constexpr std::uint32_t signBit = 0x80000000u;
        return (left.id ^ signBit) < (right.id ^ signBit);
    });
    decoded.erase(std::unique(decoded.begin(), decoded.end(), [](const InventoryItem& left, const InventoryItem& right) {
        return left.id == right.id;
    }), decoded.end());
    result.swap(decoded);
    if (loadedOptionInfos) loadedOptionInfos->swap(optionInfos);
    if (currencyItemId) {
        *currencyItemId = loadedCurrency;
    }
    cursor = rowsEnd;
    return true;
}

bool DecodeStoredInventory(const std::uint8_t*& cursor, const std::uint8_t* end, StoredInventory& result)
{
    const auto* rowsEnd = ItemRowsEnd(cursor, end);
    if (!rowsEnd) {
        return false;
    }

    StoredInventory decoded;
    for (const auto* row = cursor + 1; row != rowsEnd; row += persistedInventoryRowSize) {
        const auto id = static_cast<std::int32_t>(ReadU32(row + sizeof(std::uint16_t)));
        PersistedItemRow bytes;
        std::copy_n(row, bytes.size(), bytes.begin());
        decoded.emplace(id, bytes);
    }
    result.swap(decoded);
    cursor = rowsEnd;
    return true;
}

bool DecodeStoredGeneralItem(const PersistedItemRow& row, const CItemDefinitions& definitions, int country,
                             InventoryItem& item)
{
    const auto definition = definitions.Find(ReadU16(row.data()), country);
    if (definition.kind != InventoryItemKind::General) {
        return false;
    }
    auto decoded = DecodeGeneralItem(row.data(), definition.stackable);
    if (decoded.prefix || (decoded.info & item_info::equipped)) {
        return false;
    }
    decoded.info &= ~item_info::stored;
    item = decoded;
    return true;
}

bool DecodeClaimedGeneralItem(const PersistedItemRow& row, const CItemDefinitions& definitions, int country,
                              InventoryItem& item)
{
    const auto definition = definitions.Find(ReadU16(row.data()), country);
    if (definition.kind != InventoryItemKind::General) {
        return false;
    }
    const auto decoded = DecodeGeneralItem(row.data(), definition.stackable);
    if (!decoded.id || decoded.id > maxQuantity || !decoded.quantity || decoded.quantity > maxQuantity ||
        (!decoded.stackable && decoded.quantity != 1) ||
        (decoded.info & (item_info::equipped | item_info::stored))) {
        return false;
    }
    item = decoded;
    return true;
}

bool MakeGeneratedGeneralStack(std::uint16_t index, std::uint32_t quantity, const CItemDefinitions& definitions,
                               int country, InventoryItem& item)
{
    const auto definition = definitions.Find(index, country);
    if (definition.kind != InventoryItemKind::General || !definition.stackable || !quantity || quantity > maxQuantity) {
        return false;
    }
    item = {0, index, 0, 0, quantity, 0, true};
    return true;
}

bool CanMergeGeneralStacks(const InventoryItem& target, const InventoryItem& source, int country)
{
    return source.SupportsGenericItemOperations() && target.SupportsGenericItemOperations() &&
        source.stackable && target.stackable && !source.currency && !target.currency && target.index == source.index &&
        (target.info & item_info::stackMergeMask) == (source.info & item_info::stackMergeMask) &&
        (country != 2 || target.version == source.version);
}

bool CanMergeCurrencyStacks(const InventoryItem& target, const InventoryItem& source)
{
    return source.stackable && source.currency && target.currency && target.index == source.index;
}

bool DecodeClaimedCurrencyItem(const PersistedItemRow& row, const CItemDefinitions& definitions, int country,
                               InventoryItem& item)
{
    const auto definition = definitions.Find(ReadU16(row.data()), country);
    if (definition.kind != InventoryItemKind::Currency) {
        return false;
    }
    auto decoded = DecodeGeneralItem(row.data(), definition.stackable);
    if (!decoded.id || decoded.id > maxQuantity || !decoded.quantity || decoded.quantity > maxQuantity ||
        (!decoded.stackable && decoded.quantity > 1) || (decoded.info & (item_info::equipped | item_info::stored))) {
        return false;
    }
    decoded.currency = true;
    item = decoded;
    return true;
}

std::vector<InventoryItem>::iterator FindInventoryPosition(std::vector<InventoryItem>& inventory, std::uint32_t id)
{
    return std::lower_bound(inventory.begin(), inventory.end(), id,
        [](const InventoryItem& entry, std::uint32_t candidate) {
            constexpr std::uint32_t signBit = 0x80000000u;
            return (entry.id ^ signBit) < (candidate ^ signBit);
        });
}

std::vector<InventoryItem>::const_iterator FindInventoryPosition(const std::vector<InventoryItem>& inventory, std::uint32_t id)
{
    return std::lower_bound(inventory.begin(), inventory.end(), id, [](const InventoryItem& item, std::uint32_t key) {
        constexpr std::uint32_t signBit = 0x80000000u;
        return (item.id ^ signBit) < (key ^ signBit);
    });
}

std::vector<InventoryItem>::iterator FindFundedWallet(std::vector<InventoryItem>& inventory, std::uint32_t walletId,
                                                     std::uint32_t amount)
{
    const auto wallet = FindInventoryPosition(inventory, walletId);
    if (!walletId || wallet == inventory.end() || wallet->id != walletId || !wallet->currency ||
        wallet->quantity < amount || wallet->quantity > maxQuantity) {
        return inventory.end();
    }
    return wallet;
}

bool StorageRowMatchesStack(const PersistedItemRow& row, const InventoryItem& item, int country)
{
    return ReadU16(row.data()) == item.index && (ReadStoredItemInfo(row) & item_info::stackMergeMask) ==
        (item.info & item_info::stackMergeMask) && (country != 2 || row[persistedItemVersionOffset] == item.version);
}

std::uint32_t ReadStoredItemInfo(const PersistedItemRow& row)
{
    return ReadU32(row.data() + persistedItemInfoOffset);
}

std::uint32_t ReadStoredItemQuantity(const PersistedItemRow& row)
{
    return ReadU32(row.data() + persistedItemQuantityOffset);
}

void WriteStoredItemQuantity(PersistedItemRow& row, std::uint32_t quantity)
{
    WriteU32(row.data() + persistedItemQuantityOffset, quantity);
}

PersistedItemRow MakeDepositedGeneralItemRow(const InventoryItem& item)
{
    PersistedItemRow row{};
    auto* cursor = WriteU16(row.data(), item.index);
    cursor = WriteU32(cursor, item.id);
    *cursor++ = 0;
    cursor = WriteU32(cursor, item.info & item_info::stackMergeMask);
    WriteU32(cursor, item.quantity);
    row[persistedItemVersionOffset] = item.version;
    return row;
}

std::size_t ClientInventoryRowSize(const InventoryItem& item) noexcept
{
    if (item.cocoon.present) return cocoonInventoryRowSize;
    if (item.ornament) return ornamentInventoryRowSize;
    return item.weapon.present || item.armor.present ? weaponInventoryRowSize : generalInventoryRowSize;
}

std::size_t EncodeClientInventoryRow(const InventoryItem& item, std::uint8_t* row, std::size_t capacity,
                                      std::uint32_t quantity)
{
    const auto size = ClientInventoryRowSize(item);
    if (!row || capacity < size) return 0;
    WriteGeneralItem(row, item);
    if (item.cocoon.present) {
        // 42E640 writes the grade after experience and clears the ten-byte tail.
        row[6] = 0;
        WriteU32(row + 11, item.cocoon.experience);
        row[15] = item.cocoon.grade;
        std::fill(row + 16, row + size, std::uint8_t{0});
        return size;
    }
    if (quantity) WriteU32(row + 11, quantity);
    if (!item.ornament && item.weapon.present) WriteWeaponDetails(row + generalInventoryRowSize, item);
    else if (!item.ornament && item.armor.present) EncodeArmorItemDetails(item.armor, item.version, row + generalInventoryRowSize);
    return size;
}

std::vector<std::uint8_t> EncodeClientItemInsertion(const InventoryItem& item)
{
    std::vector<std::uint8_t> packet(3 + ClientInventoryRowSize(item));
    WriteU16(packet.data(), static_cast<std::uint16_t>(packet.size()));
    packet[2] = main_to_client::itemInserted;
    EncodeClientInventoryRow(item, packet.data() + 3, packet.size() - 3);
    return packet;
}

std::uint16_t EncodeCharacterInventory(const std::vector<InventoryItem>& items, std::uint8_t* packet, std::size_t capacity)
{
    if (items.size() > maxInventoryItems) {
        return 0;
    }
    std::size_t size = inventoryPacketHeaderSize;
    for (const auto& item : items) {
        if (!item.invalidated) size += ClientInventoryRowSize(item);
    }
    if (!packet || size > capacity) {
        return 0;
    }

    WriteU16(packet, static_cast<std::uint16_t>(size));
    packet[2] = main_to_client::inventory;
    packet[3] = static_cast<std::uint8_t>(items.size());
    auto* row = packet + inventoryPacketHeaderSize;
    for (const auto& item : items) {
        //457FC2 skips invalidated bodies;458002 still writes the full map count.
        if (!item.invalidated)
            row += EncodeClientInventoryRow(item, row, capacity - static_cast<std::size_t>(row - packet));
    }
    return static_cast<std::uint16_t>(size);
}

std::array<std::uint8_t, 13> EncodeEquipmentChange(std::uint32_t worldId, std::uint32_t itemId,
                                                   std::uint16_t index, bool putOn)
{
    const auto opcode = putOn ? main_to_client::itemPutOn : main_to_client::itemPutOff;
    std::array<std::uint8_t, 13> frame{13, 0, opcode};
    auto* output = WriteU32(frame.data() + 3, worldId);
    output = WriteU32(output, itemId);
    WriteU16(output, index);
    return frame;
}

std::array<std::uint8_t, 7> EncodeEquipmentWrite(std::uint32_t itemId, bool putOn)
{
    const auto opcode = putOn ? main_to_db::putOnItem : main_to_db::putOffItem;
    std::array<std::uint8_t, 7> frame{7, 0, opcode};
    WriteU32(frame.data() + 3, itemId);
    return frame;
}

CocoonProgressFrame EncodeCocoonProgress(std::uint32_t characterId, const InventoryItem& item,
    main_to_db::CocoonProgressMode mode)
{
    CocoonProgressFrame frame{17, 0, main_to_db::saveCocoonProgress};
    auto* output = WriteU32(frame.data() + 3, item.id);
    output = WriteU32(output, characterId);
    output = WriteU32(output, item.cocoon.experience);
    *output++ = item.cocoon.grade;
    *output = static_cast<std::uint8_t>(mode);
    return frame;
}

std::array<std::uint8_t, 3 + cocoonInventoryRowSize> EncodeCocoonGrowth(const InventoryItem& item)
{
    std::array<std::uint8_t, 3 + cocoonInventoryRowSize> frame{};
    WriteU16(frame.data(), static_cast<std::uint16_t>(frame.size()));
    frame[2] = main_to_client::itemProtectionChanged; // Opcode92 carries a complete updated item row.
    EncodeClientInventoryRow(item, frame.data() + 3, frame.size() - 3);
    return frame;
}

GeneralItemAdditionFrame EncodeGeneralItemAddition(const InventoryItem& item)
{
    return EncodeGeneralItemFrame(item, main_to_client::itemAdded);
}

GeneralItemAdditionFrame EncodeGeneralItemInsertion(const InventoryItem& item)
{
    return EncodeGeneralItemFrame(item, main_to_client::itemInserted);
}

ItemOwnerChangeFrame EncodeItemOwnerChange(std::uint32_t oldOwner, std::uint32_t newOwner,
                                           const InventoryItem& item, std::uint8_t reason)
{
    ItemOwnerChangeFrame frame;
    auto* output = WriteU16(frame.data(), static_cast<std::uint16_t>(frame.size()));
    *output++ = main_to_db::updateItemOwner;
    output = WriteU32(output, item.id);
    output = WriteU32(output, oldOwner);
    output = WriteU32(output, newOwner);
    output = WriteU16(output, item.index);
    *output++ = reason;
    WriteU32(output, item.quantity);
    return frame;
}

ItemInsertionFrame EncodeItemInsertion(std::uint32_t owner, const InventoryItem& item, std::uint8_t reason)
{
    ItemInsertionFrame frame;
    auto* output = WriteU16(frame.data(), static_cast<std::uint16_t>(frame.size()));
    *output++ = main_to_db::insertItem;
    output = WriteU32(output, item.id);
    output = WriteU16(output, item.index);
    // Family +70 callbacks resolve gear/ornament prefix pointers; the common
    // General and Money callbacks deliberately persist a literal zero instead.
    *output++ = item.weapon.present || item.armor.present || item.ornament
        ? static_cast<std::uint8_t>(item.prefix) : std::uint8_t{0};
    output = WriteU32(output, item.info);
    output = WriteU32(output, item.quantity);
    *output++ = item.weapon.present ? item.weapon.maximumEndurance :
        item.armor.present ? item.armor.maximumEndurance : std::uint8_t{0};
    // Actual Money +70 (42D9C0) writes Version0 even when its common
    // initializer has populated the live Version field for country2/pay.
    *output++ = item.currency ? std::uint8_t{0} : item.version;
    output = WriteU32(output, owner);
    *output = reason;
    return frame;
}

ItemQuantityUpdateFrame EncodeItemQuantityUpdate(std::uint32_t owner, const InventoryItem& item,
                                                std::int32_t change, std::uint8_t reason)
{
    ItemQuantityUpdateFrame frame;
    WriteItemQuantityChange(frame.data(), static_cast<std::uint16_t>(frame.size()), main_to_db::updateItemQuantity,
                            owner, item, static_cast<std::uint32_t>(change), reason);
    return frame;
}

ItemDeletionFrame EncodeItemDeletion(std::uint32_t owner, const InventoryItem& item, std::uint8_t reason,
                                    std::uint32_t detail)
{
    return EncodeItemDeletion(owner, item, reason, ItemDeletionMetadata{{detail, 0, 0}});
}

ItemDeletionFrame EncodeItemDeletion(std::uint32_t owner, const InventoryItem& item, std::uint8_t reason,
                                    const ItemDeletionMetadata& metadata)
{
    ItemDeletionFrame frame{};
    auto* output = WriteItemQuantityChange(frame.data(), static_cast<std::uint16_t>(frame.size()),
                                           main_to_db::deleteItem, owner, item, item.quantity, reason);
    for (const auto word : metadata.words) output = WriteU32(output, word);
    return frame;
}

ItemQuantityNoticeFrame EncodeItemQuantityNotice(std::uint32_t id, std::uint32_t quantity, std::uint8_t reason)
{
    ItemQuantityNoticeFrame packet;
    auto* cursor = WriteU16(packet.data(), static_cast<std::uint16_t>(packet.size()));
    *cursor++ = main_to_client::itemQuantity;
    cursor = WriteU32(cursor, id);
    cursor = WriteU32(cursor, quantity);
    *cursor = reason;
    return packet;
}

std::uint16_t EncodeStoredInventory(const StoredInventory& items, std::uint8_t* packet, std::size_t capacity)
{
    if (items.size() > maxInventoryItems) {
        return 0;
    }
    const auto size = inventoryPacketHeaderSize + items.size() * persistedInventoryRowSize;
    if (!packet || size > capacity) {
        return 0;
    }

    auto* output = WriteU16(packet, static_cast<std::uint16_t>(size));
    *output++ = main_to_client::storageInfo;
    *output++ = static_cast<std::uint8_t>(items.size());
    for (const auto& entry : items) {
        output = std::copy(entry.second.begin(), entry.second.end(), output);
    }
    return static_cast<std::uint16_t>(size);
}

StackConsumptionFrame EncodeStackConsumption(std::uint32_t ownerId, const InventoryItem& item, std::uint8_t reason)
{
    if (!item.stackable || reason == item_reason::sendMailItem) {
        return {};
    }
    return EncodeQuantityReduction(ownerId, item, 1, reason, std::uint32_t{item.version} << 8);
}

StackConsumptionFrame EncodeStorageFee(std::uint32_t ownerId, const InventoryItem& currency, std::uint32_t amount)
{
    return currency.currency ? EncodeQuantityReduction(ownerId, currency, amount, item_reason::storageTransfer, 0)
                             : StackConsumptionFrame{};
}

StackConsumptionFrame EncodeMailPostage(std::uint32_t ownerId, const InventoryItem& currency, std::uint32_t amount)
{
    return currency.currency ? EncodeQuantityReduction(ownerId, currency, amount, item_reason::mailPostage, 0)
                             : StackConsumptionFrame{};
}

StackConsumptionFrame EncodeMailboxClaimPayment(std::uint32_t ownerId, const InventoryItem& currency,
                                               std::uint32_t amount)
{
    if (!ownerId || !currency.id || !currency.currency || !amount || amount > currency.quantity ||
        currency.quantity > maxQuantity) {
        return {};
    }
    if (currency.quantity > amount) {
        return EncodeQuantityReduction(ownerId, currency, amount, item_reason::claimMail, 0);
    }

    auto detached = currency;
    detached.quantity = 0;
    const auto transfer = EncodeItemOwnerChange(ownerId, 0, detached, item_reason::claimMail);
    StackConsumptionFrame frame{};
    std::copy(transfer.begin(), transfer.end(), frame.bytes.begin());
    frame.size = static_cast<std::uint16_t>(transfer.size());
    return frame;
}

} // namespace protocol
} // namespace mainsvrt
