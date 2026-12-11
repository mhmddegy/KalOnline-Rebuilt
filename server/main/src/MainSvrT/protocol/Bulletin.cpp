#include "mainsvrt/protocol/Bulletin.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PacketOpcodes.h"

#include <algorithm>
#include <cstring>
#include <new>

namespace mainsvrt {
namespace protocol {
namespace {

constexpr std::size_t stringsPerRow = 3;
constexpr std::size_t stringSlotSize = 17;
static_assert(stringsPerRow * stringSlotSize == BulletinRow{}.size(), "Bulletin strings fill one snapshot row");

} // namespace

void InsertLiveBulletin(std::vector<BulletinRow>& rows, const std::string& guild,
                        const std::string& catcher, const std::string& assassin)
{
    BulletinRow row{};
    const std::string* fields[] = {&guild, &catcher, &assassin};
    for (std::size_t i = 0; i < stringsPerRow; ++i)
        std::memcpy(row.data() + i * stringSlotSize, fields[i]->data(), (std::min)(fields[i]->size(), stringSlotSize));
    rows.insert(rows.begin(), row);
    if (rows.size() > 20) rows.pop_back();
}

bool DecodeBulletinBatch(const std::uint8_t* data, std::size_t size, std::vector<BulletinRow>& rows)
{
    if (!data || size == 0) {
        return false;
    }
    const std::size_t count = *data++;
    --size;
    if (size < count * stringsPerRow) {
        return false;
    }

    std::vector<BulletinRow> decoded;
    try {
        decoded.resize(count);
    } catch (const std::bad_alloc&) {
        return false;
    }

    // The original clears the scratch row once per batch and copies through each NUL.
    BulletinRow scratch{};
    for (auto& row : decoded) {
        for (std::size_t slot = 0; slot < stringsPerRow; ++slot) {
            const auto searchSize = (std::min)(size, stringSlotSize);
            const auto* terminator = static_cast<const std::uint8_t*>(std::memchr(data, 0, searchSize));
            if (!terminator) {
                return false;
            }
            const auto fieldSize = static_cast<std::size_t>(terminator - data) + 1;
            std::memcpy(scratch.data() + slot * stringSlotSize, data, fieldSize);
            data += fieldSize;
            size -= fieldSize;
        }
        row = scratch;
    }
    if (size != 0) {
        return false;
    }
    rows.swap(decoded);
    return true;
}

std::uint16_t EncodeBulletinSnapshot(const std::vector<BulletinRow>& rows, std::uint8_t* packet, std::size_t capacity)
{
    if (!packet || rows.empty() || rows.size() > maxBulletinRows) {
        return 0;
    }
    const auto size = bulletinHeaderSize + rows.size() * BulletinRow{}.size();
    if (size > capacity) {
        return 0;
    }

    WriteU16(packet, static_cast<std::uint16_t>(size));
    packet[2] = main_to_client::bulletin;
    packet[3] = static_cast<std::uint8_t>(rows.size());
    auto* out = packet + bulletinHeaderSize;
    for (const auto& row : rows) {
        std::memcpy(out, row.data(), row.size());
        out += row.size();
    }
    return static_cast<std::uint16_t>(size);
}

} // namespace protocol
} // namespace mainsvrt
