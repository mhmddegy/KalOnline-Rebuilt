#pragma once

#include "mainsvrt/peers/ClientSessionMessages.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace mainsvrt {
namespace protocol {

namespace saved_destination_result {
constexpr std::uint8_t invalidName = 0;
constexpr std::uint8_t invalidLocation = 1;
constexpr std::uint8_t duplicateName = 2;
constexpr std::uint8_t saveFailed = 3;
}

bool DecodeSavedDestinations(const std::uint8_t* records, std::size_t size, std::uint8_t count,
                             std::vector<SavedDestination>& result);

enum class SavedDestinationEditMode : std::uint8_t { Create = 0, Remove = 1, Rename = 2, Travel = 3 };

struct SavedDestinationEdit {
    SavedDestinationEditMode mode;
    std::string currentName;
    std::string newName;
};

enum class SavedDestinationEditRead { Ignored, InvalidName, Ready };

SavedDestinationEditRead DecodeSavedDestinationEdit(std::uint8_t row, const std::uint8_t* data, std::size_t size,
                                                    int country, SavedDestinationEdit& edit);

using SavedDestinationWriteFrame = std::array<std::uint8_t, 50>;

std::uint16_t EncodeSavedDestinationEdit(std::uint32_t characterId, const SavedDestinationEdit& edit,
                                        SavedDestinationWriteFrame& frame);
std::uint16_t EncodeSavedDestinationCreate(std::uint32_t characterId, const SavedDestination& destination,
                                          SavedDestinationWriteFrame& frame);

using SavedDestinationCreateNotice = std::array<std::uint8_t, 25>;

bool DecodeSavedDestinationCreateResult(const std::uint8_t* frame, std::size_t size,
                                        DbSavedDestinationCreateResult& result);
std::uint16_t EncodeSavedDestinationCreateNotice(const DbSavedDestinationCreateResult& result,
                                                 SavedDestinationCreateNotice& frame);

struct TravelAcknowledgment {
    bool accepted;
    std::uint32_t z;
};

std::array<std::uint8_t, 17> EncodeTravelOffer(const SavedDestination& destination);
bool DecodeTravelAcknowledgment(std::uint8_t row, const std::uint8_t* data, std::size_t size,
                                TravelAcknowledgment& acknowledgment);

} // namespace protocol
} // namespace mainsvrt
