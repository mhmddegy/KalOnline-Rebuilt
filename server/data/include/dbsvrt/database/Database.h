#pragma once

#include "dbsvrt/compat/Types.h"

#include <windows.h>
#include <sqlext.h>
#include <string>
#include <vector>

namespace dbsvrt { namespace system {
class Logger;
} }

namespace dbsvrt { namespace database {

class CDB {
public:
    CDB();
    ~CDB();

    static void ConfigureDiagnostics(system::Logger* logger, HWND hwnd, int sqlTick);

    bool Open(const char* szServer, const char* user, const char* password);
    void Disconnect();

    bool Execute(const char* format, ...);
    bool ExecuteNoData(const char* format, ...);
    int ExecuteInsertUnique(const char* format, ...);
    bool ExecuteNoDataBinaryParam(const void* data, int length, const char* format, ...);
    int ExecuteInsertUniqueBinaryParam(const void* data, int length, const char* format, ...);
    void BindParam(SQLUSMALLINT parameterNumber, SQLSMALLINT inputOutputType, SQLSMALLINT valueType, SQLSMALLINT parameterType, SQLULEN columnSize, SQLSMALLINT decimalDigits, void* parameterValue, SQLLEN bufferLength, SQLLEN* strlenOrInd);
    void BindCol(SQLSMALLINT targetType, void* targetValue, SQLLEN bufferLength, SQLLEN* strlenOrInd);
    bool Fetch();
    bool SeekRowset();
    void Reset();
    bool BeginTransaction();
    bool CommitTransaction();

    std::string GetString(SQLUSMALLINT column) const;
    bool GetBinary(SQLUSMALLINT column, void* data, int length) const;
    int GetInteger(SQLUSMALLINT column) const;
    i64 GetInt64(SQLUSMALLINT column) const;
    std::string LastError() const { return lastError_; }

    struct CDBConnect {
        SQLHDBC dbc;
        SQLHSTMT stmt;
        CDBConnect* next;
    };

private:
    struct PendingParamBinding {
        SQLUSMALLINT parameterNumber;
        SQLSMALLINT inputOutputType;
        SQLSMALLINT valueType;
        SQLSMALLINT parameterType;
        SQLULEN columnSize;
        SQLSMALLINT decimalDigits;
        void* parameterValue;
        SQLLEN bufferLength;
        SQLLEN* strlenOrInd;
    };

    struct PendingColBinding {
        SQLUSMALLINT columnNumber;
        SQLSMALLINT targetType;
        void* targetValue;
        SQLLEN bufferLength;
        SQLLEN* strlenOrInd;
    };

    bool ExecuteFormatted(bool expectRows, const char* format, va_list args);
    bool AcquireConnection(bool reportConnectFailure = true);
    void ReleaseConnection();
    void DiscardConnection();
    bool EnsureStatement();
    void PrepareExecuteState();
    bool ApplyPendingBindings();
    void SetDiagnostic(SQLSMALLINT handleType, SQLHANDLE handle);
    void LogExecuteDiagnostic(SQLRETURN result, const char* sql, bool duplicateIsSpecial);
    void LogDelayedSql(DWORD elapsed, const char* sql);
    void PostSqlDisconnect();
    void ReleaseStatement();

    CDBConnect* connect_;
    SQLHDBC dbc_;
    SQLHSTMT stmt_;
    SQLLEN binaryParamLength_;
    bool ownsGlobal_;
    bool transactionActive_;
    std::vector<PendingParamBinding> pendingParams_;
    std::vector<PendingColBinding> pendingCols_;
    std::string lastError_;
    std::string lastSqlState_;
};

} } // namespace dbsvrt::database
