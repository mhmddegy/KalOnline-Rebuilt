#include "dbsvrt/compat/Des.h"

#include <algorithm>
#include <cstring>
#include <vector>

namespace {

const int kInitialPermutation[64] = {
    58, 50, 42, 34, 26, 18, 10, 2, 60, 52, 44, 36, 28, 20, 12, 4,
    62, 54, 46, 38, 30, 22, 14, 6, 64, 56, 48, 40, 32, 24, 16, 8,
    57, 49, 41, 33, 25, 17, 9, 1, 59, 51, 43, 35, 27, 19, 11, 3,
    61, 53, 45, 37, 29, 21, 13, 5, 63, 55, 47, 39, 31, 23, 15, 7
};

const int kFinalPermutation[64] = {
    40, 8, 48, 16, 56, 24, 64, 32, 39, 7, 47, 15, 55, 23, 63, 31,
    38, 6, 46, 14, 54, 22, 62, 30, 37, 5, 45, 13, 53, 21, 61, 29,
    36, 4, 44, 12, 52, 20, 60, 28, 35, 3, 43, 11, 51, 19, 59, 27,
    34, 2, 42, 10, 50, 18, 58, 26, 33, 1, 41, 9, 49, 17, 57, 25
};

const int kExpansion[48] = {
    32, 1, 2, 3, 4, 5, 4, 5, 6, 7, 8, 9,
    8, 9, 10, 11, 12, 13, 12, 13, 14, 15, 16, 17,
    16, 17, 18, 19, 20, 21, 20, 21, 22, 23, 24, 25,
    24, 25, 26, 27, 28, 29, 28, 29, 30, 31, 32, 1
};

const int kPermutation[32] = {
    16, 7, 20, 21, 29, 12, 28, 17, 1, 15, 23, 26, 5, 18, 31, 10,
    2, 8, 24, 14, 32, 27, 3, 9, 19, 13, 30, 6, 22, 11, 4, 25
};

const int kPermutedChoice1[56] = {
    57, 49, 41, 33, 25, 17, 9, 1, 58, 50, 42, 34, 26, 18,
    10, 2, 59, 51, 43, 35, 27, 19, 11, 3, 60, 52, 44, 36,
    63, 55, 47, 39, 31, 23, 15, 7, 62, 54, 46, 38, 30, 22,
    14, 6, 61, 53, 45, 37, 29, 21, 13, 5, 28, 20, 12, 4
};

const int kPermutedChoice2[48] = {
    14, 17, 11, 24, 1, 5, 3, 28, 15, 6, 21, 10,
    23, 19, 12, 4, 26, 8, 16, 7, 27, 20, 13, 2,
    41, 52, 31, 37, 47, 55, 30, 40, 51, 45, 33, 48,
    44, 49, 39, 56, 34, 53, 46, 42, 50, 36, 29, 32
};

const int kRotations[16] = {
    1, 1, 2, 2, 2, 2, 2, 2, 1, 2, 2, 2, 2, 2, 2, 1
};

const unsigned char kSBox[8][64] = {
    {14,4,13,1,2,15,11,8,3,10,6,12,5,9,0,7,0,15,7,4,14,2,13,1,10,6,12,11,9,5,3,8,4,1,14,8,13,6,2,11,15,12,9,7,3,10,5,0,15,12,8,2,4,9,1,7,5,11,3,14,10,0,6,13},
    {15,1,8,14,6,11,3,4,9,7,2,13,12,0,5,10,3,13,4,7,15,2,8,14,12,0,1,10,6,9,11,5,0,14,7,11,10,4,13,1,5,8,12,6,9,3,2,15,13,8,10,1,3,15,4,2,11,6,7,12,0,5,14,9},
    {10,0,9,14,6,3,15,5,1,13,12,7,11,4,2,8,13,7,0,9,3,4,6,10,2,8,5,14,12,11,15,1,13,6,4,9,8,15,3,0,11,1,2,12,5,10,14,7,1,10,13,0,6,9,8,7,4,15,14,3,11,5,2,12},
    {7,13,14,3,0,6,9,10,1,2,8,5,11,12,4,15,13,8,11,5,6,15,0,3,4,7,2,12,1,10,14,9,10,6,9,0,12,11,7,13,15,1,3,14,5,2,8,4,3,15,0,6,10,1,13,8,9,4,5,11,12,7,2,14},
    {2,12,4,1,7,10,11,6,8,5,3,15,13,0,14,9,14,11,2,12,4,7,13,1,5,0,15,10,3,9,8,6,4,2,1,11,10,13,7,8,15,9,12,5,6,3,0,14,11,8,12,7,1,14,2,13,6,15,0,9,10,4,5,3},
    {12,1,10,15,9,2,6,8,0,13,3,4,14,7,5,11,10,15,4,2,7,12,9,5,6,1,13,14,0,11,3,8,9,14,15,5,2,8,12,3,7,0,4,10,1,13,11,6,4,3,2,12,9,5,15,10,11,14,1,7,6,0,8,13},
    {4,11,2,14,15,0,8,13,3,12,9,7,5,10,6,1,13,0,11,7,4,9,1,10,14,3,5,12,2,15,8,6,1,4,11,13,12,3,7,14,10,15,6,8,0,5,9,2,6,11,13,8,1,4,10,7,9,5,0,15,14,2,3,12},
    {13,2,8,4,6,15,11,1,10,9,3,14,5,0,12,7,1,15,13,8,10,3,7,4,12,5,6,11,0,14,9,2,7,11,4,1,9,12,14,2,0,6,10,13,15,3,5,8,2,1,14,7,4,10,8,13,15,12,9,0,3,5,6,11}
};

unsigned long long ReadBlock(const unsigned char block[8])
{
    unsigned long long value = 0;
    for (int i = 0; i < 8; ++i) value = (value << 8) | block[i];
    return value;
}

void WriteBlock(unsigned long long value, unsigned char block[8])
{
    for (int i = 7; i >= 0; --i) {
        block[i] = static_cast<unsigned char>(value & 0xff);
        value >>= 8;
    }
}

unsigned long long Permute(unsigned long long input, const int* table, int count, int inputBits)
{
    unsigned long long output = 0;
    for (int i = 0; i < count; ++i) {
        output <<= 1;
        output |= (input >> (inputBits - table[i])) & 1;
    }
    return output;
}

unsigned int RotateLeft28(unsigned int value, int count)
{
    return ((value << count) | (value >> (28 - count))) & 0x0fffffff;
}

void BuildSubKeys(const unsigned char key[8], unsigned long long subKeys[16])
{
    const unsigned long long keyValue = ReadBlock(key);
    const unsigned long long pc1 = Permute(keyValue, kPermutedChoice1, 56, 64);
    unsigned int c = static_cast<unsigned int>((pc1 >> 28) & 0x0fffffff);
    unsigned int d = static_cast<unsigned int>(pc1 & 0x0fffffff);
    for (int round = 0; round < 16; ++round) {
        c = RotateLeft28(c, kRotations[round]);
        d = RotateLeft28(d, kRotations[round]);
        subKeys[round] = Permute((static_cast<unsigned long long>(c) << 28) | d, kPermutedChoice2, 48, 56);
    }
}

unsigned int Feistel(unsigned int right, unsigned long long subKey)
{
    const unsigned long long expanded = Permute(right, kExpansion, 48, 32) ^ subKey;
    unsigned int sOut = 0;
    for (int box = 0; box < 8; ++box) {
        const unsigned char six = static_cast<unsigned char>((expanded >> (42 - 6 * box)) & 0x3f);
        const int row = ((six & 0x20) >> 4) | (six & 1);
        const int col = (six >> 1) & 0x0f;
        sOut = (sOut << 4) | kSBox[box][row * 16 + col];
    }
    return static_cast<unsigned int>(Permute(sOut, kPermutation, 32, 32));
}

void DesBlock(const unsigned char key[8], const unsigned char in[8], unsigned char out[8], bool decrypt)
{
    unsigned long long subKeys[16] = {};
    BuildSubKeys(key, subKeys);

    const unsigned long long ip = Permute(ReadBlock(in), kInitialPermutation, 64, 64);
    unsigned int left = static_cast<unsigned int>((ip >> 32) & 0xffffffff);
    unsigned int right = static_cast<unsigned int>(ip & 0xffffffff);

    for (int round = 0; round < 16; ++round) {
        const unsigned long long subKey = decrypt ? subKeys[15 - round] : subKeys[round];
        const unsigned int nextLeft = right;
        right = left ^ Feistel(right, subKey);
        left = nextLeft;
    }

    WriteBlock(Permute((static_cast<unsigned long long>(right) << 32) | left, kFinalPermutation, 64, 64), out);
}

void XorBlock(unsigned char target[8], const unsigned char source[8])
{
    for (int i = 0; i < 8; ++i) target[i] ^= source[i];
}

} // namespace

namespace dbsvrt { namespace compat {

DesLoginCodec::DesLoginCodec(const char* password)
{
    std::memset(key_, 0, sizeof(key_));
    if (password == nullptr) return;
    for (int i = 0; password[i] != '\0' && i < 40; ++i) {
        key_[i % 8] ^= static_cast<unsigned char>(password[i]);
    }
}

std::string DesLoginCodec::Decode(const std::string& encrypted) const
{
    if (encrypted.empty() || encrypted.size() % 8 != 0) return std::string();

    std::vector<unsigned char> data(encrypted.begin(), encrypted.end());
    for (int block = static_cast<int>(data.size() / 8) - 1; block >= 0; --block) {
        unsigned char plain[8] = {};
        DecryptBlock(&data[block * 8], plain);
        std::memcpy(&data[block * 8], plain, 8);
        if (block > 0) XorBlock(&data[block * 8], &data[(block - 1) * 8]);
    }

    const unsigned char pad = data.back();
    if (pad == 0 || pad > 8 || pad > data.size()) return std::string();
    data.resize(data.size() - pad);
    return std::string(data.begin(), data.end());
}

std::string DesLoginCodec::Encode(const std::string& plain) const
{
    std::vector<unsigned char> data(plain.begin(), plain.end());
    const unsigned char pad = static_cast<unsigned char>(8 - (data.size() & 7));
    data.insert(data.end(), pad, pad);

    EncryptBlock(data.data(), data.data());
    for (std::size_t offset = 8; offset < data.size(); offset += 8) {
        XorBlock(&data[offset], &data[offset - 8]);
        EncryptBlock(&data[offset], &data[offset]);
    }
    return std::string(data.begin(), data.end());
}

void DesLoginCodec::EncryptBlock(const unsigned char in[8], unsigned char out[8]) const
{
    DesBlock(key_, in, out, false);
}

void DesLoginCodec::DecryptBlock(const unsigned char in[8], unsigned char out[8]) const
{
    DesBlock(key_, in, out, true);
}

} } // namespace dbsvrt::compat
