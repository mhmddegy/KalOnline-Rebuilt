#pragma once

#include "mainsvrt/protocol/CharacterPersistence.h"

#include <cstdint>

namespace mainsvrt {
class CDatabasePeer;
struct CharacterProfile;

// Shared SaveAllProperty ownership: reset before the one-way write, including failure.
bool QueuePlayerPropertySave(CDatabasePeer& database, std::uint32_t characterId, CharacterProfile& profile,
    protocol::main_to_db::CharacterSaveMode mode = protocol::main_to_db::CharacterSaveMode::Ordinary);

} // namespace mainsvrt
