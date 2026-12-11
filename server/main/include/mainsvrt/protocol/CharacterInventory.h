#pragma once

#include "mainsvrt/protocol/ArmorItem.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <vector>

namespace mainsvrt {

class CItemDefinitions;

namespace protocol {

namespace main_to_client {
namespace equipment_message {
constexpr std::uint8_t slotOccupied = 10;
constexpr std::uint8_t requirementsNotMet = 12;
constexpr std::uint8_t listedForSale = 52;
}
}
namespace main_to_db {
enum class CocoonProgressMode : std::uint8_t { ExperienceOnly, GradeChanged };
}

namespace item_info {
constexpr std::uint32_t equipped = 0x01;
constexpr std::uint32_t stored = 0x10;
constexpr std::uint32_t cocoon = 0x20;
constexpr std::uint32_t stackMergeMask = 0x88;
constexpr std::uint32_t wearBonuses = 0x7ff00;
}

namespace item_reason {
constexpr std::uint8_t useItem = 9;
constexpr std::uint8_t usePaidItem = 43;
constexpr std::uint8_t saveDestination = 9;
constexpr std::uint8_t pickUpGroundItem = 12;
constexpr std::uint8_t storageTransfer = 15;
constexpr std::uint8_t buyPaidDeathBuff = 39;
constexpr std::uint8_t mailPostage = 49;
constexpr std::uint8_t sendMailItem = 50;
constexpr std::uint8_t claimMail = 51;
}

struct WeaponItemDetails {
    bool present = false;
    std::uint8_t maximumEndurance = 0;
    std::uint8_t currentEndurance = 0;
    std::uint8_t extraAttack = 0;
    std::uint8_t extraMagic = 0;
    std::uint8_t extraDefense = 0;
    std::uint8_t extraHit = 0;
    std::uint8_t extraDodge = 0;
    // Original+78 is a signed DWORD; serializers publish only its low byte.
    std::int32_t protection = 0;
    std::uint8_t upgradeLevel = 0;
    std::uint8_t upgradeRate = 0;
};

struct CocoonItemDetails {
    bool present = false;
    std::uint8_t grade = 0;
    std::uint32_t experience = 0;
    std::uint32_t recoveryVisits = 0;
    std::uint8_t species = 0; // Definition metadata. It is absent from the persisted item row.
};

struct InventoryItem {
    std::uint32_t id;
    std::uint16_t index;
    // The original runtime retains the full registered prefix ID through its
    // pointer. Persisted and client rows serialize only its low byte.
    std::int32_t prefix;
    std::uint32_t info;
    std::uint32_t quantity;
    std::uint8_t version;
    bool stackable;
    bool currency = false;
    bool awaitingClaimReadback = false;
    WeaponItemDetails weapon{};
    // Runtime object identity survives an owned-item ground transfer; it is not a persistent IID.
    std::uint32_t sceneId = 0;
    ArmorItemDetails armor{};
    // Class2 uses the common client row; its persisted gear extension is ignored.
    bool ornament = false;
    //The Original retains a prefix pointer. A registered ID0 is distinct from
    //a null pointer even though both client/database projections contain0.
    bool prefixResolved = false;
    // Original object+14bit0, separate from Item.Info. Direct recipe destruction
    // retains the inventory map reference; this is never a persisted SQL field.
    bool invalidated = false;
    CocoonItemDetails cocoon{};
    bool carriedOnly = false;
    bool questCommon = false; // Original vtable +C4 and capacity counter.

    bool SupportsGenericItemOperations() const noexcept { return !carriedOnly && !cocoon.present; }
    // Class4 virtual +8C refuses mailbox transfer even though it stacks normally.
    bool SupportsMailboxAttachment() const noexcept { return !questCommon && SupportsGenericItemOperations(); }
};

constexpr std::size_t inventoryPacketHeaderSize = 4;
constexpr std::size_t generalInventoryRowSize = 15;
constexpr std::size_t weaponInventoryRowSize = 26;
constexpr std::size_t armorInventoryRowSize = 26;
constexpr std::size_t ornamentInventoryRowSize = 15;
constexpr std::size_t cocoonInventoryRowSize = 26;
constexpr std::size_t maxInventoryItems = 255;
constexpr std::size_t maxCharacterInventoryItems = 60;
constexpr std::size_t maxInventoryPacketSize = inventoryPacketHeaderSize + maxInventoryItems * weaponInventoryRowSize;

using PersistedItemRow = std::array<std::uint8_t, 26>;
using StoredInventory = std::map<std::int32_t, PersistedItemRow>;
using GeneralItemAdditionFrame = std::array<std::uint8_t, 3 + generalInventoryRowSize>;
using ItemOwnerChangeFrame = std::array<std::uint8_t, 22>;
using CocoonProgressFrame = std::array<std::uint8_t, 17>;
using ItemInsertionFrame = std::array<std::uint8_t, 25>;
using ItemQuantityNoticeFrame = std::array<std::uint8_t, 12>;
using ItemQuantityUpdateFrame = std::array<std::uint8_t, 18>;
using ItemDeletionFrame = std::array<std::uint8_t, 30>;
struct ItemDeletionMetadata { std::array<std::uint32_t, 3> words{}; };
constexpr std::size_t maxStoragePacketSize = inventoryPacketHeaderSize + maxInventoryItems * PersistedItemRow{}.size();

bool DecodeCharacterInventory(const std::uint8_t*& cursor, const std::uint8_t* end, const CItemDefinitions& definitions,
                            int country, std::vector<InventoryItem>& result, std::uint32_t* currencyItemId = nullptr,
                            std::vector<std::uint8_t>* armorCorrections = nullptr,
                            std::vector<std::uint32_t>* loadedOptionInfos = nullptr);
bool DecodeStoredInventory(const std::uint8_t*& cursor, const std::uint8_t* end, StoredInventory& result);
bool DecodeStoredGeneralItem(const PersistedItemRow& row, const CItemDefinitions& definitions, int country,
                             InventoryItem& item);
bool DecodeClaimedGeneralItem(const PersistedItemRow& row, const CItemDefinitions& definitions, int country,
                              InventoryItem& item);
bool DecodeClaimedCurrencyItem(const PersistedItemRow& row, const CItemDefinitions& definitions, int country,
                               InventoryItem& item);
bool MakeGeneratedGeneralStack(std::uint16_t index, std::uint32_t quantity, const CItemDefinitions& definitions,
                               int country, InventoryItem& item);
bool CanMergeGeneralStacks(const InventoryItem& target, const InventoryItem& source, int country);
bool CanMergeCurrencyStacks(const InventoryItem& target, const InventoryItem& source);
std::vector<InventoryItem>::iterator FindInventoryPosition(std::vector<InventoryItem>& inventory, std::uint32_t id);
std::vector<InventoryItem>::const_iterator FindInventoryPosition(const std::vector<InventoryItem>& inventory, std::uint32_t id);
std::vector<InventoryItem>::iterator FindFundedWallet(std::vector<InventoryItem>& inventory, std::uint32_t walletId,
                                                     std::uint32_t amount);
bool StorageRowMatchesStack(const PersistedItemRow& row, const InventoryItem& item, int country);
std::uint32_t ReadStoredItemInfo(const PersistedItemRow& row);
std::uint32_t ReadStoredItemQuantity(const PersistedItemRow& row);
void WriteStoredItemQuantity(PersistedItemRow& row, std::uint32_t quantity);
PersistedItemRow MakeDepositedGeneralItemRow(const InventoryItem& item);
std::uint16_t EncodeCharacterInventory(const std::vector<InventoryItem>& items, std::uint8_t* packet, std::size_t capacity);
std::size_t ClientInventoryRowSize(const InventoryItem& item) noexcept;
std::size_t EncodeClientInventoryRow(const InventoryItem& item, std::uint8_t* row, std::size_t capacity,
                                      std::uint32_t quantity = 0);
std::vector<std::uint8_t> EncodeClientItemInsertion(const InventoryItem& item);
std::uint16_t EncodeStoredInventory(const StoredInventory& items, std::uint8_t* packet, std::size_t capacity);
std::array<std::uint8_t, 13> EncodeEquipmentChange(std::uint32_t worldId, std::uint32_t itemId,
                                                   std::uint16_t index, bool putOn);
std::array<std::uint8_t, 7> EncodeEquipmentWrite(std::uint32_t itemId, bool putOn);
CocoonProgressFrame EncodeCocoonProgress(std::uint32_t characterId, const InventoryItem& item,
    main_to_db::CocoonProgressMode mode = main_to_db::CocoonProgressMode::ExperienceOnly);
std::array<std::uint8_t, 3 + cocoonInventoryRowSize> EncodeCocoonGrowth(const InventoryItem& item);
GeneralItemAdditionFrame EncodeGeneralItemAddition(const InventoryItem& item);
GeneralItemAdditionFrame EncodeGeneralItemInsertion(const InventoryItem& item);
ItemOwnerChangeFrame EncodeItemOwnerChange(std::uint32_t oldOwner, std::uint32_t newOwner,
                                           const InventoryItem& item, std::uint8_t reason);
ItemInsertionFrame EncodeItemInsertion(std::uint32_t owner, const InventoryItem& item, std::uint8_t reason);
ItemQuantityUpdateFrame EncodeItemQuantityUpdate(std::uint32_t owner, const InventoryItem& item,
                                                std::int32_t change, std::uint8_t reason);
ItemDeletionFrame EncodeItemDeletion(std::uint32_t owner, const InventoryItem& item, std::uint8_t reason,
                                    std::uint32_t detail);
ItemDeletionFrame EncodeItemDeletion(std::uint32_t owner, const InventoryItem& item, std::uint8_t reason,
                                    const ItemDeletionMetadata& metadata);
ItemQuantityNoticeFrame EncodeItemQuantityNotice(std::uint32_t id, std::uint32_t quantity, std::uint8_t reason);

struct StackConsumptionFrame {
    ItemDeletionFrame bytes;
    std::uint16_t size;
};

StackConsumptionFrame EncodeStackConsumption(std::uint32_t ownerId, const InventoryItem& item, std::uint8_t reason);
StackConsumptionFrame EncodeStorageFee(std::uint32_t ownerId, const InventoryItem& currency, std::uint32_t amount);
StackConsumptionFrame EncodeMailPostage(std::uint32_t ownerId, const InventoryItem& currency, std::uint32_t amount);
StackConsumptionFrame EncodeMailboxClaimPayment(std::uint32_t ownerId, const InventoryItem& currency,
                                               std::uint32_t amount);

} // namespace protocol
} // namespace mainsvrt
