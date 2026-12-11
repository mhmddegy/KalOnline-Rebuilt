#pragma once

#include "dbsvrt/database/Database.h"
#include "dbsvrt/protocol/StorageStacks.h"

namespace dbsvrt { namespace services {

class ItemService {
public:
    explicit ItemService(database::CDB& db);

    bool PutOnItem(int itemId);
    bool PutOffItem(int itemId);
    bool DeleteItem(int itemId);
    bool InsertItem(int playerId, int itemId, int index, int prefix, int info, int number, int maxEnd, int setGem);
    bool UpdateItemPID(int itemId, int oldPlayerId, int newPlayerId, int logType);
    bool UpdateItemNum(int itemId, int number);
    bool PutInStorage(int itemId, int accountId, int updateType, int number);
    bool PutOutStorage(int itemId, int playerId, int updateType, int number);
    bool TransferStorageStack(const protocol::StorageStackTransfer& transfer, bool compareVersion);
    bool UpdateItemCurEnd(int itemId, int curEnd);
    bool UpdateItemPrefix(int itemId, int newPrefix);
    bool UpdateTransformItem(int itemId, int exp, int level, int levelUp);
    bool UpdateItemXValue(int itemId, int propertyType, int xValue);
    bool UpdateItemUpgrade(int itemId, int valueType, int value);

private:
    database::CDB& db_;
};

} } // namespace dbsvrt::services
