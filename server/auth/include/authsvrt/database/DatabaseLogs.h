#pragma once

namespace authsvrt { namespace database {

void LogDatabase(int mainType, int type, int id1, int id2, int iid,
                 int value1, int value2, int value3, int value4);
void LogPayment(int logType, int id, int payType, int value);

} } // namespace authsvrt::database
