#include "mainsvrt/config/Config.h"
#include "mainsvrt/system/Log.h"

#include <cctype>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <utility>

namespace mainsvrt {

bool CConfig::Open(const char* path, CLog& log)
{
    std::FILE* opened = nullptr;
    if (fopen_s(&opened, path, "rb") != 0) {
        log.Add(CLog::Error, "'%s' File open failed at CConfig::Open", path);
        return false;
    }

    const std::unique_ptr<std::FILE, decltype(&std::fclose)> file(opened, std::fclose);
    entries_.clear();
    line_ = 1;
    for (Token token = ReadToken(opened); token != Token::End; token = ReadToken(opened)) {
        if (token == Token::Newline) {
            continue;
        }
        if (token != Token::Variable) {
            log.Add(CLog::Error, "Invalid format %s(%d) at CConfig::Open", path, line_);
            continue;
        }

        Entry entry;
        entry.key = symbol_.c_str();
        token = ReadToken(opened);
        bool accepted = false;
        if (token == Token::Equal) {
            token = ReadToken(opened);
            if (token == Token::Variable || token == Token::String) {
                entry.text = symbol_.c_str();
                accepted = true;
            } else if (token == Token::Open) {
                token = ReadList(opened);
                accepted = token == Token::Close || token == Token::End;
            }
        }

        if (!accepted) {
            log.Add(CLog::Error, "Invalid format %s(%d) at CConfig::Open", path, line_);
        } else if (Find(entry.key.c_str())) {
            log.Add(CLog::Error, "Duplicate key %s(%d) at CConfig::Open", path, line_);
        } else {
            entries_.push_back(std::move(entry));
        }
        ConsumeLine(opened, token);
    }
    return true;
}

const char* CConfig::Get(const char* key, const char* defaultValue) const
{
    const Entry* entry = Find(key);
    return entry ? entry->text.c_str() : defaultValue;
}

int CConfig::GetInt(const char* key, int defaultValue) const
{
    const Entry* entry = Find(key);
    return entry ? std::strtol(entry->text.c_str(), nullptr, 0) : defaultValue;
}

long CConfig::GetTimeStamp()
{
    const auto* image = reinterpret_cast<const unsigned char*>(GetModuleHandleA(nullptr));
    if (!image) {
        return 0;
    }
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(image);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) {
        return 0;
    }
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS32*>(image + dos->e_lfanew);
    return nt->Signature == IMAGE_NT_SIGNATURE ? static_cast<long>(nt->FileHeader.TimeDateStamp) : 0;
}

CConfig::Token CConfig::ReadToken(std::FILE* file)
{
    for (;;) {
        const int ch = std::fgetc(file);
        switch (ch) {
        case EOF: return Token::End;
        case '\r':
        case '\t':
        case ' ': continue;
        case '\n': ++line_; return Token::Newline;
        case '=': return Token::Equal;
        case ',': return Token::Comma;
        case ':': return Token::Colon;
        case '(': return Token::Open;
        case ')': return Token::Close;
        case '"':
        case '\'': return ReadQuoted(file, ch);
        case ';': {
            int next;
            do {
                next = std::fgetc(file);
            } while (next != EOF && next != '\n');
            if (next == EOF) {
                return Token::End;
            }
            ++line_;
            return Token::Newline;
        }
        default: {
            if (!std::isalnum(ch) && ch != '-') {
                return Token::Error;
            }
            symbol_.assign(1, static_cast<char>(ch));
            int next = std::fgetc(file);
            while (std::isalnum(next)) {
                symbol_.push_back(static_cast<char>(next));
                next = std::fgetc(file);
            }
            if (next != EOF) {
                std::ungetc(next, file);
            }
            return Token::Variable;
        }
        }
    }
}

CConfig::Token CConfig::ReadQuoted(std::FILE* file, int quote)
{
    symbol_.clear();
    for (;;) {
        int ch = std::fgetc(file);
        if (ch == EOF) {
            return Token::End;
        }
        if (ch == '\n') {
            ++line_;
            return Token::Newline;
        }
        if (ch == '\r') {
            continue;
        }
        if (ch == quote) {
            const int next = std::fgetc(file);
            if (next != quote) {
                if (next != EOF) {
                    std::ungetc(next, file);
                }
                return Token::String;
            }
        }
        symbol_.push_back(static_cast<char>(ch));
    }
}

CConfig::Token CConfig::ReadList(std::FILE* file)
{
    for (Token token = ReadToken(file); ; token = ReadToken(file)) {
        switch (token) {
        case Token::Newline:
        case Token::Variable:
        case Token::String:
            continue;
        case Token::Open: {
            const Token nested = ReadList(file);
            if (nested == Token::Close) {
                continue;
            }
            return nested;
        }
        default:
            return token;
        }
    }
}

void CConfig::ConsumeLine(std::FILE* file, Token token)
{
    while (token != Token::Newline && token != Token::End) {
        token = ReadToken(file);
    }
}

const CConfig::Entry* CConfig::Find(const char* key) const
{
    for (const Entry& entry : entries_) {
        if (_stricmp(entry.key.c_str(), key) == 0) {
            return &entry;
        }
    }
    return nullptr;
}

} // namespace mainsvrt
