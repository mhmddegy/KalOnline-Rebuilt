#include "dbsvrt/config/Config.h"

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <windows.h>
#include <sstream>

namespace {

void ConfigLogErr(const char* format, const char* path, int line = 0)
{
    char message[512] = {};
    if (line) {
        std::snprintf(message, sizeof(message), format, path, line);
    } else {
        std::snprintf(message, sizeof(message), format, path);
    }
    OutputDebugStringA(message);
    OutputDebugStringA("\n");
    std::fprintf(stderr, "%s\n", message);
}

int CaseCompare(const char* left, const char* right)
{
    if (left == nullptr) left = "";
    if (right == nullptr) right = "";
    while (*left != '\0' && *right != '\0') {
        const int a = std::tolower(static_cast<unsigned char>(*left));
        const int b = std::tolower(static_cast<unsigned char>(*right));
        if (a != b) return a - b;
        ++left;
        ++right;
    }
    return std::tolower(static_cast<unsigned char>(*left)) - std::tolower(static_cast<unsigned char>(*right));
}

bool IsSymbolChar(int ch)
{
    return std::isalnum(static_cast<unsigned char>(ch)) || ch == '-';
}

} // namespace

namespace dbsvrt { namespace config {

bool CConfig::Open(const std::string& path)
{
    Close();
    if (fopen_s(&file_, path.c_str(), "rb") != 0) {
        file_ = nullptr;
    }
    if (file_ == nullptr) {
        ConfigLogErr("'%s' File open failed at CConfig::Open", path.c_str());
        return false;
    }

    line_ = 1;
    while (true) {
        Token token = GetToken();
        if (token == Token::End) break;
        if (token == Token::Newline) continue;
        if (token != Token::Variable) {
            ConfigLogErr("Invalid format %s(%d) at CConfig::Open", path.c_str(), line_);
            continue;
        }

        const std::string key = symbol_;
        token = GetToken();
        if (token != Token::Equal) {
            ConfigLogErr("Invalid format %s(%d) at CConfig::Open", path.c_str(), line_);
            while (token != Token::Newline && token != Token::End) token = GetToken();
            continue;
        }

        token = GetToken();
        Value value;
        if (token == Token::Variable || token == Token::String) {
            value.text = symbol_;
        } else if (token == Token::Open) {
            value = GetList();
            if (value.errorToken != Token::End) {
                ConfigLogErr("Invalid format %s(%d) at CConfig::Open", path.c_str(), line_);
                while (token != Token::Newline && token != Token::End) token = GetToken();
                continue;
            }
        } else {
            ConfigLogErr("Invalid format %s(%d) at CConfig::Open", path.c_str(), line_);
            while (token != Token::Newline && token != Token::End) token = GetToken();
            continue;
        }

        if (Find(key.c_str()) != nullptr) {
            ConfigLogErr("Duplicate key %s(%d) at CConfig::Open", path.c_str(), line_);
            while (token != Token::Newline && token != Token::End) token = GetToken();
            continue;
        }

        Entry entry;
        entry.key = key;
        entry.value = value;
        entries_.push_back(entry);
    }

    Close();
    return true;
}

void CConfig::Close()
{
    if (file_ != nullptr) {
        std::fclose(file_);
        file_ = nullptr;
    }
}

const char* CConfig::Get(const char* key, const char* defaultValue) const
{
    const Entry* entry = Find(key);
    if (entry == nullptr) return defaultValue;
    entry->cache = ValueToText(entry->value);
    return entry->cache.c_str();
}

int CConfig::GetInteger(const char* key, int defaultValue) const
{
    const Entry* entry = Find(key);
    if (entry == nullptr) return defaultValue;
    entry->cache = ValueToText(entry->value);
    return std::atoi(entry->cache.c_str());
}

bool CConfig::GetBool(const char* key, bool defaultValue) const
{
    const Entry* entry = Find(key);
    if (entry == nullptr) return defaultValue;
    entry->cache = ValueToText(entry->value);
    if (entry->cache.empty()) return defaultValue;
    return CaseCompare(entry->cache.c_str(), "1") == 0
        || CaseCompare(entry->cache.c_str(), "yes") == 0
        || CaseCompare(entry->cache.c_str(), "true") == 0;
}

bool CConfig::GetListValues(const char* key, std::vector<std::vector<std::string> >& values) const
{
    values.clear();
    const Entry* entry = Find(key);
    if (entry == nullptr || !entry->value.list) return false;
    AppendListValues(entry->value, values);
    return true;
}

int CConfig::GetTimeStamp()
{
    HMODULE module = GetModuleHandleA(nullptr);
    if (module == nullptr) return static_cast<int>(std::time(nullptr));
    const unsigned char* image = reinterpret_cast<const unsigned char*>(module);
    const IMAGE_DOS_HEADER* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(image);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return static_cast<int>(std::time(nullptr));
    const IMAGE_NT_HEADERS* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(image + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return static_cast<int>(std::time(nullptr));
    return static_cast<int>(nt->FileHeader.TimeDateStamp);
}

CConfig::Token CConfig::GetToken()
{
    while (true) {
        const int ch = std::fgetc(file_);
        switch (ch) {
        case EOF:
            return Token::End;
        case '\t':
        case '\r':
        case ' ':
            continue;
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
        case '=':
            return Token::Equal;
        case ',':
            return Token::Comma;
        case ':':
            return Token::Colon;
        case '(':
            return Token::Open;
        case ')':
            return Token::Close;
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
                    if (after == EOF) return Token::String;
                    if (after == quote) {
                        symbol_.push_back(static_cast<char>(quote));
                        continue;
                    }
                    std::ungetc(after, file_);
                    return Token::String;
                }
                symbol_.push_back(static_cast<char>(next));
            }
        }
        default:
            if (IsSymbolChar(ch)) {
                symbol_.clear();
                symbol_.push_back(static_cast<char>(ch));
                while (true) {
                    const int next = std::fgetc(file_);
                    if (next == EOF) break;
                    if (!std::isalnum(static_cast<unsigned char>(next))) {
                        std::ungetc(next, file_);
                        break;
                    }
                    symbol_.push_back(static_cast<char>(next));
                }
                return Token::Variable;
            }
            return Token::Error;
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
        value.text = symbol_;
    } else if (token == Token::Open) {
        value = GetList();
    } else {
        token_ = token;
        value.errorToken = token;
    }
    return value;
}

CConfig::Value CConfig::GetList()
{
    Value head = GetValue();
    if (head.errorToken != Token::End) {
        if (token_ == Token::Close) {
            Value empty;
            empty.list = true;
            return empty;
        }
        Value error;
        error.errorToken = token_;
        return error;
    }

    Value tail = GetList();
    if (tail.errorToken != Token::End) return tail;

    Value result;
    result.list = true;
    result.items.reserve(tail.items.size() + 1);
    result.items.push_back(head);
    result.items.insert(result.items.end(), tail.items.begin(), tail.items.end());
    return result;
}

const CConfig::Entry* CConfig::Find(const char* key) const
{
    for (std::vector<Entry>::const_iterator it = entries_.begin(); it != entries_.end(); ++it) {
        if (CaseCompare(it->key.c_str(), key) == 0) return &*it;
    }
    return nullptr;
}

std::string CConfig::ValueToText(const Value& value)
{
    if (!value.list) return value.text;

    std::string text;
    for (std::vector<Value>::const_iterator it = value.items.begin(); it != value.items.end(); ++it) {
        if (!text.empty()) text.push_back(' ');
        if (it->list) {
            text.push_back('(');
            text += ValueToText(*it);
            text.push_back(')');
        } else {
            text += it->text;
        }
    }
    return text;
}

void CConfig::AppendListValues(const Value& value, std::vector<std::vector<std::string> >& values)
{
    if (!value.list) return;
    for (std::vector<Value>::const_iterator it = value.items.begin(); it != value.items.end(); ++it) {
        if (it->list) {
            std::vector<std::string> row;
            AppendScalarValues(*it, row);
            values.push_back(row);
        } else {
            std::vector<std::string> row;
            row.push_back(it->text);
            values.push_back(row);
        }
    }
}

void CConfig::AppendScalarValues(const Value& value, std::vector<std::string>& values)
{
    if (!value.list) {
        values.push_back(value.text);
        return;
    }
    for (std::vector<Value>::const_iterator it = value.items.begin(); it != value.items.end(); ++it) {
        AppendScalarValues(*it, values);
    }
}

} } // namespace dbsvrt::config
