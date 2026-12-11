#include "mainsvrt/protocol/StorageTransfers.h"

#include "mainsvrt/net/ClientHandshake.h"
#include "mainsvrt/protocol/CharacterInventory.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PacketOpcodes.h"

#include <algorithm>
#include <limits>

namespace mainsvrt {
namespace protocol {
namespace {

bool ValidStackTransfer(const InventoryItem& source, std::uint32_t destinationId, std::uint32_t amount, bool merges)
{
    constexpr auto maxQuantity = static_cast<std::uint32_t>((std::numeric_limits<std::int32_t>::max)());
    return source.id && destinationId && source.id != destinationId && source.stackable && amount &&
        source.quantity <= maxQuantity && amount <= source.quantity && (merges || amount < source.quantity);
}

} // namespace

bool DecodeStorageTransferHeader(std::uint8_t row, const std::uint8_t* data, std::size_t size,
                                 StorageTransferHeader& header)
{
    if (size < storageTransferHeaderSize) {
        return false;
    }
    header = {CClientHandshake::DecodeDword(row, data), CClientHandshake::DecodeByte(row, data[4])};
    return true;
}

StorageTransferItem DecodeStorageTransferItem(std::uint8_t row, const std::uint8_t* data)
{
    return {CClientHandshake::DecodeDword(row, data),
            static_cast<std::int32_t>(CClientHandshake::DecodeDword(row, data + sizeof(std::uint32_t)))};
}
StorageDepositFrame EncodeStorageDeposit(std::uint32_t itemId, std::uint32_t characterId, std::uint32_t accountId,
                                        std::int32_t quantity, main_to_db::StorageDepositMode mode)
{
    StorageDepositFrame frame;
    auto* output = WriteU16(frame.data(), static_cast<std::uint16_t>(frame.size()));
    *output++ = main_to_db::depositStorageItem;
    output = WriteU32(output, itemId);
    output = WriteU32(output, characterId);
    output = WriteU32(output, accountId);
    *output++ = static_cast<std::uint8_t>(mode);
    WriteU32(output, static_cast<std::uint32_t>(quantity));
    return frame;
}

StorageWithdrawalFrame EncodeStorageWithdrawal(std::uint32_t itemId, std::uint32_t characterId, std::int32_t quantity,
                                              main_to_db::StorageWithdrawalMode mode)
{
    StorageWithdrawalFrame frame;
    auto* output = WriteU16(frame.data(), static_cast<std::uint16_t>(frame.size()));
    *output++ = main_to_db::withdrawStorageItem;
    output = WriteU32(output, itemId);
    output = WriteU32(output, characterId);
    *output++ = static_cast<std::uint8_t>(mode);
    WriteU32(output, static_cast<std::uint32_t>(quantity));
    return frame;
}

StorageInventoryQuantityFrame EncodeStorageInventoryQuantity(std::uint32_t itemId, std::uint32_t quantity)
{
    StorageInventoryQuantityFrame frame{11, 0, main_to_client::storageInventoryQuantity};
    WriteU32(WriteU32(frame.data() + 3, itemId), quantity);
    return frame;
}

StorageStackFrames EncodeStorageStackDeposit(std::uint32_t characterId, std::uint32_t accountId,
                                             const InventoryItem& source, std::uint32_t destinationId,
                                             std::uint32_t amount, bool merges)
{
    if (!characterId || !accountId || !ValidStackTransfer(source, destinationId, amount, merges)) {
        return {};
    }
    StorageStackFrames frames;
    auto* output = frames.bytes.data();
    if (merges) {
        const auto credit = EncodeStorageDeposit(destinationId, characterId, accountId, static_cast<std::int32_t>(amount),
                                                  main_to_db::StorageDepositMode::Credit);
        output = std::copy(credit.begin(), credit.end(), output);
    } else {
        auto stored = source;
        stored.id = destinationId;
        stored.quantity = amount;
        if (source.currency) stored.version = 0;
        stored.info = (stored.info & item_info::stackMergeMask) | item_info::stored;
        const auto create = EncodeItemInsertion(accountId, stored, item_reason::storageTransfer);
        output = std::copy(create.begin(), create.end(), output);
    }
    if (amount == source.quantity) {
        const auto remove = EncodeItemDeletion(characterId, source, item_reason::storageTransfer,
                                               source.currency ? 0 : std::uint32_t{source.version} << 8);
        output = std::copy(remove.begin(), remove.end(), output);
    } else {
        const auto debit = EncodeItemQuantityUpdate(characterId, source, -static_cast<std::int32_t>(amount),
                                                     item_reason::storageTransfer);
        output = std::copy(debit.begin(), debit.end(), output);
    }
    frames.size = static_cast<std::uint16_t>(output - frames.bytes.data());
    return frames;
}

StorageStackFrames EncodeStorageStackWithdrawal(std::uint32_t characterId, const InventoryItem& source,
                                                std::uint32_t destinationId, std::uint32_t amount, bool merges)
{
    if (!characterId || !ValidStackTransfer(source, destinationId, amount, merges)) {
        return {};
    }
    StorageStackFrames frames;
    auto* output = frames.bytes.data();
    auto destination = source;
    destination.id = destinationId;
    destination.quantity = amount;
    if (source.currency && !merges) destination.version = 0;
    destination.info &= item_info::stackMergeMask;
    if (merges) {
        const auto credit = EncodeItemQuantityUpdate(characterId, destination, static_cast<std::int32_t>(amount),
                                                      item_reason::storageTransfer);
        output = std::copy(credit.begin(), credit.end(), output);
    }
    const auto mode = amount == source.quantity ? main_to_db::StorageWithdrawalMode::Erase
                                                : main_to_db::StorageWithdrawalMode::Decrement;
    const auto debit = EncodeStorageWithdrawal(source.id, characterId, static_cast<std::int32_t>(amount), mode);
    output = std::copy(debit.begin(), debit.end(), output);
    if (!merges) {
        const auto create = EncodeItemInsertion(characterId, destination, item_reason::storageTransfer);
        output = std::copy(create.begin(), create.end(), output);
    }
    frames.size = static_cast<std::uint16_t>(output - frames.bytes.data());
    return frames;
}

} // namespace protocol
} // namespace mainsvrt
