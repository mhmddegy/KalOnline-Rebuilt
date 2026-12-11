#pragma once

#include <string>

namespace dbsvrt { namespace system {

struct DbLoginCredentials {
    std::string user;
    std::string password;
    bool passwordIsEncrypted;
};

class Registry {
public:
    bool ReadDbLoginCredentials(DbLoginCredentials* credentials) const;
    bool WriteDbLoginCredentials(const DbLoginCredentials& credentials) const;
};

} } // namespace dbsvrt::system
