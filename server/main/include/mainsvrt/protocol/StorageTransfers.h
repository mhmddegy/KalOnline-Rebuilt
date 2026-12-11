#pragma once

#include "mainsvrt/protocol/CharacterInventory.h"

#include <array>
#include <cstddef>
#include <cstdint>

namespace mainsvrt {
namespace protocol {

namespace storage_transfer {
constexpr std::uint32_t ownedEntryFee = 60;
constexpr std::size_t storedCapacity = 100;
}

// Materializes only classes whose factory and storage virtuals are recovered.
// Unsupported raw rows remain in the account storage map.
bool DecodeStoredTransferItem(const PersistedItemRow& row, const CItemDefinitions& definitions, int country,
                              InventoryItem& item);
PersistedItemRow MakeDepositedStorageRow(const InventoryItem& item);
std::vector<std::uint8_t> EncodeStorageItemAddition(const InventoryItem& item);

struct StorageTransferHeader {
    std::uint32_t actorId;
    std::uint8_t count;
};

struct StorageTransferItem {
    std::uint32_t id;
    std::int32_t quantity;
};

constexpr std::size_t storageTransferHeaderSize = 5;
constexpr std::size_t storageTransferRowSize = 8;

bool DecodeStorageTransferHeader(std::uint8_t row, const std::uint8_t* data, std::size_t size,
                                 StorageTransferHeader& header);
StorageTransferItem DecodeStorageTransferItem(std::uint8_t row, const std::uint8_t* data);

using StorageDepositFrame = std::array<std::uint8_t, 20>;
using StorageWithdrawalFrame = std::array<std::uint8_t, 16>;
using StorageInventoryQuantityFrame = std::array<std::uint8_t, 11>;

namespace main_to_db {
enum class StorageDepositMode : std::uint8_t { Transfer = 0, Credit = 1 };
enum class StorageWithdrawalMode : std::uint8_t { Transfer = 0, Decrement = 1, Erase = 2 };
}

StorageDepositFrame EncodeStorageDeposit(std::uint32_t itemId, std::uint32_t characterId, std::uint32_t accountId,
                                        std::int32_t quantity,
                                        main_to_db::StorageDepositMode mode = main_to_db::StorageDepositMode::Transfer);
StorageWithdrawalFrame EncodeStorageWithdrawal(std::uint32_t itemId, std::uint32_t characterId, std::int32_t quantity,
                                              main_to_db::StorageWithdrawalMode mode = main_to_db::StorageWithdrawalMode::Transfer);
StorageInventoryQuantityFrame EncodeStorageInventoryQuantity(std::uint32_t itemId, std::uint32_t quantity);

struct StorageStackFrames {
    std::array<std::uint8_t, ItemInsertionFrame{}.size() + ItemDeletionFrame{}.size()> bytes;
    std::uint16_t size;
};

StorageStackFrames EncodeStorageStackDeposit(std::uint32_t characterId, std::uint32_t accountId,
                                             const InventoryItem& source, std::uint32_t destinationId,
                                             std::uint32_t amount, bool merges);
StorageStackFrames EncodeStorageStackWithdrawal(std::uint32_t characterId, const InventoryItem& source,
                                                std::uint32_t destinationId, std::uint32_t amount, bool merges);

} // namespace protocol
} // namespace mainsvrt
