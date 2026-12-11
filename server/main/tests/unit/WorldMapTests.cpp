#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/NpcInteraction.h"
#include "mainsvrt/protocol/ServiceActorPackets.h"
#include "mainsvrt/net/ClientHandshake.h"
#include "mainsvrt/world/ServiceActors.h"
#include "mainsvrt/world/WorldMaps.h"
#include "mainsvrt/world/WorldPopulation.h"

#include <windows.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <vector>

namespace {

constexpr char directory[] = "WorldMapTestCells";
constexpr char firstCellFile[] = "WorldMapTestCells\\n_000_000.ksm";
constexpr char lastCellFile[] = "WorldMapTestCells\\n_063_063.ksm";
constexpr char emptyCellFile[] = "WorldMapTestCells\\n_001_000.ksm";
constexpr unsigned cellSide = 256;
constexpr unsigned pixelsPerTile = 32;
constexpr unsigned pixelsPerSubdivision = 8;
constexpr unsigned subdivisionsPerSide = 4;
constexpr unsigned subdivisionsPerTile = subdivisionsPerSide * subdivisionsPerSide;
constexpr unsigned pixelsPerCell = cellSide * pixelsPerTile;
constexpr unsigned worldExtent = 64 * pixelsPerCell;
constexpr unsigned firstSubdivisionTileX = 17;
constexpr unsigned subdivisionTileY = 5;
constexpr unsigned flaggedTileX = 91;
constexpr unsigned flaggedTileY = 47;
constexpr std::uint32_t fullTileFlag = 0x00100000u;
constexpr std::uint32_t otherTileFlag = 0x00080000u;

void SetAttribute(std::vector<std::uint8_t>& cell, unsigned x, unsigned y, std::uint32_t value)
{
    mainsvrt::protocol::WriteU32(cell.data() + 4 + 4 * (cellSide * y + x), value);
}

bool WriteCell(const char* path, const std::vector<std::uint8_t>& cell)
{
    std::ofstream stream(path, std::ios::binary);
    stream.write(reinterpret_cast<const char*>(cell.data()), static_cast<std::streamsize>(cell.size()));
    stream.close();
    return static_cast<bool>(stream);
}

class GeneratedMapFiles {
public:
    ~GeneratedMapFiles()
    {
        if (created_) {
            DeleteFileA(lastCellFile);
            DeleteFileA(emptyCellFile);
            DeleteFileA(firstCellFile);
            RemoveDirectoryA(directory);
        }
    }

    bool Create()
    {
        created_ = CreateDirectoryA(directory, nullptr) != 0;
        if (!created_) {
            return false;
        }

        std::vector<std::uint8_t> cell(4 + 4 * cellSide * cellSide);
        cell[0] = 1;  // Version-one file header.
        for (unsigned q = 0; q < subdivisionsPerTile; ++q) {
            SetAttribute(cell, firstSubdivisionTileX + q, subdivisionTileY, std::uint32_t{1} << q);
        }
        SetAttribute(cell, flaggedTileX, flaggedTileY, fullTileFlag);
        SetAttribute(cell, 2, 2, 0x10000u);
        SetAttribute(cell, 3, 2, 0x10000u);
        if (!WriteCell(firstCellFile, cell)) {
            return false;
        }

        std::fill(cell.begin() + 4, cell.end(), std::uint8_t{0});
        SetAttribute(cell, cellSide - 1, cellSide - 1, fullTileFlag);
        if (!WriteCell(lastCellFile, cell)) return false;
        return WriteCell(emptyCellFile, std::vector<std::uint8_t>{0, 0, 0, 0});
    }

private:
    bool created_ = false;
};

bool Check(bool passed, const char* step)
{
    if (!passed) {
        std::fprintf(stderr, "World map test failed to %s\n", step);
    }
    return passed;
}

bool CheckSubdivisionMasks(const mainsvrt::CWorldMaps& maps)
{
    for (unsigned blocked = 0; blocked < subdivisionsPerTile; ++blocked) {
        for (unsigned q = 0; q < subdivisionsPerTile; ++q) {
            const auto x = (firstSubdivisionTileX + blocked) * pixelsPerTile + (q % subdivisionsPerSide) * pixelsPerSubdivision;
            const auto y = subdivisionTileY * pixelsPerTile + (q / subdivisionsPerSide) * pixelsPerSubdivision;
            const bool expected = q != blocked;
            if (maps.IsTileAvailable(0, x, y, 0) != expected ||
                maps.IsTileAvailable(0, x + pixelsPerSubdivision - 1, y + pixelsPerSubdivision - 1, 0) != expected) {
                std::fprintf(stderr, "World map subdivision %u returned the wrong result for mask bit %u\n", q, blocked);
                return false;
            }
        }
    }
    return true;
}

bool CheckNpcPageKinds()
{
    using namespace mainsvrt;
    CServiceActors actors;
    for (const int kind : {1, 2, 4, 8}) {
        ServiceActor actor{};
        actor.kind = kind;
        actor.x = 100;
        actor.y = 200;
        actor.html = 42;
        const auto id = actors.LastActorId() + 1;
        if (!Check(actors.Register(actor, true) && actors.CanReply(id, 164, 264) &&
                   !actors.CanReply(id, 165, 264), "page kind inclusive range")) return false;
        actor.html = -1;
        if (!Check(actors.Register(actor, true) && !actors.CanReply(id + 1, 100, 200),
                   "page kind requires positive HTML")) return false;
    }
    return true;
}

bool CheckNpcTravel()
{
    using namespace mainsvrt;
    constexpr std::uint8_t row = 37;
    std::array<std::uint8_t,6> request{{0x78,0x56,0x34,0x12,0,1}};
    for (auto& byte : request) byte = CClientHandshake::EncodeByte(row,byte);
    std::uint32_t actorId = 0;
    if (!Check(protocol::DecodeNpcActionRequest(row,request.data(),request.size(),actorId) &&
        actorId == 0x12345678 && !protocol::DecodeNpcActionRequest(row,request.data(),request.size()-1,actorId),
        "decode the full NPC runtime ID and require the action byte")) return false;
    request[5] = CClientHandshake::EncodeByte(row,0);
    if (!Check(!protocol::DecodeNpcActionRequest(row,request.data(),request.size(),actorId),
        "keep the zero NPC action quiet")) return false;
    request[4] = CClientHandshake::EncodeByte(row,1);
    request[5] = CClientHandshake::EncodeByte(row,1);
    if (!Check(!protocol::DecodeNpcActionRequest(row,request.data(),request.size(),actorId),
        "keep a nonzero NPC mode quiet")) return false;

    ServiceActor actor{};
    actor.kind = service_actor_kind::randomTravel;
    actor.x = 100;
    actor.y = 200;
    actor.html = 123;
    actor.teleports = {{{0,100,200}},{{3,300,400}}};
    CServiceActors actors;
    if (!Check(actors.Register(actor,true) && actors.CanReply(1,164,264) && !actors.CanReply(1,165,264),
        "apply the inclusive NPC boundary to a kind-5 page")) return false;
    actor.html = 0;
    if (!Check(actors.Register(actor,true) && !actors.CanReply(2,100,200),
        "require positive HTML for an actionable kind-5 actor")) return false;

    WorldDestination destination;
    unsigned calls = 0;
    const std::array<std::uint32_t,3> sample{{1,0,64}};
    const auto draw = [&] { return sample[calls++ % sample.size()]; };
    if (!Check(ChooseNpcTravelDestination(actor,draw,destination) && calls == 3 &&
        destination.map == 3 && destination.x == 268 && destination.y == 432 && destination.z == 0,
        "draw configured index, inclusive negative X offset, then inclusive positive Y offset")) return false;
    actor.teleports[1][1] = -1;
    calls = 0;
    if (!Check(!ChooseNpcTravelDestination(actor,draw,destination) && calls == 1,
        "stop after choosing a disabled row")) return false;
    actor.teleports.resize(1);
    calls = 0;
    if (!Check(ChooseNpcTravelDestination(actor,draw,destination) && calls == 2 &&
        destination.map == 0 && destination.x == 69 && destination.y == 168,
        "skip the index draw for one ordinary destination")) return false;
    actor.teleports.clear();
    calls = 0;
    return Check(ChooseNpcTravelDestination(actor,draw,destination) && calls == 2 &&
        destination.map == 0 && destination.x == -31 && destination.y == -32,
        "use the zero-initialized default row before the map owner validates offsets");
}

bool CheckNpcScenario()
{
    using namespace mainsvrt;
    using namespace protocol::main_to_client::npc;
    ServiceActor actor{};
    actor.kind = service_actor_kind::timedScenario;
    actor.html = 85101;
    CServiceActors actors;
    if (!Check(actors.Register(actor, true) && actors.CanReply(1,64,64) && !actors.CanReply(1,64,65),
        "apply the inclusive boundary to a kind-6 NPC")) return false;
    actor.html = 0;
    if (!Check(actors.Register(actor, true) && !actors.CanReply(2,0,0),
        "require positive HTML for the kind-6 NPC")) return false;
    const auto frame = protocol::MakeServiceActorCreated(*actors.Find(1), scenarioActiveState);
    const std::array<std::uint8_t, 6> missing{{6,0,68,115,0x45,0x23}};
    const std::array<std::uint8_t, 6> started{{6,0,68,116,0x45,0x23}};
    const std::array<std::uint8_t, 6> ended{{6,0,68,117,0x45,0x23}};
    return Check(protocol::ReadU32(frame.data() + 24) == 16 && protocol::ReadU32(frame.data() + 28) == 0 &&
        protocol::EncodeNpcScenarioNotice(scenarioMissingItem,0x2345) == missing &&
        protocol::EncodeNpcScenarioNotice(scenarioStarted,0x2345) == started &&
        protocol::EncodeNpcScenarioNotice(scenarioEnded,0x2345) == ended,
        "encode active NPC appearance and exact scenario notice words");
}

} // namespace

bool RunWorldMapTests()
{
    if (!CheckNpcPageKinds() || !CheckNpcTravel() || !CheckNpcScenario()) return false;
    GeneratedMapFiles files;
    mainsvrt::CWorldMaps maps;
    if (!Check(files.Create() && maps.LoadTile(directory, 0, 0, 0, 0) && maps.LoadTile(directory, 31, 0, 63, 63),
               "load the two generated surface cells") || !CheckSubdivisionMasks(maps)) {
        return false;
    }
    if (!Check(maps.LoadTile(directory, 0, 0, 1, 0) &&
               maps.IsTileAvailable(0, pixelsPerCell, 0, 0),
               "non-one header loads zero-initialized attributes without a tile payload")) return false;

    mainsvrt::CWorldPopulation population(maps);
    mainsvrt::Monster center{1, 0, 128, 128, 10, 10, 1, 232, 0, 0, 1};
    mainsvrt::Monster ringFirst{2, 0, 96, 96, 10, 10, 1, 232, 0, 0, 1};
    mainsvrt::Monster ringLast{3, 0, 96, 96, 10, 10, 1, 232, 0, 0, 1};
    if (!Check(population.PlaceMonster(center) && population.PlaceMonster(ringFirst) && population.PlaceMonster(ringLast),
               "place monster-only ring candidates") ||
        !Check(population.FindMonsterInTileRings(128, 128, 5, [](std::uint32_t) { return true; }) == 3 &&
               population.FindMonsterInTileRings(128, 128, 5, [](std::uint32_t id) { return id != 3; }) == 2 &&
               population.FindMonsterInTileRings(128, 128, 5, [](std::uint32_t id) { return id == 1; }) == 0,
               "monster rings exclude center and scan reverse list order with predicate")) return false;
    if (!Check(population.Place(99, 0, 160, 96) &&
               population.FindPlayerInTileRings(128, 128, 5, [](std::uint32_t) { return true; }) == 99,
               "player ring lookup remains restricted to players")) return false;

    constexpr auto x = flaggedTileX * pixelsPerTile;
    constexpr auto y = flaggedTileY * pixelsPerTile;
    constexpr auto last = worldExtent - 1;
    mainsvrt::WorldPortal portal;
    portal.sourceMap=17; portal.left=2; portal.top=2; portal.right=3; portal.bottom=3;
    portal.destination={4, 1234, 5678, 99};
    maps.RegisterPortal(portal);
    mainsvrt::WorldPortal overlap=portal; overlap.destination.x=99;
    maps.RegisterPortal(overlap);
    const auto* found=maps.FindPortal(0,2*pixelsPerTile,2*pixelsPerTile);
    if (!Check(found && found->destination.map==4 && found->destination.x==1234 &&
               !maps.FindPortal(0,3*pixelsPerTile,2*pixelsPerTile) &&
               !maps.FindPortal(0,4*pixelsPerTile,2*pixelsPerTile),
               "portal tile flag, ordered rectangles and exclusive upper edge")) return false;
    maps.RegisterDestination("test",{0,11,22,33});
    maps.RegisterDestination("test",{0,44,55,66});
    const auto* destination=maps.FindDestination("test");
    if (!Check(destination && destination->x==11 && !maps.FindDestination("missing"),
               "first localized destination wins duplicate map insertion")) return false;
    return Check(!maps.IsTileAvailable(0, x, y, fullTileFlag) && !maps.IsTileAvailable(31, x, y, fullTileFlag) &&
                 maps.IsTileAvailable(0, x, y, otherTileFlag) && maps.IsTileAvailable(0, y, x, fullTileFlag),
                 "distinguish row order, attribute masks and shared surface IDs") &&
        Check(maps.ContainsPosition(0, x, y) && maps.ContainsPosition(31, x, y),
              "retain spatial presence on a blocked tile") &&
        Check(!maps.IsTileAvailable(0, 2 * pixelsPerCell, 0, 0) && !maps.IsTileAvailable(0, 0, pixelsPerCell, 0),
              "reject an absent cell beyond either boundary of the origin cell") &&
        Check(!maps.IsTileAvailable(0, 0xffffffffu, 0, 0) && !maps.IsTileAvailable(0, 0, 0x80000000u, 0) &&
              !maps.IsTileAvailable(0, worldExtent, last, 0) && !maps.IsTileAvailable(0, last, worldExtent, 0),
              "reject negative pixel bit patterns and pixels outside either axis") &&
        Check(maps.IsTileAvailable(0, last, last, 0) && maps.IsTileAvailable(31, last, last, 0) &&
              !maps.IsTileAvailable(31, last, last, fullTileFlag), "read the exact last pixel of the last cell") &&
        Check(!maps.IsTileAvailable(32, x, y, 0) && !maps.IsTileAvailable(255, last, last, 0) &&
              !maps.ContainsPosition(32, x, y), "reject higher map IDs in the surface lookup");
}
