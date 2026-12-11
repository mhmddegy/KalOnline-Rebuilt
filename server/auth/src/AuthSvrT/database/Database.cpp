#include "authsvrt/database/Database.h"

#include "authsvrt/compat/Des.h"
#include "authsvrt/gui/GuiApp.h"
#include "authsvrt/system/Log.h"
#include "authsvrt/system/SpinLock.h"

#include <atomic>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#ifdef AUTHSVRT_ODBC_FIXTURE
#include <mutex>
#include <string>
#endif

namespace database_open_api {
#ifdef AUTHSVRT_DB_OPEN_FIXTURE
decltype(::SQLAllocHandle) SQLAllocHandle;
decltype(::SQLSetEnvAttr) SQLSetEnvAttr;
decltype(::SQLConnectA) SQLConnectA;
decltype(::SQLFreeHandle) SQLFreeHandle;
decltype(::RegOpenKeyExA) RegOpenKeyExA;
decltype(::RegQueryValueExA) RegQueryValueExA;
decltype(::RegCreateKeyExA) RegCreateKeyExA;
decltype(::RegSetValueExA) RegSetValueExA;
decltype(::RegCloseKey) RegCloseKey;
#else
using ::SQLAllocHandle;
using ::SQLSetEnvAttr;
using ::SQLConnectA;
using ::SQLFreeHandle;
using ::RegOpenKeyExA;
using ::RegQueryValueExA;
using ::RegCreateKeyExA;
using ::RegSetValueExA;
using ::RegCloseKey;
#endif
}

namespace {

using authsvrt::system::LOG_ERR;

std::atomic<SQLHENV> g_environment{SQL_NULL_HENV};
char g_server[80] = {};
char g_id[80] = {};
char g_password[80] = {};
#ifdef AUTHSVRT_ODBC_FIXTURE
std::mutex g_fixtureLock;
std::string g_fixtureConnectionString;
bool g_fixtureDisconnectOnClose = true;
#endif
authsvrt::database::CDBConnect* g_pool = nullptr;
authsvrt::system::CIOSpinLock g_poolLock;

const char* const kRegistryPath = "Software\\Inixsoft\\KALServer\\DBLogin";
const char* const kDesPassword = "rkakrnl";

bool IsDiagnosticSuccess(SQLRETURN result)
{
    return (static_cast<int>(result) & ~1) == 0;
}

void PostSqlDisconnect()
{
    PostMessageA(authsvrt::gui::MainWindow(), WM_COMMAND, 0x8009, 0);
}

INT_PTR CALLBACK DialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM)
{
    if (message == WM_INITDIALOG) {
        SetDlgItemTextA(dialog, 1000, g_id);
        SetDlgItemTextA(dialog, 1001, g_password);
        return FALSE;
    }
    if (message != WM_COMMAND) return FALSE;
    if (LOWORD(wParam) == IDOK) {
        GetDlgItemTextA(dialog, 1000, g_id, 79);
        GetDlgItemTextA(dialog, 1001, g_password, 79);
        EndDialog(dialog, 1);
        return TRUE;
    }
    if (LOWORD(wParam) == IDCANCEL) {
        EndDialog(dialog, 0);
        return TRUE;
    }
    return FALSE;
}

INT_PTR ShowLoginDialog(HWND owner)
{
    return DialogBoxParamA(GetModuleHandleA(nullptr), MAKEINTRESOURCEA(authsvrt::gui::IDD_DBLOGIN),
                           owner, DialogProc, 0);
}

bool TryConnect(SQLHDBC connection)
{
#ifdef AUTHSVRT_ODBC_FIXTURE
    std::string connectionString;
    {
        std::lock_guard<std::mutex> guard(g_fixtureLock);
        connectionString = g_fixtureConnectionString;
    }
    if (!connectionString.empty()) {
        return SQL_SUCCEEDED(SQLDriverConnectA(connection, nullptr,
            reinterpret_cast<SQLCHAR*>(&connectionString[0]), SQL_NTS,
            nullptr, 0, nullptr, SQL_DRIVER_NOPROMPT));
    }
#endif
    return database_open_api::SQLConnectA(
        connection,
        reinterpret_cast<SQLCHAR*>(g_server), SQL_NTS,
        reinterpret_cast<SQLCHAR*>(g_id), SQL_NTS,
        reinterpret_cast<SQLCHAR*>(g_password), SQL_NTS) != SQL_ERROR;
}

void LogStatementFailure(SQLHSTMT statement, SQLRETURN result, const char* query, bool duplicateIsSpecial)
{
    SQLCHAR state[6] = {};
    SQLINTEGER nativeError = 0;
    SQLCHAR message[514] = {};
    SQLSMALLINT messageLength = 0;
    const SQLRETURN diagnostic = SQLGetDiagRecA(
        SQL_HANDLE_STMT,
        statement,
        1,
        state,
        &nativeError,
        message,
        513,
        &messageLength);
    if (!IsDiagnosticSuccess(diagnostic)) {
        LOG_ERR("SQL:%s:%d", query, static_cast<int>(result));
        return;
    }
    if (duplicateIsSpecial && std::strcmp(reinterpret_cast<char*>(state), "23000") == 0) return;
    LOG_ERR("SQL:%s:%s:%s", query, state, message);
    if (std::strcmp(reinterpret_cast<char*>(state), "08S01") == 0) {
        LOG_ERR("SQL Disconnected");
        PostSqlDisconnect();
    }
}

SQLRETURN ExecuteFormatted(SQLHSTMT statement, const char* format, va_list arguments, char* query)
{
    const int length = std::vsprintf(query, format, arguments);
    InterlockedIncrement(&authsvrt::database::CDB::s_nCount);
    const SQLRETURN result = SQLExecDirectA(statement, reinterpret_cast<SQLCHAR*>(query), length);
    InterlockedDecrement(&authsvrt::database::CDB::s_nCount);
    return result;
}

} // namespace

namespace authsvrt { namespace database {

static_assert(sizeof(CDBConnect) == 12, "CDBConnect must retain its original Win32 layout");
static_assert(sizeof(CDB) == 16, "CDB must retain its original Win32 layout");

volatile LONG CDB::s_nCount = 0;

bool CDB::Open(const char* server)
{
    SQLHENV environment = SQL_NULL_HENV;
    SQLHDBC connection = SQL_NULL_HDBC;
    database_open_api::SQLSetEnvAttr(SQL_NULL_HANDLE, SQL_ATTR_CONNECTION_POOLING,
                                    reinterpret_cast<SQLPOINTER>(SQL_CP_ONE_PER_HENV), SQL_IS_INTEGER);
    const SQLRETURN environmentResult = database_open_api::SQLAllocHandle(SQL_HANDLE_ENV, SQL_NULL_HANDLE, &environment);
    g_environment = environment;
    // IDA 0x4096DB–0x4096ED reports only SQL_SUCCESS_WITH_INFO as an environment allocation error.
    if (environmentResult == SQL_SUCCESS_WITH_INFO) {
        LOG_ERR("Can't Get SQL HENV");
    } else {
        database_open_api::SQLSetEnvAttr(environment, SQL_ATTR_ODBC_VERSION,
                                        reinterpret_cast<SQLPOINTER>(SQL_OV_ODBC3), 0);
        std::strcpy(g_server, server);
        if (database_open_api::SQLAllocHandle(SQL_HANDLE_DBC, environment, &connection) == SQL_ERROR) {
            LOG_ERR("Can't Allocate SQL Connection Handle");
        } else {
            HKEY key = nullptr;
            if (database_open_api::RegOpenKeyExA(HKEY_LOCAL_MACHINE, kRegistryPath, 0, KEY_READ, &key) == ERROR_SUCCESS) {
                DWORD type = 0;
                DWORD size = 80;
                database_open_api::RegQueryValueExA(key, "Id", nullptr, &type, reinterpret_cast<BYTE*>(g_id), &size);
                size = 80;
                database_open_api::RegQueryValueExA(key, "Password", nullptr, &type,
                                                   reinterpret_cast<BYTE*>(g_password), &size);
                database_open_api::RegCloseKey(key);
                char desKey[] = "rkakrnl";
                compat::DesKeyInit(desKey);
                g_password[compat::DesReadBlockEx(g_password, static_cast<int>(std::strlen(g_password)))] = '\0';
                if (TryConnect(connection)) {
                    database_open_api::SQLFreeHandle(SQL_HANDLE_DBC, connection);
                    return true;
                }
            }

            while (ShowLoginDialog(gui::MainWindow()) != 0) {
                if (!TryConnect(connection)) continue;
                database_open_api::SQLFreeHandle(SQL_HANDLE_DBC, connection);

                HKEY key = nullptr;
                if (database_open_api::RegCreateKeyExA(HKEY_LOCAL_MACHINE, kRegistryPath, 0, const_cast<char*>(""),
                                                      0, KEY_WRITE, nullptr, &key, nullptr) != ERROR_SUCCESS) {
                    LOG_ERR("can't create registry key");
                    break;
                }

                char encryptedPassword[80] = {};
                std::strcpy(encryptedPassword, g_password);
                char desKey[] = "rkakrnl";
                compat::DesKeyInit(desKey);
                const DWORD encryptedSize = static_cast<DWORD>(compat::DesWriteBlockEx(encryptedPassword, static_cast<int>(std::strlen(encryptedPassword))));
                // IDA 0x409925–0x409950 continues through both writes and key close regardless of their results.
                database_open_api::RegSetValueExA(key, "Id", 0, REG_SZ, reinterpret_cast<const BYTE*>(g_id),
                                                 static_cast<DWORD>(std::strlen(g_id) + 1));
                database_open_api::RegSetValueExA(key, "Password", 0, REG_BINARY,
                                                 reinterpret_cast<const BYTE*>(encryptedPassword), encryptedSize);
                database_open_api::RegCloseKey(key);
                return true;
            }
        }
    }

    if (connection != SQL_NULL_HDBC) database_open_api::SQLFreeHandle(SQL_HANDLE_DBC, connection);
    if (environment != SQL_NULL_HENV) {
        database_open_api::SQLFreeHandle(SQL_HANDLE_ENV, environment);
        g_environment = SQL_NULL_HENV;
    }
    return false;
}

#ifdef AUTHSVRT_DB_DIALOG_FIXTURE
INT_PTR CDB::ShowLoginDialogFixture(HWND owner, char (&id)[80], char (&password)[80])
{
    std::memcpy(g_id, id, sizeof(g_id));
    std::memcpy(g_password, password, sizeof(g_password));
    const INT_PTR result = ShowLoginDialog(owner);
    std::memcpy(id, g_id, sizeof(g_id));
    std::memcpy(password, g_password, sizeof(g_password));
    return result;
}
#endif

#ifdef AUTHSVRT_ODBC_FIXTURE
bool CDB::OpenFixture(const char* connectionString, bool disconnectOnClose)
{
    if (g_environment != SQL_NULL_HENV) return false;
    SQLHENV environment = SQL_NULL_HENV;
    if (!SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_ENV, SQL_NULL_HANDLE, &environment))) return false;
    g_environment = environment;
    if (!SQL_SUCCEEDED(SQLSetEnvAttr(environment, SQL_ATTR_ODBC_VERSION,
                                    reinterpret_cast<SQLPOINTER>(SQL_OV_ODBC3), 0))) {
        Close();
        return false;
    }

    {
        std::lock_guard<std::mutex> guard(g_fixtureLock);
        g_fixtureConnectionString = connectionString;
        g_fixtureDisconnectOnClose = disconnectOnClose;
    }
    SQLHDBC probe = SQL_NULL_HDBC;
    bool connected = false;
    if (SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_DBC, environment, &probe))) {
        connected = TryConnect(probe);
        if (connected && disconnectOnClose) SQLDisconnect(probe);
        SQLFreeHandle(SQL_HANDLE_DBC, probe);
    }
    if (!connected) Close();
    return connected;
}
#endif

void CDB::Close()
{
    g_poolLock.Enter();
    while (g_pool != nullptr) {
        CDBConnect* connect = g_pool;
        g_pool = g_pool->next;
        delete connect;
    }
    g_poolLock.Leave();
    const SQLHENV environment = g_environment.load();
    if (environment != SQL_NULL_HENV) {
        database_open_api::SQLFreeHandle(SQL_HANDLE_ENV, environment);
        g_environment = SQL_NULL_HENV;
    }
#ifdef AUTHSVRT_ODBC_FIXTURE
    std::lock_guard<std::mutex> guard(g_fixtureLock);
    g_fixtureConnectionString.clear();
    g_fixtureDisconnectOnClose = true;
#endif
}

CDB::CDB()
{
    connect_ = CDBConnect::Alloc();
    statement_ = connect_->statement;
    column_ = 0;
}

CDB::~CDB()
{
    SQLFreeStmt(statement_, SQL_UNBIND);
    SQLFreeStmt(statement_, SQL_CLOSE);
    SQLFreeStmt(statement_, SQL_RESET_PARAMS);
    connect_->Free();
}

bool CDB::Execute(const char* format, ...)
{
    char query[kQueryCapacity] = {};
    va_list arguments;
    va_start(arguments, format);
    const SQLRETURN result = ExecuteFormatted(statement_, format, arguments, query);
    va_end(arguments);
    if (result == SQL_SUCCESS) return true;
    LogStatementFailure(statement_, result, query, false);
    return false;
}

short CDB::ExecuteInsertUnique(const char* format, ...)
{
    char query[kQueryCapacity] = {};
    va_list arguments;
    va_start(arguments, format);
    const SQLRETURN result = ExecuteFormatted(statement_, format, arguments, query);
    va_end(arguments);
    if (result == SQL_SUCCESS) return 0;

    SQLCHAR state[6] = {};
    SQLINTEGER nativeError = 0;
    SQLCHAR message[514] = {};
    SQLSMALLINT messageLength = 0;
    const SQLRETURN diagnostic = SQLGetDiagRecA(SQL_HANDLE_STMT, statement_, 1, state, &nativeError, message, 513, &messageLength);
    if (IsDiagnosticSuccess(diagnostic)) {
        if (std::strcmp(reinterpret_cast<char*>(state), "23000") == 0) return 1;
        LOG_ERR("SQL:%s:%s:%s", query, state, message);
        if (std::strcmp(reinterpret_cast<char*>(state), "08S01") == 0) {
            LOG_ERR("SQL Disconnected");
            PostSqlDisconnect();
        }
    } else {
        LOG_ERR("SQL:%s:%d", query, static_cast<int>(result));
    }
    return -1;
}

bool CDB::ExecuteNoData(const char* format, ...)
{
    char query[kQueryCapacity] = {};
    va_list arguments;
    va_start(arguments, format);
    const SQLRETURN result = ExecuteFormatted(statement_, format, arguments, query);
    va_end(arguments);
    if (result == SQL_SUCCESS) return true;
    if (result == SQL_NO_DATA) return false;
    LogStatementFailure(statement_, result, query, false);
    return false;
}

bool CDB::Fetch()
{
    InterlockedIncrement(&s_nCount);
    const SQLRETURN result = SQLFetch(statement_);
    InterlockedDecrement(&s_nCount);
    if (IsDiagnosticSuccess(result)) return true;
    if (result == SQL_NO_DATA) return false;

    SQLCHAR state[6] = {};
    SQLINTEGER nativeError = 0;
    SQLCHAR message[514] = {};
    SQLSMALLINT messageLength = 0;
    const SQLRETURN diagnostic = SQLGetDiagRecA(SQL_HANDLE_STMT, statement_, 1, state, &nativeError, message, 513, &messageLength);
    if (IsDiagnosticSuccess(diagnostic)) LOG_ERR("SQL Fetch Error:%s:%s", state, message);
    return false;
}

void CDB::Reset()
{
    SQLFreeStmt(statement_, SQL_UNBIND);
    SQLFreeStmt(statement_, SQL_CLOSE);
    column_ = 0;
}

void CDB::BindParam(
    SQLUSMALLINT parameter,
    SQLSMALLINT parameterType,
    SQLSMALLINT valueType,
    SQLSMALLINT sqlType,
    SQLULEN columnSize,
    SQLSMALLINT scale,
    void* value,
    SQLLEN valueCapacity,
    SQLLEN* valueLength)
{
    SQLBindParameter(statement_, parameter, parameterType, valueType, sqlType, columnSize, scale, value, valueCapacity, valueLength);
}

void CDB::BindCol(SQLSMALLINT type, void* value, SQLLEN length, SQLLEN* indicator)
{
    SQLBindCol(statement_, static_cast<SQLUSMALLINT>(++column_), type, value, length, indicator);
}

void CDB::Bind(unsigned char* value)
{
    *value = 0;
    SQLBindCol(statement_, static_cast<SQLUSMALLINT>(++column_), SQL_C_UTINYINT, value, 1, &indicator_);
}

void CDB::Bind(long* value)
{
    *value = 0;
    SQLBindCol(statement_, static_cast<SQLUSMALLINT>(++column_), SQL_C_LONG, value, 4, &indicator_);
}

void CDB::Bind(char* value, int size)
{
    *value = '\0';
    SQLBindCol(statement_, static_cast<SQLUSMALLINT>(++column_), SQL_C_CHAR, value, size, &indicator_);
}

CDBConnect* CDBConnect::Alloc()
{
    g_poolLock.Enter();
    if (g_pool != nullptr) {
        CDBConnect* result = g_pool;
        g_pool = g_pool->next;
        g_poolLock.Leave();
        return result;
    }
    g_poolLock.Leave();
    return new CDBConnect;
}

void CDBConnect::Free()
{
    g_poolLock.Enter();
    next = g_pool;
    g_pool = this;
    g_poolLock.Leave();
}

CDBConnect::CDBConnect()
    : statement(SQL_NULL_HSTMT), connection(SQL_NULL_HDBC), next(nullptr)
{
    if (SQLAllocHandle(SQL_HANDLE_DBC, g_environment, &connection) == SQL_ERROR) {
        LOG_ERR("Can't Allocate SQL Connection Handle");
        return;
    }
    if (!TryConnect(connection)) {
        LOG_ERR("Can't connect to SQL");
        PostSqlDisconnect();
        SQLFreeHandle(SQL_HANDLE_DBC, connection);
        connection = SQL_NULL_HDBC;
        return;
    }
    if (SQLAllocHandle(SQL_HANDLE_STMT, connection, &statement) == SQL_ERROR) {
        LOG_ERR("Can't Allocate SQL Stmt Handle");
        SQLFreeHandle(SQL_HANDLE_DBC, connection);
        connection = SQL_NULL_HDBC;
    }
}

CDBConnect::~CDBConnect()
{
    if (statement != SQL_NULL_HSTMT) SQLFreeHandle(SQL_HANDLE_STMT, statement);
    if (connection != SQL_NULL_HDBC) {
#ifdef AUTHSVRT_ODBC_FIXTURE
        std::lock_guard<std::mutex> guard(g_fixtureLock);
        if (!g_fixtureConnectionString.empty() && g_fixtureDisconnectOnClose) SQLDisconnect(connection);
#endif
        SQLFreeHandle(SQL_HANDLE_DBC, connection);
    }
}

} } // namespace authsvrt::database
