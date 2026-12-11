#include "authsvrt/database/DatabaseLogs.h"

#include "authsvrt/database/Database.h"
#include "authsvrt/database/SqlCatalog.h"

namespace authsvrt { namespace database {

void LogDatabase(int mainType, int type, int id1, int id2, int iid,
                 int value1, int value2, int value3, int value4)
{
    CDB database;
    database.Execute(FindSqlStatement(0x42F088)->text,
                     mainType, type, id1, id2, iid,
                     value1, value2, value3, value4);
}

void LogPayment(int logType, int id, int payType, int value)
{
    CDB database;
    database.Execute(FindSqlStatement(0x42F0D0)->text,
                     logType, id, payType, value);
}

} } // namespace authsvrt::database
