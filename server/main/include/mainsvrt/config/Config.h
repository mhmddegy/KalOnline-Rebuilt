#pragma once

#include <cstdio>
#include <string>
#include <vector>

namespace mainsvrt {

class CLog;

class CConfig {
public:
    bool Open(const char* path, CLog& log);
    const char* Get(const char* key, const char* defaultValue = "") const;
    int GetInt(const char* key, int defaultValue = 0) const;
    static long GetTimeStamp();

protected:
    enum class Token { End, Variable, String, Newline, Equal, Comma, Colon, Open, Close, Error };

    Token ReadToken(std::FILE* file);
    void ConsumeLine(std::FILE* file, Token token);
    std::string symbol_;
    int line_ = 1;

private:
    struct Entry {
        std::string key;
        std::string text;
    };

    Token ReadQuoted(std::FILE* file, int quote);
    Token ReadList(std::FILE* file);
    const Entry* Find(const char* key) const;

    std::vector<Entry> entries_;
};

} // namespace mainsvrt
