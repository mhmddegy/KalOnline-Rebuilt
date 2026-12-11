#include "mainsvrt/world/CharacterProfile.h"
#include "mainsvrt/world/ItemDefinitions.h"
#include "mainsvrt/protocol/PlayerScenePackets.h"

#include <algorithm>
#include <cstdio>
#include <vector>

namespace {
using namespace mainsvrt;
using Bytes = std::vector<std::uint8_t>;

bool Check(bool value, const char* description)
{
    if (!value) std::fprintf(stderr, "Guild character load: %s\n", description);
    return value;
}
void Dword(Bytes& bytes, std::uint32_t value)
{
    for (unsigned shift = 0; shift != 32; shift += 8) bytes.push_back(static_cast<std::uint8_t>(value >> shift));
}
void Text(Bytes& bytes, const char* value)
{
    while (*value) bytes.push_back(static_cast<std::uint8_t>(*value++));
    bytes.push_back(0);
}
Bytes Character(bool eventSection = false, bool knockout = false)
{
    Bytes bytes{0, 'A', 0};
    bytes.resize(3 + 52, 0); // Main456C40 fixed saved fields after the name.
    auto* fields = bytes.data() + 3;
    fields[2] = 2;
    fields[13] = 1; // GID, independently of the BYTE combat/general role.
    fields[17] = 255;
    fields[18] = 60; fields[19] = 1; fields[20] = 1; fields[21] = 1; fields[22] = 5;
    fields[23] = 149; fields[25] = 157;
    bytes.insert(bytes.end(), 5 + (eventSection ? 1 : 0), 0); // Skill/inventory/storage/quest/(event)/mentor counts.
    bytes.push_back(knockout ? 1 : 0);
    if (knockout) bytes.insert(bytes.end(), {65, 61, 0, 0, 0});
    return bytes;
}
Bytes Snapshot()
{
    Bytes bytes;
    Dword(bytes, 1); Text(bytes, "G"); Dword(bytes, 123); Dword(bytes, 2400000);
    Text(bytes, "");
    for (const auto title : {"L", "S", "C", "T", "R", "N"}) Text(bytes, title);
    for (const auto permission : {3u, 1u, 1u, 0u, 0u}) Dword(bytes, permission);
    Dword(bytes, 0); // No alliance dependency.
    bytes.push_back(1); Dword(bytes, 1); Text(bytes, "A");
    bytes.insert(bytes.end(), {120, 0, 1, 1}); Dword(bytes, 9); // Contribution/rank/ConnectTell/date.
    bytes.push_back(0);
    return bytes;
}
bool VariableTrailer()
{
    CItemDefinitions definitions;
    auto bytes = Character();
    const auto trailer = Snapshot();
    bytes.insert(bytes.end(), trailer.begin(), trailer.end());
    CharacterProfile profile;
    if (!Check(DecodeCharacterProfile(bytes.data(), bytes.size(), 0, definitions, 1, profile) &&
        profile.guildId == 1 && profile.guildTrailer.id == 1 && profile.guildTrailer.hasSnapshot &&
        profile.guildTrailer.snapshot.name == "G" && profile.guildTrailer.snapshot.members.size() == 1 &&
        profile.properties.combatRole == 255 && profile.properties.strength == 60 &&
        !profile.guildAssociated && !profile.modifiersActive,
        "cold variable snapshot preserves saved role/base attributes without implicit association")) return false;
    for (std::size_t size = 0; size < bytes.size(); ++size) {
        CharacterProfile unchanged; unchanged.name = "Keep"; unchanged.guildId = 77;
        if (!Check(!DecodeCharacterProfile(bytes.data(), size, 0, definitions, 1, unchanged) &&
            unchanged.name == "Keep" && unchanged.guildId == 77, "truncation is atomic")) return false;
    }
    bytes.push_back(0);
    if (!Check(!DecodeCharacterProfile(bytes.data(), bytes.size(), 0, definitions, 1, profile),
        "unconsumed trailer bytes are rejected")) return false;
    auto cached = Character(true, true); Dword(cached, 0);
    if (!Check(DecodeCharacterProfile(cached.data(), cached.size(), 4, definitions, 1, profile) &&
        profile.guildId == 1 && !profile.guildTrailer.hasSnapshot && profile.guildTrailer.id == 0 &&
        profile.properties.combatRole == 255 && profile.knockedOut &&
        profile.stateMarkers.Find(protocol::StateMarkerType::Knockout)->remainingSeconds == 61,
        "cached zero trailer follows event/mentor and variable buff rows")) return false;
    cached[3 + 13] = 0;
    return Check(DecodeCharacterProfile(cached.data(), cached.size(), 4, definitions, 1, profile) &&
        !profile.guildId && profile.properties.combatRole == 255, "guildless load keeps independent role255");
}
bool AdminGradeLoad()
{
    CItemDefinitions definitions;
    auto bytes = Character(true);
    Dword(bytes, 0); // Cached/no guild trailer.
    CharacterProfile profile;
    for (const auto grade : {0, 11, 255}) {
        bytes[0] = static_cast<std::uint8_t>(grade);
        if (!Check(DecodeCharacterProfile(bytes.data(), bytes.size(), 4, definitions, 1, profile) &&
                   profile.admin == grade, "ordinary and non-one admin grades load and are retained")) return false;
    }
    bytes[0] = 1;
    return Check(!DecodeCharacterProfile(bytes.data(), bytes.size(), 4, definitions, 1, profile),
                 "admin grade one is rejected");
}
bool SceneProjection()
{
    CItemDefinitions definitions;
    auto bytes = Character(); const auto trailer = Snapshot();
    bytes.insert(bytes.end(), trailer.begin(), trailer.end());
    CharacterProfile profile;
    if (!DecodeCharacterProfile(bytes.data(), bytes.size(), 0, definitions, 1, profile)) return false;
    GuildRegistry registry;
    if (registry.Install(profile.guildTrailer.snapshot).status != GuildInstallStatus::Installed) return false;
    const auto association = registry.Associate(1, 1, 100, profile.properties.level);
    profile.guild = association.presentation; profile.guildAssociated = true;
    auto frame = protocol::EncodePlayerCreate(7, profile, protocol::PlayerCreateAudience::Self, 0);
    const Bytes namedTail{'L', 0, 'G', 0, 1, 0, 0, 0, 0, 123, 0, 0, 0};
    if (!Check(association.status == GuildAssociationStatus::Associated && association.presentation.level == 2 &&
        frame.size == protocol::guildlessPlayerCreateBaseSize + 3 &&
        std::equal(namedTail.begin(), namedTail.end(), frame.bytes.begin() + frame.size - namedTail.size()) &&
        profile.properties.combatRole == 255, "level2 scene title/name/GID/date literal, role untouched")) return false;
    profile.guild.showNames = false;
    frame = protocol::EncodePlayerCreate(7, profile, protocol::PlayerCreateAudience::Nearby, 0);
    const Bytes hiddenTail{0, 0, 1, 0, 0, 0, 0, 123, 0, 0, 0};
    if (!Check(frame.size == protocol::guildlessPlayerCreateBaseSize + 1 &&
        std::equal(hiddenTail.begin(), hiddenTail.end(), frame.bytes.begin() + frame.size - hiddenTail.size()),
        "level1/rank6 name suppression retains GID/date")) return false;
    profile.guildId = 0; profile.guildAssociated = false; profile.guild = {};
    frame = protocol::EncodePlayerCreate(7, profile, protocol::PlayerCreateAudience::Nearby, 0);
    if (!Check(frame.size == protocol::guildlessPlayerCreateBaseSize + 1 &&
        std::all_of(frame.bytes.begin() + frame.size - hiddenTail.size(), frame.bytes.begin() + frame.size,
                    [](std::uint8_t value) { return value == 0; }), "guildless scene tail stays byte-identical")) return false;
    profile.magicState=0x0102030405060720ull;
    const Bytes expectedMagic{0x20,7,6,5,4,3,2,1};
    for (const auto audience : {protocol::PlayerCreateAudience::Self,protocol::PlayerCreateAudience::Nearby}) {
        frame=protocol::EncodePlayerCreate(7,profile,audience,0);
        if (!Check(std::equal(expectedMagic.begin(),expectedMagic.end(),frame.bytes.begin()+frame.size-19),
                   "self and nearby scene project the complete live magic QWORD")) return false;
    }
    return true;
}
} // namespace

bool RunGuildCharacterLoadTests()
{
    return VariableTrailer() && AdminGradeLoad() && SceneProjection();
}
