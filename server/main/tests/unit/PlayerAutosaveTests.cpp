#include "mainsvrt/net/PlayerPropertySave.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/world/CharacterProfile.h"

bool RunPlayerAutosaveTests()
{
    mainsvrt::CharacterProfile profile;
    for (std::uint32_t i=1;i<mainsvrt::periodicPlayerSaveVisits;++i) {
        if (profile.propertySaveCounter.Visit() || profile.propertySaveCounter.Count()!=i) return false;
    }
    if (!profile.propertySaveCounter.Visit() || profile.propertySaveCounter.Count()!=600) return false;
    // This real peer has no connected socket: its one-way write must fail.
    mainsvrt::CDatabasePeer unavailable;
    if (mainsvrt::QueuePlayerPropertySave(unavailable,8139,profile) || profile.propertySaveCounter.Count()!=0) return false;
    if (profile.propertySaveCounter.Visit() || profile.propertySaveCounter.Count()!=1) return false;
    if (mainsvrt::QueuePlayerPropertySave(unavailable,8139,profile,
            mainsvrt::protocol::main_to_db::CharacterSaveMode::LevelChanged) || profile.propertySaveCounter.Count()!=0) return false;
    for (std::uint32_t i=1;i<=600;++i) {
        if (profile.propertySaveCounter.Visit() != (i==600)) return false;
    }
    return true;
}
