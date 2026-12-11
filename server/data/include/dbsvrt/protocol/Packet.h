#pragma once

#include "dbsvrt/compat/Types.h"
#include "dbsvrt/protocol/Opcodes.h"

#include <cstddef>
#include <string>
#include <vector>

namespace dbsvrt { namespace protocol {

#pragma pack(push, 1)
struct DBPACKET {
    u16 size;
    u8 opcode;
};
#pragma pack(pop)

static_assert(sizeof(DBPACKET) == 3, "DBPACKET header must stay packed.");

const u8* ReadPacket(const void* packet, std::size_t packetSize, const char* format, ...);

class PacketReader {
public:
    PacketReader(const void* data, std::size_t size);
    PacketReader(const void* payload, std::size_t payloadSize, DbOpcode opcode);

    bool ReadU8(u8& value);
    bool ReadU16(u16& value);
    bool ReadU32(u32& value);
    bool ReadU64(u64& value);
    bool ReadI32(i32& value);
    bool ReadI64(i64& value);
    bool ReadString(std::string& value);
    bool ReadCString(std::string& value);

    const void* CurrentData() const;
    std::size_t Remaining() const;
    DbOpcode Opcode() const;

private:
    const u8* cursor_;
    const u8* end_;
    DbOpcode opcode_;
};

class PacketWriter {
public:
    explicit PacketWriter(DbOpcode opcode);

    void WriteU8(u8 value);
    void WriteU16(u16 value);
    void WriteU32(u32 value);
    void WriteI32(i32 value);
    void WriteString(const std::string& value);

    const std::vector<u8>& Bytes();

private:
    template <typename T>
    void WritePod(T value);

    std::vector<u8> bytes_;
};

} } // namespace dbsvrt::protocol
