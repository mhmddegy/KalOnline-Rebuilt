#pragma once

#include "dbsvrt/compat/Types.h"

namespace dbsvrt { namespace protocol {

enum class D2SOpcode : u8 {
    LoadPlayerById = 0,
    Version = 1,
    NewPlayer = 2,
    DelPlayer = 3,
    LoadPlayer = 4,
    Event = 8,
    GuildCreateSecedeCheck = 9,
    GuildSecedeCheck = 10,
    GuildSameNameCheck = 11,
    GuildDeleteNotify = 12,
    LoadPlayerByName = 14,
    LoadPKBulletin = 16,
    LoadGuildCastle = 17,
    WarInit = 18,
    ProcessShortcut = 19,
    GuildStandard = 20,
    LoadTeleport = 22,
    SetTeleport = 23,
    ProcessFriend = 24,
    MailUpdate = 25,
    ChangePlayerName = 26,
    ChangeGuildName = 27,
    LoadEventPID = 28,
    LoginDeletedPlayerList = 29,
    RestoreDeletedPlayer = 30,
    End = 0x80,
};

constexpr u8 ToWire(D2SOpcode opcode)
{
    return static_cast<u8>(opcode);
}

} } // namespace dbsvrt::protocol
