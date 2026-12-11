#include "mainsvrt/protocol/SavedDestinations.h"
#include "mainsvrt/net/ClientHandshake.h"
#include "mainsvrt/protocol/CharacterNames.h"
#include "mainsvrt/protocol/ClientMessages.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PacketOpcodes.h"

#include <algorithm>
#include <cstring>
#include <new>
#include <utility>

namespace mainsvrt {
namespace protocol {
namespace {

// CPlayer::OnGetMyTelPt at 0x46C100 reads each name into a 24-byte buffer.
constexpr std::size_t destinationNameCapacity = 24;
constexpr std::size_t destinationLocationSize = 1 + 3 * sizeof(std::uint32_t);
constexpr std::size_t minimumRowSize = 2 + destinationLocationSize;

// SetMyTelPt at 0x46C2F0 scans each edit name in a 21-byte window.
constexpr std::size_t editNameCapacity = 21;
constexpr std::size_t editFramePrefixSize = 8;
constexpr auto createMode = static_cast<std::uint8_t>(SavedDestinationEditMode::Create);
static_assert(editFramePrefixSize + 2 * editNameCapacity == SavedDestinationWriteFrame{}.size(),
              "The longest rename must fit in a destination edit frame");

bool ValidEditName(const char* name, std::size_t size, int country)
{
    return size < editNameCapacity && IsValidLocalizedName(name, size, country);
}

bool ReadEditName(std::uint8_t row, const std::uint8_t*& data, std::size_t& size, int country, std::string& name)
{
    std::array<char, editNameCapacity> bytes;
    const auto scanSize = (std::min)(size, bytes.size());
    for (std::size_t index = 0; index < scanSize; ++index) {
        const auto byte = CClientHandshake::DecodeByte(row, data[index]);
        if (byte == 0) {
            if (!ValidEditName(bytes.data(), index, country)) {
                return false;
            }
            name.assign(bytes.data(), index);
            const auto consumed = index + 1;
            data += consumed;
            size -= consumed;
            return true;
        }
        bytes[index] = static_cast<char>(byte);
    }
    return false;
}

} // namespace

bool DecodeSavedDestinations(const std::uint8_t* records, std::size_t size, std::uint8_t count,
                             std::vector<SavedDestination>& result)
{
    if (count == 0) {
        if (size != 0) {
            return false;
        }
        result.clear();
        return true;
    }
    if (!records || size < count * minimumRowSize) {
        return false;
    }

    std::vector<SavedDestination> decoded;
    try {
        decoded.reserve(count);
        for (std::size_t row = 0; row < count; ++row) {
            if (size < minimumRowSize) {
                return false;
            }
            const auto nameSearchSize = (std::min)(size - destinationLocationSize, destinationNameCapacity);
            const auto* nameEnd = static_cast<const std::uint8_t*>(std::memchr(records, 0, nameSearchSize));
            if (!nameEnd || nameEnd == records) {
                return false;
            }
            const auto nameLength = static_cast<std::size_t>(nameEnd - records);
            const auto* location = nameEnd + 1;
            decoded.push_back({std::string(reinterpret_cast<const char*>(records), nameLength), location[0],
                               ReadU32(location + 1), ReadU32(location + 5), ReadU32(location + 9)});

            const auto rowSize = nameLength + 1 + destinationLocationSize;
            records += rowSize;
            size -= rowSize;
        }
    } catch (const std::bad_alloc&) {
        return false;
    }
    if (size != 0) {
        return false;
    }
    result.swap(decoded);
    return true;
}

SavedDestinationEditRead DecodeSavedDestinationEdit(std::uint8_t row, const std::uint8_t* data, std::size_t size,
                                                    int country, SavedDestinationEdit& edit)
{
    if (!data || size == 0) {
        return SavedDestinationEditRead::Ignored;
    }

    const auto mode = static_cast<SavedDestinationEditMode>(CClientHandshake::DecodeByte(row, *data++));
    --size;
    if (mode != SavedDestinationEditMode::Create && mode != SavedDestinationEditMode::Remove &&
        mode != SavedDestinationEditMode::Rename && mode != SavedDestinationEditMode::Travel) {
        return SavedDestinationEditRead::Ignored;
    }

    SavedDestinationEdit decoded{mode, {}, {}};
    try {
        if (!ReadEditName(row, data, size, country, decoded.currentName) ||
            (mode == SavedDestinationEditMode::Rename && !ReadEditName(row, data, size, country, decoded.newName))) {
            return SavedDestinationEditRead::InvalidName;
        }
    } catch (const std::bad_alloc&) {
        return SavedDestinationEditRead::Ignored;
    }
    edit = std::move(decoded);
    return SavedDestinationEditRead::Ready;
}

std::uint16_t EncodeSavedDestinationEdit(std::uint32_t characterId, const SavedDestinationEdit& edit,
                                        SavedDestinationWriteFrame& frame)
{
    const bool rename = edit.mode == SavedDestinationEditMode::Rename;
    // Country 1 accepts the full union of name bytes supported by the client decoder.
    if ((!rename && edit.mode != SavedDestinationEditMode::Remove) ||
        !ValidEditName(edit.currentName.data(), edit.currentName.size(), 1) ||
        (rename && !ValidEditName(edit.newName.data(), edit.newName.size(), 1))) {
        return 0;
    }

    const auto currentSize = edit.currentName.size() + 1;
    const auto newSize = rename ? edit.newName.size() + 1 : 0;
    const auto size = static_cast<std::uint16_t>(editFramePrefixSize + currentSize + newSize);
    WriteU16(frame.data(), size);
    frame[2] = main_to_db::writeSavedDestination;
    WriteU32(frame.data() + 3, characterId);
    frame[7] = static_cast<std::uint8_t>(edit.mode);
    std::memcpy(frame.data() + editFramePrefixSize, edit.currentName.c_str(), currentSize);
    if (rename) {
        std::memcpy(frame.data() + editFramePrefixSize + currentSize, edit.newName.c_str(), newSize);
    }
    return size;
}

std::uint16_t EncodeSavedDestinationCreate(std::uint32_t characterId, const SavedDestination& destination,
                                          SavedDestinationWriteFrame& frame)
{
    constexpr auto positionSize = 1 + 3 * sizeof(std::uint32_t);
    static_assert(editFramePrefixSize + editNameCapacity + positionSize <= SavedDestinationWriteFrame{}.size(),
                  "The longest destination name must fit the creation write");
    const auto& name = destination.name;
    if (!characterId || !ValidEditName(name.data(), name.size(), 1)) {
        return 0;
    }

    const auto nameBytes = name.size() + 1;
    const auto size = static_cast<std::uint16_t>(editFramePrefixSize + nameBytes + positionSize);
    auto* output = WriteU16(frame.data(), size);
    *output++ = main_to_db::writeSavedDestination;
    output = WriteU32(output, characterId);
    *output++ = createMode;
    std::memcpy(output, name.c_str(), nameBytes);
    output += nameBytes;
    *output++ = destination.map;
    output = WriteU32(output, destination.x);
    output = WriteU32(output, destination.y);
    WriteU32(output, destination.z);
    return size;
}

bool DecodeSavedDestinationCreateResult(const std::uint8_t* frame, std::size_t size,
                                        DbSavedDestinationCreateResult& result)
{
    constexpr std::size_t prefixSize = 9;
    if (!frame || size < prefixSize + 2 || size > prefixSize + editNameCapacity || frame[7] != createMode) {
        return false;
    }
    const auto* name = reinterpret_cast<const char*>(frame + prefixSize);
    const auto length = size - prefixSize - 1;
    if (name[length] != '\0' || std::memchr(name, 0, length)) {
        return false;
    }
    result = {ReadU32(frame + 3), frame[8] != 0, name, length};
    return true;
}

std::uint16_t EncodeSavedDestinationCreateNotice(const DbSavedDestinationCreateResult& result,
                                                 SavedDestinationCreateNotice& frame)
{
    if (!result.saved) {
        frame = {5, 0, main_to_client::messageWithValue, client_message::savedDestination,
                 saved_destination_result::saveFailed};
        return 5;
    }

    constexpr std::size_t prefixSize = 4;
    static_assert(prefixSize + editNameCapacity == SavedDestinationCreateNotice{}.size(),
                  "The longest destination name must fit the creation notice");
    const auto size = static_cast<std::uint16_t>(prefixSize + result.nameSize + 1);
    WriteU16(frame.data(), size);
    frame[2] = main_to_client::savedDestinationCreated;
    frame[3] = createMode;
    std::memcpy(frame.data() + prefixSize, result.name, result.nameSize + 1);
    return size;
}

std::array<std::uint8_t, 17> EncodeTravelOffer(const SavedDestination& destination)
{
    std::array<std::uint8_t, 17> packet;
    auto* cursor = WriteU16(packet.data(), static_cast<std::uint16_t>(packet.size()));
    *cursor++ = main_to_client::travelOffer;
    *cursor++ = destination.map;
    cursor = WriteU32(cursor, destination.x);
    cursor = WriteU32(cursor, destination.y);
    cursor = WriteU32(cursor, destination.z);
    *cursor = 0;
    return packet;
}

bool DecodeTravelAcknowledgment(std::uint8_t row, const std::uint8_t* data, std::size_t size,
                                TravelAcknowledgment& acknowledgment)
{
    if (size < 1 + sizeof(std::uint32_t)) {
        return false;
    }
    acknowledgment = {CClientHandshake::DecodeByte(row, data[0]) != 0,
                      CClientHandshake::DecodeDword(row, data + 1)};
    return true;
}

} // namespace protocol
} // namespace mainsvrt
