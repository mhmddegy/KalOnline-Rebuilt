#include "authsvrt/database/SqlCatalog.h"

namespace authsvrt { namespace database {

#define SQL_ROW(address, ownerName, sqlText, method) \
    { address, ownerName, sqlText, SqlExecution::method }

const SqlStatement kSqlStatements[] = {
    SQL_ROW(0x42D770, "CBillingSocket::BillingLogin", "SELECT DATEDIFF( yy, '%s', GETDATE())", Execute),
    SQL_ROW(0x42D7A8, "CBillingSocket::BillingLogin", "SELECT [UID], [Type] FROM NMLogin where [ID] = '%s'", Execute),
    SQL_ROW(0x42D7EC, "CBillingSocket::BillingLogin", "INSERT INTO NMLogin ( [ID]) VALUES ( '%s')", ExecuteInsertUnique),
    SQL_ROW(0x42DB38, "CCmdSocket::InsertUser", "INSERT INTO Login ( ID, PWD, Birth) VALUES ( '%s', ?, '%s')", ExecuteInsertUnique),
    SQL_ROW(0x42DC18, "CCmdSocket::SetDelete", "UPDATE Login SET [Type] = [Type] | %d WHERE [ID] = '%s'", ExecuteNoData),
    SQL_ROW(0x42DC50, "CCmdSocket::SetDelete", "UPDATE Login SET [Type] = [Type] & %d WHERE [ID] = '%s'", ExecuteNoData),
    SQL_ROW(0x42DC88, "CCmdSocket::SetDelete", "INSERT INTO LoginDeleted VALUES ( %d, '%s', GETDATE())", ExecuteInsertUnique),
    SQL_ROW(0x42DCC0, "CCmdSocket::SetDelete", "DELETE FROM LoginDeleted WHERE [UID] = %d", ExecuteNoData),
    SQL_ROW(0x42DD18, "CCmdSocket::SetBlock", "UPDATE Login SET [Type] = [Type] | %d WHERE [ID] = '%s'", ExecuteNoData),
    SQL_ROW(0x42DD50, "CCmdSocket::SetBlock", "UPDATE Login SET [Type] = [Type] & %d WHERE [ID] = '%s'", ExecuteNoData),
    SQL_ROW(0x42DDB4, "CCmdSocket::SetPermit", "UPDATE Login SET [Type] = [Type] & %d WHERE [ID] = '%s'", ExecuteNoData),
    SQL_ROW(0x42DDEC, "CCmdSocket::SetPermit", "UPDATE Login SET [Type] = [Type] | %d WHERE [ID] = '%s'", ExecuteNoData),
    SQL_ROW(0x42DE50, "CCmdSocket::SetType", "UPDATE Login SET [Type] = %d WHERE [ID] = '%s'", ExecuteNoData),
    SQL_ROW(0x42DEA8, "CCmdSocket::RegisterCo", "INSERT INTO CLogin VALUES ( %d, %d, %d)", ExecuteInsertUnique),
    SQL_ROW(0x42DF1C, "CCmdSocket::DeleteCo", "DELETE FROM CLogin WHERE [CID] = %d", ExecuteNoData),
    SQL_ROW(0x42DF40, "CCmdSocket::DeleteCo", "DELETE FROM IP WHERE [CID] = %d", ExecuteNoData),
    SQL_ROW(0x42DF7C, "CCmdSocket::RegisterIP", "SELECT COUNT(*) FROM CLogin WHERE [CID] = %d", Execute),
    SQL_ROW(0x42DFAC, "CCmdSocket::RegisterIP", "INSERT INTO IP VALUES ( %d, %d, %d)", Execute),
    SQL_ROW(0x42E000, "CCmdSocket::ChangeIP", "SELECT COUNT(*) FROM CLogin WHERE [CID] = %d", Execute),
    SQL_ROW(0x42E030, "CCmdSocket::ChangeIP", "DELETE FROM IP WHERE [CID] = %d", ExecuteNoData),
    SQL_ROW(0x42E050, "CCmdSocket::ChangeIP", "INSERT INTO IP VALUES ( %d, %d, %d)", Execute),
    SQL_ROW(0x42F088, "LOG_DB", "INSERT INTO Log VALUES ( GETDATE(), %d, %d, %d, %d, %d, %d, %d, %d, %d)", Execute),
    SQL_ROW(0x42F0D0, "LOG_PAY", "INSERT INTO PayLog VALUES ( GETDATE(), %d, %d, %d, %d)", Execute),
    SQL_ROW(0x42F248, "CLogin::Get", "SELECT [UID], [PWD], DATEDIFF( yy, [Birth], GETDATE()), [Type], [ExpTime] FROM Login WHERE [ID]='%s'", Execute),
    SQL_ROW(0x42F2B0, "CLogin::ChangePWD", "UPDATE Login SET [PWD] = ? WHERE [ID] = '%s'", ExecuteNoData),
    SQL_ROW(0x42F320, "CSocket::GetAllAccount", "SELECT MAX([UID]) FROM NMLogin", Execute),
    SQL_ROW(0x42F340, "CSocket::GetAllAccount", "SELECT MAX([UID]) FROM Login", Execute),
    SQL_ROW(0x42F4E8, "CSocket::LoginEx", "SELECT a.[Type], a.[ExpTime], a.[CID] FROM CLogin a, IP b WHERE a.[CID] = b.[CID] AND %d BETWEEN b.[StartIP] AND b.[EndIP]", Execute),
    SQL_ROW(0x42F5C4, "CSocket::LoginEx", "UPDATE Login SET [Type] = %d, [ExpTime] = %d WHERE [UID] = %d", Execute),
    SQL_ROW(0x42F68C, "CSocket::OnNMLogin", "SELECT DATEDIFF( yy, '%s', GETDATE())", Execute),
    SQL_ROW(0x42F6B4, "CSocket::OnNMLogin", "SELECT [UID], [Type] FROM NMLogin where [ID] = '%s'", Execute),
    SQL_ROW(0x42F768, "CSocket::OnNMLogin", "INSERT INTO NMLogin ( [ID]) VALUES ( '%s')", ExecuteInsertUnique),
    SQL_ROW(0x42F888, "CSocket::Logout", "SELECT [PCRID] FROM PCRIP WHERE [IP] = '%s'", Execute),
    SQL_ROW(0x42F8B8, "CSocket::Logout", "UPDATE PCRoom SET [TotalTime] = [TotalTime] + %d WHERE [PCRID] = %d", Execute),
    SQL_ROW(0x42F8FC, "CSocket::LogoutEx", "SELECT [ExpTime] FROM CLogin WHERE [CID] = %d", Execute),
    SQL_ROW(0x42F92C, "CSocket::LogoutEx", "UPDATE CLogin SET [Type] = 0, [ExpTime] = 0 WHERE [CID] = %d", Execute),
    SQL_ROW(0x42F96C, "CSocket::LogoutEx", "SELECT [ExpTime] FROM CLogin WHERE [CID] = %d", Execute),
    SQL_ROW(0x42F99C, "CSocket::LogoutEx", "UPDATE CLogin SET [Type] = 0, [ExpTime] = 0 WHERE [CID] = %d", Execute),
    SQL_ROW(0x42F9DC, "CSocket::LogoutEx", "UPDATE CLogin SET [ExpTime] = [ExpTime] - %d WHERE [CID] = %d", Execute),
    SQL_ROW(0x42FA1C, "CSocket::LogoutEx", "SELECT [ExpTime] FROM Login WHERE [UID] = %d", Execute),
    SQL_ROW(0x42FA4C, "CSocket::LogoutEx", "UPDATE Login SET [Type] = 0, [ExpTime] = 0 WHERE [UID] = %d", Execute),
    SQL_ROW(0x42FA88, "CSocket::LogoutEx", "SELECT [ExpTime] FROM Login WHERE [UID] = %d", Execute),
    SQL_ROW(0x42FAB8, "CSocket::LogoutEx", "UPDATE Login SET [Type] = 0, [ExpTime] = 0 WHERE [UID] = %d", Execute),
    SQL_ROW(0x42FAF4, "CSocket::LogoutEx", "UPDATE Login SET [ExpTime] = [ExpTime] - %d WHERE [UID] = %d", Execute),
    SQL_ROW(0x42FC18, "CSocket::Block", "UPDATE NMLogin SET [Type] = [Type] | %d WHERE [UID] = %d", ExecuteNoData),
    SQL_ROW(0x42FC54, "CSocket::Block", "SELECT [ID] FROM NMLogin WHERE [UID] = %d", Execute),
    SQL_ROW(0x42FC88, "CSocket::Block", "UPDATE Login SET [Type] = [Type] | %d WHERE [UID] = %d", ExecuteNoData),
    SQL_ROW(0x42FCC0, "CSocket::Block", "SELECT [ID] FROM Login WHERE [UID] = %d", Execute),
    SQL_ROW(0x42FCF0, "CSocket::Free", "UPDATE NMLogin SET [Type] = [Type] & %d WHERE [UID] = %d", ExecuteNoData),
    SQL_ROW(0x42FD2C, "CSocket::Free", "SELECT [ID] FROM NMLogin WHERE [UID] = %d", Execute),
    SQL_ROW(0x42FD60, "CSocket::Free", "UPDATE Login SET [Type] = [Type] & %d WHERE [UID] = %d", ExecuteNoData),
    SQL_ROW(0x42FD98, "CSocket::Free", "SELECT [ID] FROM Login WHERE [UID] = %d", Execute),
    SQL_ROW(0x42FDD0, "CSocket::ProcessEvent", "SELECT [RwdType], [Used] FROM EventCardId where [CardId] = '%s'", Execute),
    SQL_ROW(0x42FE20, "CSocket::ProcessEvent", "SELECT [Remark] FROM NMLogin WHERE [UID] = %d", Execute),
    SQL_ROW(0x42FE58, "CSocket::ProcessEvent", "UPDATE NMLogin SET [Remark] = [Remark] + 1 WHERE [UID] = %d", Execute),
    SQL_ROW(0x42FE94, "CSocket::ProcessEvent", "UPDATE EventCardId SET [Used] = 1 WHERE [CardId] = '%s'", Execute),
    SQL_ROW(0x42FED8, "CSocket::ProcessEvent", "SELECT [Info] FROM NMLogin WHERE [UID] = %d", Execute),
    SQL_ROW(0x42FF0C, "CSocket::ProcessEvent", "SELECT COUNT(*) FROM NMLogin WHERE [UID] = %d", Execute),
    SQL_ROW(0x42FF44, "CSocket::ProcessEvent", "UPDATE NMLogin SET [Info] = [Info] | 1 WHERE [UID] = %d", Execute),
    SQL_ROW(0x42FF7C, "CSocket::ProcessEvent", "UPDATE NMLogin SET [Temp] = [Temp] + 1 WHERE [UID] = %d", Execute)
};

#undef SQL_ROW

const std::size_t kSqlStatementCount = sizeof(kSqlStatements) / sizeof(kSqlStatements[0]);

const SqlStatement* FindSqlStatement(unsigned long originalAddress)
{
    for (std::size_t index = 0; index < kSqlStatementCount; ++index) {
        if (kSqlStatements[index].originalAddress == originalAddress) return &kSqlStatements[index];
    }
    return nullptr;
}

} } // namespace authsvrt::database
