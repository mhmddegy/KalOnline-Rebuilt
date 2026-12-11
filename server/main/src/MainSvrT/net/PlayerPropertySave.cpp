#include "mainsvrt/net/PlayerPropertySave.h"

#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/world/CharacterProfile.h"

#include <algorithm>

namespace mainsvrt {

bool QueuePlayerPropertySave(CDatabasePeer& database, std::uint32_t characterId, CharacterProfile& profile,
                             protocol::main_to_db::CharacterSaveMode mode)
{
    const auto mentoringReward = profile.pendingMentorReward;
    profile.pendingMentorReward = 0;
    profile.propertySaveCounter.Saved();
    const bool saved = database.SaveCharacterProperties(characterId, profile.properties, mode);
    // Original 4586A0 writes Data2, then saves the retained worn cocoon.
    const auto cocoon = std::find_if(profile.inventory.cbegin(), profile.inventory.cend(),
        [](const protocol::InventoryItem& item) {
            return item.cocoon.present && (item.info & protocol::item_info::equipped);
        });
    const bool progressSaved = cocoon == profile.inventory.cend() || database.SaveCocoonProgress(characterId, *cocoon);
    if (mentoringReward) {
        auto row = std::find_if(profile.mentoring.begin(), profile.mentoring.end(),
            [](const protocol::MentoringRelation& relation) { return relation.type == 0; });
        if (row == profile.mentoring.end()) {
            protocol::MentoringRelation balance;
            balance.type = 0;
            balance.characterId = mentoringReward;
            protocol::InsertMentoringRelation(profile.mentoring, std::move(balance));
            row = profile.mentoring.begin();
        } else {
            row->characterId += mentoringReward;
            if (static_cast<std::int32_t>(row->characterId) > 20000000) profile.mentorRewardLimit = true;
        }
        database.AddMentoringBalance(characterId, mentoringReward);
    }
    return saved && progressSaved;
}

} // namespace mainsvrt
