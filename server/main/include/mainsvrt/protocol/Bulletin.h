#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>
#include <string>

namespace mainsvrt {
namespace protocol {

using BulletinRow = std::array<std::uint8_t, 51>;

constexpr std::size_t bulletinHeaderSize = 4;
constexpr std::size_t maxBulletinRows = (8000 - bulletinHeaderSize) / BulletinRow{}.size();
constexpr std::size_t maxBulletinSnapshotSize = bulletinHeaderSize + maxBulletinRows * BulletinRow{}.size();

void InsertLiveBulletin(std::vector<BulletinRow>& rows, const std::string& guild,
                        const std::string& catcher, const std::string& assassin);
bool DecodeBulletinBatch(const std::uint8_t* data, std::size_t size, std::vector<BulletinRow>& rows);
std::uint16_t EncodeBulletinSnapshot(const std::vector<BulletinRow>& rows, std::uint8_t* packet, std::size_t capacity);

} // namespace protocol
} // namespace mainsvrt
