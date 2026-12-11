#include "dbsvrt/services/ItemService.h"

namespace dbsvrt { namespace services {

namespace {

using StackWrite = protocol::StorageStackWrite;

struct StorageSourceRow {
    int index;
    int info;
    int number;
    int version;
};

// Main Money42E080 emits zero deletion audit metadata even for a rich
// source version; Money42E2E0 deliberately inserts a neutral version0 row.
// A nonzero General companion still has to echo its persisted source version.
bool CompatibleStorageCompanionVersion(u8 wireVersion, int persistedVersion)
{
    return wireVersion == 0 || wireVersion == persistedVersion;
}

bool ChangeStorageSource(database::CDB& db, const protocol::StorageStackFrame& source,
                         int ownerId, const StorageSourceRow& row)
{
    if (source.write == StackWrite::EraseStorage || source.write == StackWrite::EraseInventory) {
        return db.ExecuteNoData("DELETE FROM Item WHERE [IID] = %d AND [PID] = %d AND [Num] = %d",
            source.itemId, ownerId, row.number);
    }
    return db.ExecuteNoData("UPDATE Item SET [Num] = [Num] - %d WHERE [IID] = %d AND [PID] = %d AND [Num] = %d",
        source.amount, source.itemId, ownerId, row.number);
}

bool ChangeStorageDestination(database::CDB& db, const protocol::StorageStackFrame& destination,
                              int ownerId, int storageFlag, const StorageSourceRow& row, bool compareVersion)
{
    const int mergeInfo = row.info & protocol::storageMergeFlags;
    if (destination.write == StackWrite::InsertInventory || destination.write == StackWrite::InsertStorage) {
        if (!CompatibleStorageCompanionVersion(destination.version, row.version) ||
            destination.info != (mergeInfo | storageFlag)) return false;
        return db.ExecuteNoData(
            "INSERT INTO Item ([PID], [IID], [Index], [Prefix], [Info], [Num], [MaxEnd], [CurEnd], [SetGem]) "
            "VALUES (%d, %d, %d, 0, %d, %d, 0, 0, %d)",
            ownerId, destination.itemId, row.index, destination.info, destination.amount, destination.version);
    }

    const int wireIndex = static_cast<u16>(row.index);
    const int signedIndex = wireIndex > 32767 ? wireIndex - 65536 : wireIndex;
    if (destination.write == StackWrite::CreditInventory) {
        // DB8+DB12 carries no Info/version hint. Main Money merges across both
        // fields even in country2; do not derive General-only gates from SQL.
        return db.ExecuteNoData(
            "UPDATE Item SET [Num] = [Num] + %d WHERE [IID] = %d AND [PID] = %d AND [Index] IN (%d, %d) "
            "AND ([Info] & %d) = %d AND [Num] > 0 AND [Num] <= 2147483647 - %d",
            destination.amount, destination.itemId, ownerId, wireIndex, signedIndex,
            protocol::storageItemFlag | 1, storageFlag, destination.amount);
    }
    return db.ExecuteNoData(
        "UPDATE Item SET [Num] = [Num] + %d WHERE [IID] = %d AND [PID] = %d AND [Index] IN (%d, %d) "
        "AND ([Info] & %d) = %d AND ([Info] & %d) = %d AND (%d = 0 OR [SetGem] = %d) "
        "AND [Num] > 0 AND [Num] <= 2147483647 - %d",
        destination.amount, destination.itemId, ownerId, wireIndex, signedIndex,
        protocol::storageItemFlag | 1, storageFlag, protocol::storageMergeFlags, mergeInfo,
        static_cast<int>(compareVersion), row.version, destination.amount);
}

} // namespace

ItemService::ItemService(database::CDB& db)
    : db_(db)
{
}

bool ItemService::PutOnItem(int itemId)
{
    return db_.Execute("UPDATE Item SET [Info] = [Info] | %d WHERE [IID] = %d", 1, itemId);
}

bool ItemService::PutOffItem(int itemId)
{
    return db_.Execute("UPDATE Item SET [Info] = [Info] & %d WHERE [IID] = %d", -2, itemId);
}

bool ItemService::DeleteItem(int itemId)
{
    database::CDB itemDb;
    return itemDb.ExecuteNoData("DELETE FROM Item WHERE [IID] = %d", itemId);
}

bool ItemService::InsertItem(int playerId, int itemId, int index, int prefix, int info, int number, int maxEnd, int setGem)
{
    return db_.Execute(
        "INSERT INTO Item ( [PID], [IID], [Index], [Prefix], [Info], [Num], [MaxEnd], [CurEnd], [SetGem]) VALUES ( %d, %d, %d, %d, %d, %d, %d, %d, %d)",
        playerId,
        itemId,
        index,
        prefix,
        info,
        number,
        maxEnd,
        maxEnd,
        setGem);
}

bool ItemService::UpdateItemPID(int itemId, int oldPlayerId, int newPlayerId, int logType)
{
    (void)oldPlayerId;
    if (logType == 10) {
        if (newPlayerId) {
            return db_.Execute("UPDATE Item SET [PID] = %d, [Info] = [Info] & %d WHERE [IID] = %d", newPlayerId, -5, itemId);
        }
        return db_.Execute("UPDATE Item SET [PID] = %d, [Info] = [Info] | %d WHERE [IID] = %d", 0, 4, itemId);
    }

    return db_.Execute("UPDATE Item SET [PID] = %d WHERE [IID] = %d", newPlayerId, itemId);
}

bool ItemService::UpdateItemNum(int itemId, int number)
{
    database::CDB itemDb;
    return itemDb.Execute("UPDATE Item SET [Num] = [Num] + %d WHERE [IID] = %d", number, itemId);
}

bool ItemService::PutInStorage(int itemId, int accountId, int updateType, int number)
{
    database::CDB storageDb;
    if (updateType == 0) {
        return storageDb.Execute(
            "UPDATE Item SET [PID] = %d, [Info] = ( [Info] & %d) | %d WHERE [IID] = %d",
            accountId,
            2097128,
            16,
            itemId);
    }
    if (updateType == 1) {
        return storageDb.Execute("UPDATE Item SET [Num] = [Num] + %d WHERE [IID] = %d", number, itemId);
    }
    return true;
}

bool ItemService::PutOutStorage(int itemId, int playerId, int updateType, int number)
{
    database::CDB storageDb;
    if (updateType == 0) {
        return storageDb.Execute("UPDATE Item SET [PID] = %d, [Info] = [Info] & %d WHERE [IID] = %d", playerId, -17, itemId);
    }
    if (updateType == 1) {
        return storageDb.Execute("UPDATE Item SET [Num] = [Num] - %d WHERE [IID] = %d", number, itemId);
    }
    if (updateType == 2) {
        return storageDb.Execute("DELETE FROM Item WHERE [IID] = %d", itemId);
    }
    return true;
}

bool ItemService::TransferStorageStack(const protocol::StorageStackTransfer& transfer, bool compareVersion)
{
    database::CDB db;
    const int playerId = transfer.PlayerId();
    if (!db.BeginTransaction() ||
        !db.Execute("SELECT [UID] FROM Player WITH (HOLDLOCK) WHERE [PID] = %d", playerId) || !db.Fetch()) {
        return false;
    }
    const int accountId = db.GetInteger(1);
    const bool deposit = transfer.IsDeposit();
    const auto& source = transfer.Source();
    const auto& destination = transfer.Destination();
    if (accountId <= 0 ||
        (destination.write == StackWrite::CreditStorage && destination.accountId != accountId) ||
        (destination.write == StackWrite::InsertStorage && destination.ownerId != accountId)) return false;

    const int sourceOwner = deposit ? playerId : accountId;
    const int sourceFlag = deposit ? 0 : protocol::storageItemFlag;
    if (!db.Execute(
            "SELECT [Index], [Info], [Num], [SetGem] FROM Item WITH (UPDLOCK, HOLDLOCK) "
            "WHERE [IID] = %d AND [PID] = %d AND ([Info] & %d) = %d",
            source.itemId, sourceOwner, protocol::storageItemFlag | 1, sourceFlag) || !db.Fetch()) {
        return false;
    }
    const StorageSourceRow row = {db.GetInteger(1), db.GetInteger(2), db.GetInteger(3), db.GetInteger(4)};
    const auto index = static_cast<u16>(row.index);
    const bool erases = source.write == StackWrite::EraseStorage || source.write == StackWrite::EraseInventory;
    if (row.index < -32768 || row.index > 65535 || !index || (source.index && source.index != index) ||
        (destination.index && destination.index != index) ||
        (erases ? row.number != source.amount : row.number <= source.amount) ||
        (source.write == StackWrite::EraseInventory &&
            !CompatibleStorageCompanionVersion(source.version, row.version))) return false;

    const int destinationOwner = deposit ? accountId : playerId;
    const int destinationFlag = deposit ? protocol::storageItemFlag : 0;
    const auto debit = [&] { return ChangeStorageSource(db, source, sourceOwner, row); };
    const auto credit = [&] {
        return ChangeStorageDestination(db, destination, destinationOwner, destinationFlag, row, compareVersion);
    };
    const bool changed = transfer.first.write == StackWrite::DecreaseStorage ? debit() && credit() : credit() && debit();
    return changed && db.CommitTransaction();
}

bool ItemService::UpdateItemCurEnd(int itemId, int curEnd)
{
    return db_.Execute("UPDATE Item SET [CurEnd] = %d WHERE [IID] = %d", curEnd, itemId);
}

bool ItemService::UpdateItemPrefix(int itemId, int newPrefix)
{
    return db_.Execute("UPDATE Item SET [Prefix] = %d WHERE [IID] = %d", newPrefix, itemId);
}

bool ItemService::UpdateTransformItem(int itemId, int exp, int level, int levelUp)
{
    if (levelUp) {
        return db_.Execute("UPDATE Item SET [Num] = %d, [MaxEnd] = %d WHERE [IID] = %d", exp, level, itemId);
    }
    return db_.Execute("UPDATE Item SET [Num] = %d WHERE [IID] = %d", exp, itemId);
}

bool ItemService::UpdateItemXValue(int itemId, int propertyType, int xValue)
{
    switch (propertyType) {
    case 9:
        return db_.Execute("UPDATE Item SET [XHit] = %d WHERE [IID] = %d", xValue, itemId);
    case 10:
        return db_.Execute("UPDATE Item SET [XDodge] = %d WHERE [IID] = %d", xValue, itemId);
    case 15:
        return db_.Execute("UPDATE Item SET [XDefense] = %d WHERE [IID] = %d", xValue, itemId);
    case 27:
        return db_.Execute("UPDATE Item SET [XAttack] = %d WHERE [IID] = %d", xValue, itemId);
    case 28:
        return db_.Execute("UPDATE Item SET [XMagic] = %d WHERE [IID] = %d", xValue, itemId);
    default:
        return false;
    }
}

bool ItemService::UpdateItemUpgrade(int itemId, int valueType, int value)
{
    if (valueType == 1) {
        return db_.Execute("UPDATE Item SET [UpgrRate] = %d WHERE [IID] = %d", value, itemId);
    }
    if (valueType == 2) {
        return db_.Execute("UPDATE Item SET [UpgrLevel] = %d, [UpgrRate] = 0 WHERE [IID] = %d", value, itemId);
    }
    return false;
}

} } // namespace dbsvrt::services
