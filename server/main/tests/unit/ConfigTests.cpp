#include "mainsvrt/config/Config.h"
#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/net/ClientVersion.h"
#include "mainsvrt/protocol/CharacterPropertyPackets.h"
#include "mainsvrt/system/Log.h"
#include "mainsvrt/world/CharacterProfile.h"
#include "mainsvrt/world/CharacterExperience.h"

#include <array>
#include <cstdlib>
#include <cstdint>
#include <fstream>
#include <string>

bool RunCompletionPortTests();
bool RunCompletionTimerTests();
bool RunClientClockTests();
bool RunCalendarTests();
bool RunStackDumpTests();
bool RunPeerOutputTests();
bool RunDatabaseVersionTests();
bool RunMailboxCodecTests();
bool RunClientSessionTests();
bool RunWorldMapTests();
bool RunMonsterGeneratorTests();
bool RunNormalAttackTests();
bool RunMonsterAi4Tests();
bool RunMonsterAi3Tests();
bool RunPlayerCombatTests();
bool RunRevivalPointTests();
bool RunKnightPhysicalPassiveTests();
bool RunArcherPhysicalPassiveTests();
bool RunPhysicalSkillTests();
bool RunMageFireTests();
bool RunMagePlayerFireTests();
bool RunItemExchangeTests();
bool RunItemDestructionTests();
bool RunItemOperation57Tests();
bool RunItemProtectionTests();
bool RunItemCharmingPacketTests();
bool RunItemCharmingTests();
bool RunItemPrefixChangeTests();
bool RunItemPrefixChangePacketTests();
bool RunItemNameConfigTests();
bool RunOrnamentEquipmentTests();
bool RunPlayerModifierTests();
bool RunPlayerModifierPacketTests();
bool RunPlayerModifierProfileTests();
bool RunItemModifierConfigTests();
bool RunItemPrefixIdentityTests();
bool RunGeneratedItemTests();
bool RunGuildEntryModelTests();
bool RunGuildCharacterLoadTests();
bool RunGuildCalendarTests();
bool RunGuildSecessionTests();
bool RunGuildInvitationTests();
bool RunPairedPvpTests();
bool RunCookingTests();
bool RunItemEnforceMixTests();
bool RunEnforcedWeaponOptionsTests();
bool RunStatRespecTests();
bool RunSealEventTests();
bool RunSealBossAiTests();
bool RunSkillResetTests();
bool RunSpecialtyChangeTests();
bool RunRewardBoxTests();
bool RunMoraTests();
bool RunPlayerRenameTests();
bool RunOrnamentInventoryTests();
bool RunCharacterStorageTests();
bool RunCocoonFormTests();
bool RunPlayerRegistryTests();
bool RunPlayerAutosaveTests();
bool RunPartyExperienceTests();

namespace {

void Check(bool condition, const char* description)
{
    if (!condition) {
        std::fprintf(stderr, "FAIL: %s\n", description);
        std::exit(1);
    }
}

void WriteFixture(const char* path, const char* content)
{
    std::ofstream file(path, std::ios::binary);
    file << content;
    Check(static_cast<bool>(file), path);
}

void CheckCharacterPropertySnapshots()
{
    mainsvrt::CharacterProfile profile;
    profile.name = "FixtureCharacter";
    auto& properties = profile.properties;
    properties.level = 50;
    properties.strength = 60;
    properties.health = 1;
    properties.intelligence = 1;
    properties.wisdom = 1;
    properties.dexterity = 5;
    properties.currentHp = 10;
    properties.currentMp = 10;
    profile.weapon.attackSpeed = 1000;
    // Decoded from the matching original inactive combat trace.
    constexpr std::array<std::uint8_t, 57> original{{
        0x39, 0x00, 0x42, 0x00, 0x00, 0x00, 0x00, 0x00, 0x3c, 0x01, 0x01, 0x01,
        0x05, 0x0a, 0x00, 0xd5, 0x03, 0x0a, 0x00, 0x1d, 0x02, 0x10, 0x00, 0x01,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x37, 0x00, 0x51, 0x00, 0xfc, 0xff, 0xfd, 0xff, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
    }};
    Check(mainsvrt::protocol::EncodeCharacterPropertySnapshot(profile) == original, "original activation property snapshot");

    properties.specialty = 0x20;
    properties.combatRole = 2;
    properties.contribution = 0x1234;
    properties.health = 54;
    properties.intelligence = 27;
    properties.wisdom = 36;
    properties.currentHp = 123;
    properties.currentMp = 234;
    properties.experience = 0x0123456789abcdefULL;
    properties.propertyPoints = 0x2345;
    properties.skillPoints = 0x3456;
    properties.rage = 0x89abcdef;
    profile.weapon.hit = 7;
    profile.weapon.minimumAttack = 2;
    profile.weapon.maximumAttack = 5;
    profile.weapon.minimumMagic = 3;
    profile.weapon.maximumMagic = 4;
    constexpr std::array<std::uint8_t, 57> populated{{
        57, 0, 66, 0x20, 0, 2, 0x34, 0x12, 60, 54, 27, 36, 5,
        123, 0, 0x1c, 0x06, 234, 0, 0x07, 0x03, 23, 0, 1, 0, 0, 0, 0,
        0xef, 0xcd, 0xab, 0x89, 0x67, 0x45, 0x23, 0x01,
        57, 0, 86, 0, 19, 0, 27, 0, 0x45, 0x23, 0x56, 0x34,
        3, 3, 3, 4, 6, 0xef, 0xcd, 0xab, 0x89
    }};
    Check(mainsvrt::protocol::EncodeCharacterPropertySnapshot(profile) == populated, "populated activation property snapshot");
}

} // namespace

int main()
{
    char timerOnly[2] = {};
    if (GetEnvironmentVariableA("MAINSVRT_TEST_COMPLETION_TIMER_ONLY", timerOnly, 2) == 1 && timerOnly[0] == '1') {
        Check(RunCompletionPortTests() && RunCompletionTimerTests(), "owned completion timer boundary");
        std::puts("PASS owned timer completions, cancellation and relative rearm");
        return 0;
    }
    mainsvrt::CLog log;
    mainsvrt::CConfig scalar;
    Check(!scalar.Open("MissingFixture.txt", log), "missing config is fatal");
    WriteFixture("ScalarFixture.txt",
                 "; ignore this line\r\n"
                 "Key = 'it''s ok'\r\n"
                 "KEY = later\r\n"
                 "Hex = 0xFF\r\n"
                 "Octal = 010\r\n"
                 "BareNegative = -17\r\n"
                 "Empty = \"\"\r\n"
                 "List = (a (b c))\r\n"
                 "Mangled Unassigned\r\n"
                 "After = done");
    Check(scalar.Open("ScalarFixture.txt", log), "parse config despite duplicate and syntax errors");
    Check(std::string(scalar.Get("key")) == "it's ok", "quotes and case-insensitive first key wins");
    Check(scalar.GetInt("HEX") == 255, "hex integer");
    Check(scalar.GetInt("Octal") == 8, "octal integer");
    Check(scalar.GetInt("BareNegative") == -17, "bare negative integer");
    Check(std::string(scalar.Get("Empty", "absent")).empty(), "empty scalar suppresses fallback");
    Check(scalar.GetInt("List", 15) == 0, "list converted to scalar zero");
    Check(std::string(scalar.Get("Mangled", "absent")) == "absent", "invalid assignment discarded");
    Check(std::string(scalar.Get("After")) == "done", "last token at EOF");
    Check(scalar.GetInt("None", 15) == 15, "missing value uses fallback");

    WriteFixture("MainConfig.txt", "; defaults\r\n");
    WriteFixture("LanguageM_kr.txt", "1  first\r\n2  second  \r\n3");
    mainsvrt::CMainConfig defaults;
    Check(defaults.Open(nullptr, log), "default config accepts trailing index at EOF");
    SYSTEM_INFO systemInfo = {};
    GetSystemInfo(&systemInfo);
    Check(defaults.numberOfThreads == static_cast<int>(systemInfo.dwNumberOfProcessors * 2), "thread default");
    Check(defaults.port == 30001 && defaults.dbPort == 40001 && defaults.authPort == 50001, "port defaults");
    Check(defaults.maxUser == 1000 && defaults.ageLimit == 18 && defaults.serverId == 0, "server defaults");
    Check(defaults.dbServer == "127.0.0.1" && defaults.authServer == "127.0.0.1", "peer defaults");
    Check(defaults.map == ".\\Map" && defaults.odbc == "KAL" && defaults.itemVersion == 1, "data defaults");
    Check(defaults.language.size() == 2 && defaults.language.at(2) == "second  ", "language whitespace and EOF");
    Check(defaults.timeStamp != 0 && defaults.timeStamp == mainsvrt::CConfig::GetTimeStamp(), "PE timestamp");
    defaults.Close();
    Check(defaults.language.empty(), "close clears language");

    WriteFixture("MainConfig.txt", "Event = '3, 33, -1, bad'\r\nSystem = '2, 4'\r\nPort = 60001\r\nSeed = 12345\r\n");
    mainsvrt::CMainConfig custom;
    Check(custom.Open(nullptr, log), "custom config opens");
    Check(custom.eventFlags == 0x8000000B && custom.systemFlags == 0x14, "list separators and x86 bit count");
    Check(custom.port == 60001, "custom port");
    std::puts("PASS config defaults, token parsing, flags and language");
    Check(defaults.protocolSeed == 0 && custom.protocolSeed == 12345, "version seed configuration");
    Check(mainsvrt::MatchesClientVersion(1353879369, 11208, defaults.protocolSeed), "default version remainder");
    Check(mainsvrt::MatchesClientVersion(10640000, 20007, custom.protocolSeed), "configured version remainder");
    Check(!mainsvrt::MatchesClientVersion(158544328, 44702, custom.protocolSeed) &&
          mainsvrt::MatchesClientVersion(158544328, 44702, 54321), "changed protocol seed takes effect");
    Check(!mainsvrt::MatchesClientVersion(660142922, 10669, defaults.protocolSeed), "wrong client version");
    Check(!mainsvrt::MatchesClientVersion(660142922, 9051, defaults.protocolSeed), "version below protocol base");
    std::puts("PASS client version with default and configured seeds");
    Check(RunCalendarTests(), "hourly calendar and census" );
    Check(RunClientClockTests(), "client keepalive clock correction");
    std::puts("PASS client keepalive clock correction");
    Check(RunCompletionPortTests(), "completion port and wait loop");
    Check(RunCompletionTimerTests(), "owned timer completions");
    std::puts("PASS owned timer completions, cancellation and relative rearm");
    std::puts("PASS completion port dispatch, worker join, and wait loop timers");
    Check(RunStackDumpTests(), "operator stack archive and worker resumption");
    std::puts("PASS operator stack archive and worker resumption");
    Check(RunPeerOutputTests(), "peer IOCP write order, pending bytes and cancellation");
    std::puts("PASS peer IOCP write order, pending bytes and cancellation");
    Check(RunDatabaseVersionTests(), "database version exchange during startup and running");
    std::puts("PASS DB version, state gates, bulletin, inventory, storage and saved destination writes, rejection reset and stop command");
    Check(RunMailboxCodecTests(), "mailbox list coding and attachment threshold");
    std::puts("PASS mailbox list coding and attachment threshold");
    Check(RunWorldMapTests(), "surface tile attributes and placement boundaries");
    std::puts("PASS surface tile attributes and placement boundaries");
    Check(RunMonsterGeneratorTests(), "monster generation cycle and attempts");
    std::puts("PASS monster generation cycle and attempts");
    Check(RunNormalAttackTests(), "normal-attack roll order, damage, and timing");
    Check(RunMonsterAi4Tests(), "AI4 skill timing and lightning power");
    Check(RunMonsterAi3Tests(), "AI3 skill selection and damage power");
    Check(RunKnightPhysicalPassiveTests(), "knight physical passive load, stat and attack consumers");
    std::puts("PASS knight physical passive duplicate rank0 rank255 and normal attack consumer");
    Check(RunArcherPhysicalPassiveTests(), "archer passive load, asymmetric stat and actual bow combat consumers");
    std::puts("PASS archer physical passive duplicate rank0 rank255 and normal bow attack consumer");

    Check(RunRevivalPointTests(), "revival point bounds, selection decode and persistence frame");
    Check(RunPlayerCombatTests(), "player-target physical policy and signed role");
    std::puts("PASS player combat physical policy, gates and signed role");

    Check(RunItemOperation57Tests(), "two-item repair codec, exact increment and zero-endurance ownership");
    Check(RunItemProtectionTests(), "item protection signed gates, live DWORD count and literal equipment packets");
    Check(RunGuildEntryModelTests(), "guild snapshot registry and exact packet models");
    Check(RunGuildCharacterLoadTests(), "guild load trailer and scene projection");
    Check(RunGuildCalendarTests(), "guild expiry through shared calendar minute cadence");
    Check(RunCookingTests(), "cooking recipes, signed funding, mutable requests, delay, debit families and literal packets");
    Check(RunItemEnforceMixTests(), "item Enforce/Mix recipes, ordered flags, RNG stages, reward copies and literal packets");
    Check(RunEnforcedWeaponOptionsTests(), "enforced weapon ordered effects, loaded asymmetry and live General removal");
    std::puts("PASS enforced weapon manual and loaded option effects");
    std::puts("PASS cooking recipes, delayed ownership and literal packets");
    Check(RunStatRespecTests(), "stat respec scroll priority, channel replay, source order and literal packets");
    std::puts("PASS stat respec channels, ownership and literal packets");
    Check(RunSealEventTests(), "seal event stages and deadline wrap");
    Check(RunSealBossAiTests(), "seal boss skill selection and deadlines");
    Check(RunSkillResetTests(), "skill reset baseline, callbacks, signed refund, dependencies and literal packets");
    std::puts("PASS skill reset and removal baseline, typed callbacks, dependency order and exact packets");
    Check(RunSpecialtyChangeTests(), "specialty59 exact gates, safe occupation policy and literal packets");
    std::puts("PASS specialty change gates, occupation reset and exact packets");
    Check(RunRewardBoxTests(), "reward boxes authorization, literal bands, shared RNG, exchange ordering and packets");
    std::puts("PASS reward boxes authorization, reward tables, exchange ownership and exact packets");
    Check(RunMoraTests(), "Mora query gates, raw ticks, shared RNG, rewards, event ordering and exact packets");
    Check(RunPlayerRenameTests(), "player rename admission, exact packets, ordered epoch effects and member cache");
    std::puts("PASS player rename admission, packets, epoch effects and member cache");
    std::puts("PASS Mora event list, hourly eligibility, reward ownership and exact packets");
    Check(RunPairedPvpTests(), "paired PvP admission, signed actor ordering, visit lifecycle, ownership and literal codecs");
    std::puts("PASS paired PvP admission, countdown, ownership and literal packets");
    Check(RunGuildSecessionTests(), "guild secession removal, projection, persistence and ownership");
    Check(RunGuildInvitationTests(), "guild invitation permission, live cached insertion, signed recipients and literal codecs");
    std::puts("PASS guild trailer registry packets scene and calendar expiry");
    Check(RunItemPrefixIdentityTests(), "resolved prefix zero versus missing prefix identity");
    std::puts("PASS registered zero and missing prefix identity");
    Check(RunGeneratedItemTests(), "generated item family defaults, full prefix identity and literal insertion frames");
    std::puts("PASS generated item family defaults, prefix identity and insertion frames");
    Check(RunItemModifierConfigTests(), "typed item/prefix modifier factories and duplicate failure");
    Check(RunPlayerModifierTests(), "signed live player modifier channels and original consumer cases");
    Check(RunPlayerModifierPacketTests(), "literal modifier property notice shapes and truncation");
    Check(RunPlayerModifierProfileTests(), "saved versus effective attributes and shared producer composition");
    Check(RunOrnamentInventoryTests(), "ornament26-byte load,15-byte rows and prefix/version metadata");
    Check(RunOrnamentEquipmentTests(), "ornament distinct slots, loaded correction and requirements priority");
    Check(RunItemNameConfigTests(), "referenced item-name bytes, signed IDs and startup failure");
    Check(RunItemPrefixChangeTests(), "prefix selection, identity, endurance and compensation");
    Check(RunItemPrefixChangePacketTests(), "prefix literal Data19 and protected failure bytes");
    Check(RunItemCharmingTests(), "item charming gates, RNG, damage and compensation");
    Check(RunItemCharmingPacketTests(), "item charming literal Data17 and short Data21 packets");
    std::puts("PASS item protection signed gates, DWORD count and literal Data21/S2C92 packets");
    Check(RunItemDestructionTests(), "class-specific destruction metadata and pay gates");
    std::puts("PASS owned item destruction audit words and class gates");
    Check(RunItemExchangeTests(), "equipment exchange eligibility, full rows and signed ownership");
    std::puts("PASS equipment exchange eligibility, full rows and signed ownership");
    Check(RunMagePlayerFireTests(), "player Fire resistance, normal damage and fatal draw ownership");
    std::puts("PASS player Fire resistance, damage and zero-paced draw ownership");
    Check(RunMageFireTests(), "mage Fire elemental arithmetic, deadlines and exact neutral RNG");
    std::puts("PASS mage Fire elemental arithmetic, deadlines and exact neutral RNG");
    Check(RunPhysicalSkillTests(), "physical skill hooks, RNG order and weighted contribution");
    std::puts("PASS physical skill hooks, RNG order and weighted contribution");
    std::puts("PASS normal-attack roll order, damage, and timing");
    Check(RunPlayerRegistryTests(), "player registry ownership, retirement and pending order");
    std::puts("PASS player registry ownership, retirement and pending order");
    Check(RunPlayerAutosaveTests(), "periodic save visits and failed-queue reset");
    std::puts("PASS periodic save visits and failed-queue reset");
    Check(RunCharacterStorageTests(), "account storage row bounds and signed IID order");
    Check(RunCocoonFormTests(), "cocoon form tier, rage deadline and literal client projections");
    std::puts("PASS cocoon form tier, rage deadline and literal client projections");
    Check(RunPartyExperienceTests(), "party EXP weighted distribution and signed arithmetic");
    std::puts("PASS account storage row bounds and signed IID order");
    CheckCharacterPropertySnapshots();
    std::puts("PASS character activation property snapshots");
    Check(mainsvrt::ExperienceForNextLevel(1) == 5 && mainsvrt::ExperienceForNextLevel(2) == 24 &&
          mainsvrt::ExperienceForNextLevel(3) == 60, "original early level thresholds");
    Check(mainsvrt::CalculateMonsterExperience(40, 1, 2, 133, 133, false, false) == 30 &&
          mainsvrt::CalculateMonsterExperience(40, 1, 2, 1, 3, false, false) == 9 &&
          mainsvrt::CalculateMonsterExperience(40, 1, 2, 133, 133, true, false) == 60 &&
          mainsvrt::CalculateMonsterExperience(40, 1, 50, 133, 133, false, false) == 0 &&
          mainsvrt::CalculateMonsterExperience(40, 69, 61, 133, 133, false, false) == 60 &&
          mainsvrt::CalculateMonsterExperience(40, 70, 61, 133, 133, false, false) == 80 &&
          mainsvrt::CalculateMonsterExperience(40, 1, 2, 133, 133, true, true) == 120,
          "solo monster experience, fractional share and independent bonuses");
    std::puts("PASS monster experience shares and level thresholds");
    Check(RunClientSessionTests(), "client session from login to logout");
    std::puts("PASS client login, roster, character load, world entry, saved destinations, notices, and logout");
    return 0;
}
