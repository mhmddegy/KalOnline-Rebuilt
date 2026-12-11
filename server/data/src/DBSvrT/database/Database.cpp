#include "dbsvrt/database/Database.h"

#include "dbsvrt/system/CrashDump.h"
#include "dbsvrt/system/Logger.h"

#include <cstdarg>
#include <cstdio>
#include <mutex>
#include <string>
#include <vector>

namespace {

SQLHENV g_env = SQL_NULL_HENV;
std::string g_server;
std::string g_user;
std::string g_password;
dbsvrt::database::CDB::CDBConnect* g_pool = nullptr;
std::mutex g_poolLock;
dbsvrt::system::Logger* g_logger = nullptr;
HWND g_diagnosticHwnd = nullptr;
int g_sqlTick = 5000;

struct OriginalSqlText {
    std::string text;
    SQLINTEGER length;
    bool ok;
};

OriginalSqlText FormatSql(const char* format, va_list args)
{
    char buffer[1024] = {};
    buffer[1023] = 0;
#pragma warning(push)
#pragma warning(disable: 4996)
    const int length = _vsnprintf(buffer, 0x3FFu, format, args);
#pragma warning(pop)
    if (length == -1) {
        dbsvrt::system::CrashDump::EBreak();
        OriginalSqlText failed = { std::string(), 0, false };
        return failed;
    }

    OriginalSqlText text = { std::string(buffer, static_cast<std::size_t>(length)), static_cast<SQLINTEGER>(length), true };
    return text;
}

} // namespace

namespace dbsvrt { namespace database {

CDB::CDB()
    : connect_(nullptr),
      dbc_(SQL_NULL_HDBC),
      stmt_(SQL_NULL_HSTMT),
      binaryParamLength_(0),
      ownsGlobal_(false),
      transactionActive_(false)
{
    AcquireConnection();
}

CDB::~CDB()
{
    Disconnect();
}

void CDB::ConfigureDiagnostics(system::Logger* logger, HWND hwnd, int sqlTick)
{
    g_logger = logger;
    g_diagnosticHwnd = hwnd;
    g_sqlTick = sqlTick;
}

bool CDB::Open(const char* szServer, const char* user, const char* password)
{
    ReleaseConnection();
    if (ownsGlobal_) {
        Disconnect();
    }

    SQLSetEnvAttr(SQL_NULL_HANDLE, SQL_ATTR_CONNECTION_POOLING, reinterpret_cast<SQLPOINTER>(SQL_CP_ONE_PER_HENV), SQL_IS_INTEGER);
    if (g_env == SQL_NULL_HENV && SQLAllocHandle(SQL_HANDLE_ENV, SQL_NULL_HANDLE, &g_env) != SQL_SUCCESS) return false;
    SQLSetEnvAttr(g_env, SQL_ATTR_ODBC_VERSION, reinterpret_cast<SQLPOINTER>(SQL_OV_ODBC3), 0);

    g_server = szServer != nullptr ? szServer : "";
    g_user = user != nullptr ? user : "";
    g_password = password != nullptr ? password : "";
    ownsGlobal_ = true;

    return AcquireConnection(false);
}

void CDB::Disconnect()
{
    ReleaseConnection();
    if (ownsGlobal_) {
        std::lock_guard<std::mutex> guard(g_poolLock);
        while (g_pool != nullptr) {
            CDBConnect* connect = g_pool;
            g_pool = g_pool->next;
            if (connect->stmt != SQL_NULL_HSTMT) {
                SQLFreeHandle(SQL_HANDLE_STMT, connect->stmt);
            }
            if (connect->dbc != SQL_NULL_HDBC) {
                SQLDisconnect(connect->dbc);
                SQLFreeHandle(SQL_HANDLE_DBC, connect->dbc);
            }
            delete connect;
        }
        if (g_env != SQL_NULL_HENV) {
            SQLFreeHandle(SQL_HANDLE_ENV, g_env);
            g_env = SQL_NULL_HENV;
        }
        g_server.clear();
        g_user.clear();
        g_password.clear();
        ownsGlobal_ = false;
    }
}

bool CDB::Execute(const char* format, ...)
{
    va_list args;
    va_start(args, format);
    const bool ok = ExecuteFormatted(true, format, args);
    va_end(args);
    return ok;
}

bool CDB::ExecuteNoData(const char* format, ...)
{
    va_list args;
    va_start(args, format);
    const bool ok = ExecuteFormatted(false, format, args);
    va_end(args);
    return ok;
}

int CDB::ExecuteInsertUnique(const char* format, ...)
{
    va_list args;
    va_start(args, format);
    if (!EnsureStatement()) {
        va_end(args);
        return -1;
    }

    PrepareExecuteState();
    if (!ApplyPendingBindings()) {
        va_end(args);
        return -1;
    }

    const OriginalSqlText sql = FormatSql(format, args);
    va_end(args);
    if (!sql.ok) return -1;

    const DWORD tick = GetTickCount();
    const SQLRETURN result = SQLExecDirectA(stmt_, reinterpret_cast<SQLCHAR*>(const_cast<char*>(sql.text.c_str())), sql.length);
    LogDelayedSql(GetTickCount() - tick, sql.text.c_str());
    if (result == SQL_SUCCESS) {
        return 0;
    }

    LogExecuteDiagnostic(result, sql.text.c_str(), true);
    if (lastSqlState_ == "23000") return 1;
    return -1;
}

bool CDB::ExecuteNoDataBinaryParam(const void* data, int length, const char* format, ...)
{
    va_list args;
    va_start(args, format);
    if (!EnsureStatement()) {
        va_end(args);
        return false;
    }

    PrepareExecuteState();
    binaryParamLength_ = length;
    SQLBindParameter(
        stmt_,
        1,
        SQL_PARAM_INPUT,
        SQL_C_BINARY,
        SQL_VARBINARY,
        static_cast<SQLULEN>(length),
        0,
        const_cast<void*>(data),
        length,
        &binaryParamLength_);

    const OriginalSqlText sql = FormatSql(format, args);
    va_end(args);
    if (!sql.ok) {
        SQLFreeStmt(stmt_, SQL_RESET_PARAMS);
        return false;
    }

    const DWORD tick = GetTickCount();
    const SQLRETURN result = SQLExecDirectA(stmt_, reinterpret_cast<SQLCHAR*>(const_cast<char*>(sql.text.c_str())), sql.length);
    LogDelayedSql(GetTickCount() - tick, sql.text.c_str());
    SQLFreeStmt(stmt_, SQL_RESET_PARAMS);
    if (result == SQL_NO_DATA) {
        return false;
    }
    if (result != SQL_SUCCESS) {
        LogExecuteDiagnostic(result, sql.text.c_str(), false);
        return false;
    }
    return true;
}

int CDB::ExecuteInsertUniqueBinaryParam(const void* data, int length, const char* format, ...)
{
    va_list args;
    va_start(args, format);
    if (!EnsureStatement()) {
        va_end(args);
        return -1;
    }

    PrepareExecuteState();
    binaryParamLength_ = length;
    SQLBindParameter(
        stmt_,
        1,
        SQL_PARAM_INPUT,
        SQL_C_BINARY,
        SQL_VARBINARY,
        static_cast<SQLULEN>(length),
        0,
        const_cast<void*>(data),
        length,
        &binaryParamLength_);

    const OriginalSqlText sql = FormatSql(format, args);
    va_end(args);
    if (!sql.ok) {
        SQLFreeStmt(stmt_, SQL_RESET_PARAMS);
        return -1;
    }

    const DWORD tick = GetTickCount();
    const SQLRETURN result = SQLExecDirectA(stmt_, reinterpret_cast<SQLCHAR*>(const_cast<char*>(sql.text.c_str())), sql.length);
    LogDelayedSql(GetTickCount() - tick, sql.text.c_str());
    SQLFreeStmt(stmt_, SQL_RESET_PARAMS);
    if (result == SQL_SUCCESS) {
        return 0;
    }

    LogExecuteDiagnostic(result, sql.text.c_str(), true);
    if (lastSqlState_ == "23000") return 1;
    return -1;
}

void CDB::BindParam(
    SQLUSMALLINT parameterNumber,
    SQLSMALLINT inputOutputType,
    SQLSMALLINT valueType,
    SQLSMALLINT parameterType,
    SQLULEN columnSize,
    SQLSMALLINT decimalDigits,
    void* parameterValue,
    SQLLEN bufferLength,
    SQLLEN* strlenOrInd)
{
    PendingParamBinding binding = {};
    binding.parameterNumber = parameterNumber;
    binding.inputOutputType = inputOutputType;
    binding.valueType = valueType;
    binding.parameterType = parameterType;
    binding.columnSize = columnSize;
    binding.decimalDigits = decimalDigits;
    binding.parameterValue = parameterValue;
    binding.bufferLength = bufferLength;
    binding.strlenOrInd = strlenOrInd;
    pendingParams_.push_back(binding);
}

void CDB::BindCol(SQLSMALLINT targetType, void* targetValue, SQLLEN bufferLength, SQLLEN* strlenOrInd)
{
    PendingColBinding binding = {};
    binding.columnNumber = static_cast<SQLUSMALLINT>(pendingCols_.size() + 1);
    binding.targetType = targetType;
    binding.targetValue = targetValue;
    binding.bufferLength = bufferLength;
    binding.strlenOrInd = strlenOrInd;
    pendingCols_.push_back(binding);
}

bool CDB::Fetch()
{
    if (stmt_ == SQL_NULL_HSTMT) return false;
    const SQLRETURN result = SQLFetch(stmt_);
    if (result == SQL_NO_DATA) return false;
    if (result != SQL_SUCCESS && result != SQL_SUCCESS_WITH_INFO) {
        SQLCHAR state[8] = {};
        SQLCHAR message[514] = {};
        SQLINTEGER nativeError = 0;
        SQLSMALLINT textLength = 0;
        const SQLRETURN diag = SQLGetDiagRecA(SQL_HANDLE_STMT, stmt_, 1, state, &nativeError, message, 513, &textLength);
        if (diag == SQL_SUCCESS || diag == SQL_SUCCESS_WITH_INFO) {
            lastSqlState_ = reinterpret_cast<const char*>(state);
            lastError_ = reinterpret_cast<const char*>(message);
            if (g_logger != nullptr) {
                g_logger->Write(system::LogLevel::Error, "SQL Fetch Error:%s:%s", state, message);
            }
        } else {
            SetDiagnostic(SQL_HANDLE_STMT, stmt_);
        }
        return false;
    }
    return true;
}

bool CDB::SeekRowset()
{
    if (stmt_ == SQL_NULL_HSTMT) return false;
    for (;;) {
        SQLSMALLINT columns = 0;
        if (!SQL_SUCCEEDED(SQLNumResultCols(stmt_, &columns))) {
            SetDiagnostic(SQL_HANDLE_STMT, stmt_);
            return false;
        }
        if (columns > 0) return true;
        const SQLRETURN result = SQLMoreResults(stmt_);
        if (result == SQL_NO_DATA) return false;
        if (!SQL_SUCCEEDED(result)) {
            SetDiagnostic(SQL_HANDLE_STMT, stmt_);
            return false;
        }
    }
}

void CDB::Reset()
{
    if (stmt_ != SQL_NULL_HSTMT) {
        SQLFreeStmt(stmt_, SQL_UNBIND);
        SQLFreeStmt(stmt_, SQL_CLOSE);
    }
    pendingParams_.clear();
    pendingCols_.clear();
}

bool CDB::BeginTransaction()
{
    if (transactionActive_ || !AcquireConnection()) return false;
    if (!SQL_SUCCEEDED(SQLSetConnectAttr(dbc_, SQL_ATTR_AUTOCOMMIT,
                                       reinterpret_cast<SQLPOINTER>(SQL_AUTOCOMMIT_OFF), 0))) {
        SetDiagnostic(SQL_HANDLE_DBC, dbc_);
        DiscardConnection();
        return false;
    }
    transactionActive_ = true;
    return true;
}

bool CDB::CommitTransaction()
{
    if (!transactionActive_) return false;
    Reset();
    if (!SQL_SUCCEEDED(SQLEndTran(SQL_HANDLE_DBC, dbc_, SQL_COMMIT))) {
        SetDiagnostic(SQL_HANDLE_DBC, dbc_);
        return false;
    }
    transactionActive_ = false;
    if (!SQL_SUCCEEDED(SQLSetConnectAttr(dbc_, SQL_ATTR_AUTOCOMMIT,
                                       reinterpret_cast<SQLPOINTER>(SQL_AUTOCOMMIT_ON), 0))) {
        SetDiagnostic(SQL_HANDLE_DBC, dbc_);
        DiscardConnection();
    }
    return true;
}

std::string CDB::GetString(SQLUSMALLINT column) const
{
    char buffer[2048] = {};
    SQLLEN indicator = 0;
    SQLGetData(stmt_, column, SQL_C_CHAR, buffer, sizeof(buffer), &indicator);
    return buffer;
}

bool CDB::GetBinary(SQLUSMALLINT column, void* data, int length) const
{
    if (data == nullptr || length < 0) return false;
    SQLLEN indicator = 0;
    const SQLRETURN result = SQLGetData(stmt_, column, SQL_C_BINARY, data, length, &indicator);
    return SQL_SUCCEEDED(result);
}

int CDB::GetInteger(SQLUSMALLINT column) const
{
    SQLINTEGER value = 0;
    SQLLEN indicator = 0;
    SQLGetData(stmt_, column, SQL_C_SLONG, &value, sizeof(value), &indicator);
    return static_cast<int>(value);
}

i64 CDB::GetInt64(SQLUSMALLINT column) const
{
    SQLBIGINT value = 0;
    SQLLEN indicator = 0;
    SQLGetData(stmt_, column, SQL_C_SBIGINT, &value, sizeof(value), &indicator);
    return static_cast<i64>(value);
}

bool CDB::ExecuteFormatted(bool expectRows, const char* format, va_list args)
{
    if (!AcquireConnection()) {
        return false;
    }

    if (!EnsureStatement()) {
        return false;
    }

    PrepareExecuteState();
    if (!ApplyPendingBindings()) {
        return false;
    }

    const OriginalSqlText sql = FormatSql(format, args);
    if (!sql.ok) return false;

    const DWORD tick = GetTickCount();
    const SQLRETURN result = SQLExecDirectA(stmt_, reinterpret_cast<SQLCHAR*>(const_cast<char*>(sql.text.c_str())), sql.length);
    LogDelayedSql(GetTickCount() - tick, sql.text.c_str());
    if (!expectRows && result == SQL_NO_DATA) {
        return false;
    }
    if (result != SQL_SUCCESS) {
        LogExecuteDiagnostic(result, sql.text.c_str(), false);
        return false;
    }

    return true;
}

bool CDB::AcquireConnection(bool reportConnectFailure)
{
    if (connect_ != nullptr) return true;
    if (g_env == SQL_NULL_HENV) {
        lastError_ = "ODBC connection is not open";
        return false;
    }

    {
        std::lock_guard<std::mutex> guard(g_poolLock);
        if (g_pool != nullptr) {
            connect_ = g_pool;
            g_pool = g_pool->next;
            connect_->next = nullptr;
            dbc_ = connect_->dbc;
            stmt_ = connect_->stmt;
            return true;
        }
    }

    CDBConnect* connect = new CDBConnect();
    connect->dbc = SQL_NULL_HDBC;
    connect->stmt = SQL_NULL_HSTMT;
    connect->next = nullptr;

    if (!SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_DBC, g_env, &connect->dbc))) {
        if (g_logger != nullptr) g_logger->Write(system::LogLevel::Error, "Can't Allocate SQL Connection Handle");
        SetDiagnostic(SQL_HANDLE_ENV, g_env);
        delete connect;
        return false;
    }

    SQLRETURN result = SQLConnectA(
        connect->dbc,
        reinterpret_cast<SQLCHAR*>(const_cast<char*>(g_server.c_str())), SQL_NTS,
        reinterpret_cast<SQLCHAR*>(const_cast<char*>(g_user.c_str())), SQL_NTS,
        reinterpret_cast<SQLCHAR*>(const_cast<char*>(g_password.c_str())), SQL_NTS);
    if (!SQL_SUCCEEDED(result)) {
        if (reportConnectFailure) {
            if (g_logger != nullptr) g_logger->Write(system::LogLevel::Error, "Can't connect to SQL");
            PostSqlDisconnect();
        }
        SetDiagnostic(SQL_HANDLE_DBC, connect->dbc);
        SQLFreeHandle(SQL_HANDLE_DBC, connect->dbc);
        delete connect;
        return false;
    }

    if (!SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_STMT, connect->dbc, &connect->stmt))) {
        if (g_logger != nullptr) g_logger->Write(system::LogLevel::Error, "Can't Allocate SQL Stmt Handle");
        SetDiagnostic(SQL_HANDLE_DBC, connect->dbc);
        SQLDisconnect(connect->dbc);
        SQLFreeHandle(SQL_HANDLE_DBC, connect->dbc);
        delete connect;
        return false;
    }

    connect_ = connect;
    dbc_ = connect_->dbc;
    stmt_ = connect_->stmt;
    return true;
}

void CDB::ReleaseConnection()
{
    if (connect_ == nullptr) return;
    ReleaseStatement();
    if (transactionActive_) {
        if (!SQL_SUCCEEDED(SQLEndTran(SQL_HANDLE_DBC, dbc_, SQL_ROLLBACK)) ||
            !SQL_SUCCEEDED(SQLSetConnectAttr(dbc_, SQL_ATTR_AUTOCOMMIT,
                                           reinterpret_cast<SQLPOINTER>(SQL_AUTOCOMMIT_ON), 0))) {
            DiscardConnection();
            return;
        }
        transactionActive_ = false;
    }
    connect_->stmt = stmt_;
    connect_->dbc = dbc_;
    {
        std::lock_guard<std::mutex> guard(g_poolLock);
        connect_->next = g_pool;
        g_pool = connect_;
    }
    connect_ = nullptr;
    dbc_ = SQL_NULL_HDBC;
    stmt_ = SQL_NULL_HSTMT;
}

void CDB::DiscardConnection()
{
    if (stmt_ != SQL_NULL_HSTMT) SQLFreeHandle(SQL_HANDLE_STMT, stmt_);
    if (dbc_ != SQL_NULL_HDBC) {
        SQLDisconnect(dbc_);
        SQLFreeHandle(SQL_HANDLE_DBC, dbc_);
    }
    delete connect_;
    connect_ = nullptr;
    dbc_ = SQL_NULL_HDBC;
    stmt_ = SQL_NULL_HSTMT;
    transactionActive_ = false;
}

bool CDB::EnsureStatement()
{
    if (!AcquireConnection()) return false;
    if (stmt_ != SQL_NULL_HSTMT) return true;
    if (dbc_ == SQL_NULL_HDBC) {
        lastError_ = "ODBC connection is not open";
        return false;
    }
    if (SQLAllocHandle(SQL_HANDLE_STMT, dbc_, &stmt_) != SQL_SUCCESS) {
        SetDiagnostic(SQL_HANDLE_DBC, dbc_);
        return false;
    }
    return true;
}

void CDB::PrepareExecuteState()
{
    if (stmt_ != SQL_NULL_HSTMT) {
        SQLFreeStmt(stmt_, SQL_UNBIND);
        SQLFreeStmt(stmt_, SQL_CLOSE);
        SQLFreeStmt(stmt_, SQL_RESET_PARAMS);
    }
}

bool CDB::ApplyPendingBindings()
{
    for (std::vector<PendingParamBinding>::iterator it = pendingParams_.begin(); it != pendingParams_.end(); ++it) {
        const SQLRETURN result = SQLBindParameter(
            stmt_,
            it->parameterNumber,
            it->inputOutputType,
            it->valueType,
            it->parameterType,
            it->columnSize,
            it->decimalDigits,
            it->parameterValue,
            it->bufferLength,
            it->strlenOrInd);
        if (!SQL_SUCCEEDED(result)) {
            SetDiagnostic(SQL_HANDLE_STMT, stmt_);
            return false;
        }
    }

    for (std::vector<PendingColBinding>::iterator it = pendingCols_.begin(); it != pendingCols_.end(); ++it) {
        const SQLRETURN result = SQLBindCol(
            stmt_,
            it->columnNumber,
            it->targetType,
            it->targetValue,
            it->bufferLength,
            it->strlenOrInd);
        if (!SQL_SUCCEEDED(result)) {
            SetDiagnostic(SQL_HANDLE_STMT, stmt_);
            return false;
        }
    }
    return true;
}

void CDB::SetDiagnostic(SQLSMALLINT handleType, SQLHANDLE handle)
{
    SQLCHAR state[8] = {};
    SQLCHAR message[1024] = {};
    SQLINTEGER nativeError = 0;
    SQLSMALLINT textLength = 0;
    if (SQLGetDiagRecA(handleType, handle, 1, state, &nativeError, message, sizeof(message), &textLength) == SQL_SUCCESS) {
        lastSqlState_ = reinterpret_cast<const char*>(state);
        lastError_ = reinterpret_cast<const char*>(message);
    } else {
        lastSqlState_.clear();
        lastError_ = "Unknown ODBC error";
    }
}

void CDB::LogExecuteDiagnostic(SQLRETURN result, const char* sql, bool duplicateIsSpecial)
{
    SQLCHAR state[8] = {};
    SQLCHAR message[514] = {};
    SQLINTEGER nativeError = 0;
    SQLSMALLINT textLength = 0;
    const SQLRETURN diag = SQLGetDiagRecA(SQL_HANDLE_STMT, stmt_, 1, state, &nativeError, message, 513, &textLength);
    if (diag != SQL_SUCCESS && diag != SQL_SUCCESS_WITH_INFO) {
        lastSqlState_.clear();
        lastError_ = "Unknown ODBC error";
        if (g_logger != nullptr) g_logger->Write(system::LogLevel::Error, "SQL:%s:%d", sql, result);
        return;
    }

    lastSqlState_ = reinterpret_cast<const char*>(state);
    lastError_ = reinterpret_cast<const char*>(message);
    if (duplicateIsSpecial && lastSqlState_ == "23000") return;

    if (g_logger != nullptr) {
        g_logger->Write(system::LogLevel::Error, "SQL:%s:%s:%s", sql, state, message);
    }
    if (lastSqlState_ == "08S01") {
        if (g_logger != nullptr) g_logger->Write(system::LogLevel::Error, "SQL Disconnected");
        PostSqlDisconnect();
    }
}

void CDB::LogDelayedSql(DWORD elapsed, const char* sql)
{
    if (elapsed > static_cast<DWORD>(g_sqlTick) && g_logger != nullptr) {
        g_logger->Write(system::LogLevel::Info, "SQLExecDirect() delayed(%d). '%s'", elapsed, sql);
    }
}

void CDB::PostSqlDisconnect()
{
    if (g_diagnosticHwnd != nullptr) {
        PostMessageA(g_diagnosticHwnd, WM_COMMAND, 0x8009u, 0);
    }
}

void CDB::ReleaseStatement()
{
    if (stmt_ != SQL_NULL_HSTMT) {
        SQLFreeStmt(stmt_, SQL_UNBIND);
        SQLFreeStmt(stmt_, SQL_CLOSE);
        SQLFreeStmt(stmt_, SQL_RESET_PARAMS);
    }
}

} } // namespace dbsvrt::database
