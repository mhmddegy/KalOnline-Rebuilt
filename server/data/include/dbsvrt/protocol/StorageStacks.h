#pragma once

#include "dbsvrt/protocol/Packet.h"

namespace dbsvrt { namespace protocol {

constexpr u8 storageItemReason = 15;
constexpr i32 storageItemFlag = 0x10;
constexpr i32 storageMergeFlags = 0x88;

enum class StorageStackWrite {
    None,
    CreditStorage,
    DecreaseStorage,
    EraseStorage,
    CreditInventory,
    DecreaseInventory,
    EraseInventory,
    InsertStorage,
    InsertInventory
};

struct StorageStackFrame {
    StorageStackWrite write = StorageStackWrite::None;
    i32 itemId = 0;
    i32 ownerId = 0;
    i32 accountId = 0;
    i32 amount = 0;
    u16 index = 0;
    u8 version = 0;
    i32 info = 0;
};

struct StorageStackTransfer {
    StorageStackFrame first;
    StorageStackFrame second;

    bool IsDeposit() const;
    i32 PlayerId() const;
    const StorageStackFrame& Source() const;
    const StorageStackFrame& Destination() const;
};

StorageStackFrame ReadStorageStackFrame(const DBPACKET& packet);
bool StartsStorageStackTransfer(const StorageStackFrame& frame);
bool ReadStorageStackTransfer(const StorageStackFrame& first, const DBPACKET& second, StorageStackTransfer& transfer);

} } // namespace dbsvrt::protocol
