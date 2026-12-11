#pragma once

#include <cstddef>

namespace authsvrt { namespace database {

enum class SqlExecution {
    Execute,
    ExecuteNoData,
    ExecuteInsertUnique
};

struct SqlStatement {
    unsigned long originalAddress;
    const char* owner;
    const char* text;
    SqlExecution execution;
};

extern const SqlStatement kSqlStatements[];
extern const std::size_t kSqlStatementCount;

const SqlStatement* FindSqlStatement(unsigned long originalAddress);

} } // namespace authsvrt::database
