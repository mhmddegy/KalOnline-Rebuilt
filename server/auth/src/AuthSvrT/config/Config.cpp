#include "authsvrt/config/Config.h"
#include "authsvrt/system/Log.h"

#include <cctype>
#include <cstdlib>
#include <cstring>
#include <utility>
#include <windows.h>

namespace {

bool IsSymbolStart(int ch)
{
    return std::isalnum(static_cast<unsigned char>(ch)) != 0 || ch == '-';
}

} // namespace

namespace authsvrt { namespace config {

using system::LOG_ERR;

CConfig::CConfig()
    : file_(nullptr), line_(1)
{
}

CConfig::~CConfig()
{
    Close();
}

bool CConfig::Open(const char* path)
{
    file_ = std::fopen(path, "rb");
    if (file_ == nullptr) {
        LOG_ERR("'%s' File open failed at CConfig::Open", path);
        return false;
    }

    line_ = 1;
    while (true) {
        Token token = GetToken();
        if (token == Token::End) break;
        if (token == Token::Newline) continue;
        if (token != Token::Variable) {
            LOG_ERR("Invalid format %s(%d) at CConfig::Open", path, line_);
            continue;
        }

        const std::string key(symbol_);
        token = GetToken();
        if (token != Token::Equal) {
            LOG_ERR("Invalid format %s(%d) at CConfig::Open", path, line_);
            ConsumeLine(token);
            continue;
        }

        token = GetToken();
        Value value;
        if (token == Token::Variable || token == Token::String) {
            value.text = symbol_.c_str();
        } else if (token == Token::Open) {
            value = GetList();
            if (value.errorToken != Token::None) {
                token = value.errorToken;
                LOG_ERR("Invalid format %s(%d) at CConfig::Open", path, line_);
                ConsumeLine(token);
                continue;
            }
        } else {
            LOG_ERR("Invalid format %s(%d) at CConfig::Open", path, line_);
            ConsumeLine(token);
            continue;
        }

        if (Find(key.c_str()) != nullptr) {
            LOG_ERR("Duplicate key %s(%d) at CConfig::Open", path, line_);
            ConsumeLine(token);
            continue;
        }

        Entry entry;
        entry.key = key;
        entry.value = value;
        entries_.push_back(entry);
        ConsumeLine(token);
    }

    std::fclose(file_);
    file_ = nullptr;
    return true;
}

void CConfig::Close()
{
    if (file_ != nullptr) {
        std::fclose(file_);
        file_ = nullptr;
    }
    entries_.clear();
}

const char* CConfig::Get(const char* key) const
{
    return Get(key, "");
}

const char* CConfig::Get(const char* key, const char* defaultValue) const
{
    const Entry* entry = Find(key);
    if (entry == nullptr) return defaultValue;
    return entry->value.list ? "" : entry->value.text.c_str();
}

int CConfig::GetInt(const char* key) const
{
    return GetInt(key, 0);
}

int CConfig::GetInt(const char* key, int defaultValue) const
{
    const Entry* entry = Find(key);
    if (entry == nullptr) return defaultValue;
    if (entry->value.list) return 0;
    return static_cast<int>(std::strtol(entry->value.text.c_str(), nullptr, 0));
}

bool CConfig::GetBool(const char* key) const
{
    const char* value = Get(key);
    return _stricmp(value, "1") == 0 || _stricmp(value, "yes") == 0 || _stricmp(value, "true") == 0;
}

bool CConfig::GetBool(const char* key, bool defaultValue) const
{
    const char* value = Get(key);
    if (*value == '\0') return defaultValue;
    return _stricmp(value, "1") == 0 || _stricmp(value, "yes") == 0 || _stricmp(value, "true") == 0;
}

bool CConfig::GetListValues(const char* key, std::vector<std::vector<std::string> >& values) const
{
    values.clear();
    const Entry* entry = Find(key);
    if (entry == nullptr || !entry->value.list) return false;
    for (const auto& value : entry->value.items) {
        values.emplace_back();
        AppendScalarValues(value, values.back());
    }
    return true;
}

bool CConfig::GetListRows(const char* key, std::vector<std::vector<std::string> >& values) const
{
    values.clear();
    const Entry* entry = Find(key);
    if (entry == nullptr) return false;
    if (!entry->value.list) {
        // A scalar is non-nil but popping it produces one nil row.
        values.emplace_back();
        return true;
    }
    values.reserve(entry->value.items.size());
    for (const auto& value : entry->value.items) {
        values.emplace_back();
        auto& row = values.back();
        row.reserve(value.items.size());
        for (const auto& item : value.items) {
            row.push_back(item.list ? "" : item.text);
        }
    }
    return true;
}

long CConfig::GetTimeStamp()
{
    HMODULE module = GetModuleHandleA(nullptr);
    if (module == nullptr) return 0;
    const unsigned char* image = reinterpret_cast<const unsigned char*>(module);
    const IMAGE_DOS_HEADER* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(image);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return 0;
    const IMAGE_NT_HEADERS* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(image + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return 0;
    return static_cast<long>(nt->FileHeader.TimeDateStamp);
}

CConfig::Token CConfig::GetToken()
{
    while (true) {
        const int ch = std::fgetc(file_);
        switch (ch) {
        case EOF: return Token::End;
        case '\t':
        case '\r':
        case ' ': continue;
        case '\n':
            ++line_;
            return Token::Newline;
        case ';': {
            int next = EOF;
            do {
                next = std::fgetc(file_);
                if (next == EOF) return Token::End;
            } while (next != '\n');
            ++line_;
            return Token::Newline;
        }
        case '=': return Token::Equal;
        case ',': return Token::Comma;
        case ':': return Token::Colon;
        case '(': return Token::Open;
        case ')': return Token::Close;
        case '"':
        case '\'': {
            const int quote = ch;
            symbol_.clear();
            while (true) {
                const int next = std::fgetc(file_);
                if (next == EOF) return Token::End;
                if (next == '\n') {
                    ++line_;
                    return Token::Newline;
                }
                if (next == '\r') continue;
                if (next == quote) {
                    const int after = std::fgetc(file_);
                    if (after == quote) {
                        symbol_.push_back(static_cast<char>(quote));
                        continue;
                    }
                    if (after != EOF) std::ungetc(after, file_);
                    return Token::String;
                }
                symbol_.push_back(static_cast<char>(next));
            }
        }
        default:
            if (!IsSymbolStart(ch)) return Token::Error;
            symbol_.assign(1, static_cast<char>(ch));
            while (true) {
                const int next = std::fgetc(file_);
                if (next == EOF) break;
                if (std::isalnum(static_cast<unsigned char>(next)) == 0) {
                    std::ungetc(next, file_);
                    break;
                }
                symbol_.push_back(static_cast<char>(next));
            }
            return Token::Variable;
        }
    }
}

CConfig::Value CConfig::GetValue()
{
    Token token = Token::End;
    do {
        token = GetToken();
    } while (token == Token::Newline);

    Value value;
    if (token == Token::Variable || token == Token::String) {
        value.text = symbol_.c_str();
    } else if (token == Token::Open) {
        value = GetList();
    } else {
        value.errorToken = token;
    }
    return value;
}

CConfig::Value CConfig::GetList()
{
    Value result;
    result.list = true;
    for (;;) {
        auto item = GetValue();
        if (item.errorToken == Token::Close) return result;
        if (item.errorToken != Token::None) return item;
        result.items.push_back(std::move(item));
    }
}

const CConfig::Entry* CConfig::Find(const char* key) const
{
    for (std::vector<Entry>::const_iterator it = entries_.begin(); it != entries_.end(); ++it) {
        if (_stricmp(it->key.c_str(), key) == 0) return &*it;
    }
    return nullptr;
}

void CConfig::AppendScalarValues(const Value& value, std::vector<std::string>& values)
{
    if (!value.list) {
        values.push_back(value.text);
        return;
    }
    for (const auto& item : value.items) AppendScalarValues(item, values);
}

void CConfig::ConsumeLine(Token token)
{
    while (token != Token::Newline && token != Token::End) token = GetToken();
}

} } // namespace authsvrt::config
