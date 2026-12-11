#include "dbsvrt/system/Registry.h"

#include "dbsvrt/compat/Des.h"
#include "dbsvrt/compat/Types.h"

namespace {

constexpr const char* kDbLoginKey = "Software\\Inixsoft\\KALServer\\DBLogin";

bool ReadStringValue(HKEY key, const char* name, std::string* value)
{
    char buffer[80] = {};
    DWORD type = REG_SZ;
    DWORD size = sizeof(buffer);
    if (RegQueryValueExA(key, name, nullptr, &type, reinterpret_cast<LPBYTE>(buffer), &size) != ERROR_SUCCESS) {
        return false;
    }
    *value = buffer;
    return true;
}

bool ReadPasswordValue(HKEY key, std::string* value, bool* encrypted)
{
    BYTE buffer[80] = {};
    DWORD type = REG_BINARY;
    DWORD size = sizeof(buffer);
    if (RegQueryValueExA(key, "Password", nullptr, &type, buffer, &size) != ERROR_SUCCESS) {
        return false;
    }

    *encrypted = type == REG_BINARY;
    std::size_t length = 0;
    while (length < size && buffer[length] != 0) {
        ++length;
    }
    value->assign(reinterpret_cast<const char*>(buffer), reinterpret_cast<const char*>(buffer + length));
    return true;
}

bool ReadDbLoginCredentialsFromRoot(HKEY root, dbsvrt::system::DbLoginCredentials* credentials)
{
    HKEY key = nullptr;
    if (RegOpenKeyExA(root, kDbLoginKey, 0, KEY_READ, &key) != ERROR_SUCCESS) {
        return false;
    }

    const bool ok =
        ReadStringValue(key, "Id", &credentials->user) &&
        ReadPasswordValue(key, &credentials->password, &credentials->passwordIsEncrypted);
    RegCloseKey(key);
    if (!ok) {
        return false;
    }

    if (credentials->passwordIsEncrypted) {
        dbsvrt::compat::DesLoginCodec codec("rkakrnl");
        credentials->password = codec.Decode(credentials->password);
        credentials->passwordIsEncrypted = false;
        return !credentials->password.empty();
    }
    return true;
}

bool WriteDbLoginCredentialsToRoot(HKEY root, const dbsvrt::system::DbLoginCredentials& credentials)
{
    HKEY key = nullptr;
    DWORD disposition = 0;
    if (RegCreateKeyExA(root, kDbLoginKey, 0, nullptr, 0, KEY_WRITE, nullptr, &key, &disposition) != ERROR_SUCCESS) {
        return false;
    }

    RegSetValueExA(key, "Id", 0, REG_SZ, reinterpret_cast<const BYTE*>(credentials.user.c_str()), static_cast<DWORD>(credentials.user.size() + 1));
    RegSetValueExA(
        key,
        "Password",
        0,
        credentials.passwordIsEncrypted ? REG_BINARY : REG_SZ,
        reinterpret_cast<const BYTE*>(credentials.password.data()),
        static_cast<DWORD>(credentials.password.size() + (credentials.passwordIsEncrypted ? 0 : 1)));
    RegCloseKey(key);
    return true;
}

} // namespace

namespace dbsvrt { namespace system {

bool Registry::ReadDbLoginCredentials(DbLoginCredentials* credentials) const
{
    if (credentials == nullptr) return false;

    credentials->user.clear();
    credentials->password.clear();
    credentials->passwordIsEncrypted = false;

    if (ReadDbLoginCredentialsFromRoot(HKEY_CURRENT_USER, credentials)) return true;

    credentials->user.clear();
    credentials->password.clear();
    credentials->passwordIsEncrypted = false;
    return ReadDbLoginCredentialsFromRoot(HKEY_LOCAL_MACHINE, credentials);
}

bool Registry::WriteDbLoginCredentials(const DbLoginCredentials& credentials) const
{
    DbLoginCredentials stored = credentials;
    if (!stored.passwordIsEncrypted) {
        compat::DesLoginCodec codec("rkakrnl");
        stored.password = codec.Encode(stored.password);
        stored.passwordIsEncrypted = true;
    }

    if (WriteDbLoginCredentialsToRoot(HKEY_LOCAL_MACHINE, stored)) return true;
    return WriteDbLoginCredentialsToRoot(HKEY_CURRENT_USER, stored);
}

} } // namespace dbsvrt::system
