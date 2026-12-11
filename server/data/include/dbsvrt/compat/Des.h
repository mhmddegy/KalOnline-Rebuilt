#pragma once

#include <string>

namespace dbsvrt { namespace compat {

class DesLoginCodec {
public:
    explicit DesLoginCodec(const char* password);

    std::string Decode(const std::string& encrypted) const;
    std::string Encode(const std::string& plain) const;

private:
    void EncryptBlock(const unsigned char in[8], unsigned char out[8]) const;
    void DecryptBlock(const unsigned char in[8], unsigned char out[8]) const;

    unsigned char key_[8];
};

} } // namespace dbsvrt::compat
