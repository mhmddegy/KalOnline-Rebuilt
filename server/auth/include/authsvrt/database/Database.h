#pragma once

#include <windows.h>
#include <sqlext.h>
#include <cstddef>

namespace authsvrt { namespace database {

class CDBConnect {
public:
    static CDBConnect* Alloc();
    void Free();

    CDBConnect();
    ~CDBConnect();

    SQLHSTMT statement;
    SQLHDBC connection;
    CDBConnect* next;
};

class CDB {
public:
    static bool Open(const char* server);
#ifdef AUTHSVRT_DB_DIALOG_FIXTURE
    static INT_PTR ShowLoginDialogFixture(HWND owner, char (&id)[80], char (&password)[80]);
#endif
#ifdef AUTHSVRT_ODBC_FIXTURE
    static bool OpenFixture(const char* connectionString, bool disconnectOnClose = true);
#endif
    static void Close();
    static volatile LONG s_nCount;
    static constexpr std::size_t kQueryCapacity = 1024;

    CDB();
    ~CDB();

    bool Execute(const char* format, ...);
    short ExecuteInsertUnique(const char* format, ...);
    bool ExecuteNoData(const char* format, ...);
    bool Fetch();
    void Reset();

    void BindParam(
        SQLUSMALLINT parameter,
        SQLSMALLINT parameterType,
        SQLSMALLINT valueType,
        SQLSMALLINT sqlType,
        SQLULEN columnSize,
        SQLSMALLINT scale,
        void* value,
        SQLLEN valueCapacity,
        SQLLEN* valueLength);
    void BindCol(SQLSMALLINT type, void* value, SQLLEN length, SQLLEN* indicator);
    void Bind(unsigned char* value);
    void Bind(long* value);
    void Bind(char* value, int size);

private:
    SQLHSTMT statement_;
    SQLLEN indicator_;
    CDBConnect* connect_;
    int column_;
};

} } // namespace authsvrt::database
