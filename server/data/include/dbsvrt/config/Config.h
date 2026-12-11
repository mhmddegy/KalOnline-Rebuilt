#pragma once

#include <cstdio>
#include <string>
#include <vector>

namespace dbsvrt { namespace config {

class CConfig {
public:
    bool Open(const std::string& path);
    void Close();
    const char* Get(const char* key, const char* defaultValue = "") const;
    int GetInteger(const char* key, int defaultValue = 0) const;
    bool GetBool(const char* key, bool defaultValue = false) const;
    bool GetListValues(const char* key, std::vector<std::vector<std::string> >& values) const;
    static int GetTimeStamp();

private:
    enum class Token {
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
        Token errorToken = Token::End;
        std::string text;
        std::vector<Value> items;
    };

    struct Entry {
        std::string key;
        Value value;
        mutable std::string cache;
    };

    Token GetToken();
    Value GetValue();
    Value GetList();
    const Entry* Find(const char* key) const;
    static std::string ValueToText(const Value& value);
    static void AppendListValues(const Value& value, std::vector<std::vector<std::string> >& values);
    static void AppendScalarValues(const Value& value, std::vector<std::string>& values);

    std::vector<Entry> entries_;
    std::FILE* file_ = nullptr;
    int line_ = 1;
    Token token_ = Token::End;
    std::string symbol_;
};

} } // namespace dbsvrt::config
