#pragma once

#include <cstdio>
#include <string>
#include <vector>

namespace authsvrt { namespace config {

class CConfig {
public:
    CConfig();
    ~CConfig();

    bool Open(const char* path);
    void Close();

    const char* Get(const char* key) const;
    const char* Get(const char* key, const char* defaultValue) const;
    int GetInt(const char* key) const;
    int GetInt(const char* key, int defaultValue) const;
    bool GetBool(const char* key) const;
    bool GetBool(const char* key, bool defaultValue) const;
    bool GetListValues(const char* key, std::vector<std::vector<std::string> >& values) const;
    // Preserve immediate row fields for callers that use native list-pop semantics.
    bool GetListRows(const char* key, std::vector<std::vector<std::string> >& values) const;

    static long GetTimeStamp();

private:
    enum class Token {
        None = -1,
        End = 0,
        Variable = 1,
        String = 2,
        Newline = 3,
        Equal = 4,
        Comma = 5,
        Colon = 6,
        Open = 7,
        Close = 8,
        Error = 9,
    };

    struct Value {
        bool list = false;
        Token errorToken = Token::None;
        std::string text;
        std::vector<Value> items;
    };

    struct Entry {
        std::string key;
        Value value;
    };

    Token GetToken();
    Value GetValue();
    Value GetList();
    const Entry* Find(const char* key) const;
    static void AppendScalarValues(const Value& value, std::vector<std::string>& values);
    void ConsumeLine(Token token);

    std::vector<Entry> entries_;
    std::FILE* file_;
    int line_;
    std::string symbol_;
};

} } // namespace authsvrt::config
