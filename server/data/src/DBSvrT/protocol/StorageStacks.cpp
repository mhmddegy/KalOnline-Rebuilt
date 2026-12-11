#include "dbsvrt/protocol/StorageStacks.h"

#include <limits>

namespace dbsvrt { namespace protocol {

namespace {

using Write = StorageStackWrite;

bool Valid(const StorageStackFrame& frame)
{
    return frame.write != Write::None && frame.itemId && frame.ownerId > 0 && frame.amount > 0;
}

} // namespace

bool StorageStackTransfer::IsDeposit() const
{
    return first.write == Write::CreditStorage || first.write == Write::InsertStorage;
}

i32 StorageStackTransfer::PlayerId() const
{
    return IsDeposit() ? second.ownerId : first.ownerId;
}

const StorageStackFrame& StorageStackTransfer::Source() const
{
    return first.write == Write::DecreaseStorage ? first : second;
}

const StorageStackFrame& StorageStackTransfer::Destination() const
{
    return first.write == Write::DecreaseStorage ? second : first;
}

StorageStackFrame ReadStorageStackFrame(const DBPACKET& packet)
{
    StorageStackFrame frame;
    const auto* payload = reinterpret_cast<const u8*>(&packet) + sizeof(DBPACKET);
    const auto size = packet.size - sizeof(DBPACKET);
    const u8* end = nullptr;
    u8 mode = 0;
    u8 reason = 0;

    switch (static_cast<DbOpcode>(packet.opcode)) {
    case DbOpcode::PutInStorage:
        end = ReadPacket(payload, size, "dddbd", &frame.itemId, &frame.ownerId, &frame.accountId, &mode, &frame.amount);
        if (mode == 1 && frame.accountId > 0) frame.write = Write::CreditStorage;
        break;
    case DbOpcode::PutOutStorage:
        end = ReadPacket(payload, size, "ddbd", &frame.itemId, &frame.ownerId, &mode, &frame.amount);
        if (mode == 1) frame.write = Write::DecreaseStorage;
        if (mode == 2) frame.write = Write::EraseStorage;
        break;
    case DbOpcode::UpdateItemNum:
        end = ReadPacket(payload, size, "ddwdb", &frame.itemId, &frame.ownerId, &frame.index, &frame.amount, &reason);
        if (reason == storageItemReason && frame.index) {
            if (frame.amount > 0) frame.write = Write::CreditInventory;
            if (frame.amount < 0 && frame.amount != (std::numeric_limits<i32>::min)()) {
                frame.write = Write::DecreaseInventory;
                frame.amount = -frame.amount;
            }
        }
        break;
    case DbOpcode::DeleteItem: {
        i32 versionedInfo = 0;
        i32 reserved = 0;
        i32 targetId = 0;
        end = ReadPacket(payload, size, "ddwdbddd", &frame.itemId, &frame.ownerId, &frame.index, &frame.amount,
            &reason, &versionedInfo, &reserved, &targetId);
        if (reason == storageItemReason && frame.index && (versionedInfo & ~0xff00) == 0 && !reserved && !targetId) {
            frame.write = Write::EraseInventory;
            frame.version = static_cast<u8>(versionedInfo >> 8);
        }
        break;
    }
    case DbOpcode::InsertItem: {
        u8 prefix = 0;
        u8 maxEnd = 0;
        end = ReadPacket(payload, size, "dwbddbbdb", &frame.itemId, &frame.index, &prefix, &frame.info,
            &frame.amount, &maxEnd, &frame.version, &frame.ownerId, &reason);
        if (reason == storageItemReason && frame.index && !prefix && !maxEnd &&
            (frame.info & ~(storageMergeFlags | storageItemFlag)) == 0) {
            frame.write = (frame.info & storageItemFlag) ? Write::InsertStorage : Write::InsertInventory;
        }
        break;
    }
    default:
        break;
    }
    return end == payload + size && Valid(frame) ? frame : StorageStackFrame{};
}

bool StartsStorageStackTransfer(const StorageStackFrame& frame)
{
    return frame.write == Write::CreditStorage || frame.write == Write::InsertStorage ||
           frame.write == Write::CreditInventory || frame.write == Write::DecreaseStorage;
}

bool ReadStorageStackTransfer(const StorageStackFrame& first, const DBPACKET& packet, StorageStackTransfer& transfer)
{
    const auto second = ReadStorageStackFrame(packet);
    if (!Valid(second) || first.itemId == second.itemId || first.amount != second.amount) return false;

    switch (first.write) {
    case Write::CreditStorage:
        if (first.ownerId != second.ownerId ||
            (second.write != Write::DecreaseInventory && second.write != Write::EraseInventory)) return false;
        break;
    case Write::InsertStorage:
        if (second.write != Write::DecreaseInventory || first.index != second.index) return false;
        break;
    case Write::CreditInventory:
        if (first.ownerId != second.ownerId ||
            (second.write != Write::DecreaseStorage && second.write != Write::EraseStorage)) return false;
        break;
    case Write::DecreaseStorage:
        if (second.write != Write::InsertInventory || first.ownerId != second.ownerId) return false;
        break;
    default:
        return false;
    }
    transfer = {first, second};
    return true;
}

} } // namespace dbsvrt::protocol
