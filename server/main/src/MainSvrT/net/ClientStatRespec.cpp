#include "ClientConnection.h"
#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/net/PlayerPropertySave.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/protocol/PlayerModifierPackets.h"
#include "mainsvrt/protocol/StatRespec.h"
#include "mainsvrt/world/StatRespec.h"

namespace mainsvrt {

bool CClientListener::ApplyStatRespecEffect(Connection& client,const StatRespecEffect& effect,bool apply)
{
    auto& profile=*client.loadedCharacter;
    bool queued=true;
    for(const auto& modifier:effect.modifiers) {
        if(!profile.EnsureModifierState())return false;
        profile.RefreshModifierSources();
        profile.modifiers.SetCurrentVitals(static_cast<std::int32_t>(profile.properties.currentHp),static_cast<std::int32_t>(profile.properties.currentMp));
        const auto result=profile.modifiers.Modify(modifier,apply);
        profile.properties.currentHp=static_cast<std::uint32_t>(profile.modifiers.CurrentHp());
        profile.properties.currentMp=static_cast<std::uint32_t>(profile.modifiers.CurrentMp());
        if(result.hasNotice) {
            const auto packet=protocol::EncodePlayerModifierNotice(result.notice,client.worldCharacterId);
            const auto& p=profile.properties;
            const bool written=result.notice.audience==PlayerModifierAudience::Sight
                ?BroadcastPlayerSightPacket(client,packet.data(),static_cast<DWORD>(packet.size()),p.x,p.y)
                :QueueOutput(client,packet.data(),static_cast<DWORD>(packet.size()),true);
            queued=written&&queued;
        }
        if(result.partyHpChanged)queued=QueuePartyMemberHealth(client,profile.MaximumHp())&&queued;
    }
    return queued;
}

bool CClientListener::HandleStatRespec(Connection& client)
{
    // The entered dispatcher owns the session lock. Keep the actual profile
    // alive through callback/queue operations instead of reloading by ID.
    const auto character=client.loadedCharacter;
    if(!character)return true;
    auto& profile=*character;
    StatRespecScroll scroll;
    if(!SelectStatRespecScroll(profile.inventory,scroll))return true;
    PlayerAttributeValues base;
    if(!StatRespecBaseAttributes(profile.characterClass,base))return false; // Unrecovered unchecked original class domain.
    bool queued=ConsumeOwnedItem(client,scroll.itemId,1,protocol::main_to_db::stat_respec::itemReason);

    // Buff65/67 carry type flags256, so both are rejected by~E0. Their removal
    // callback only deletes Data25; it does not clear general KO/death flags.
    // Fresh matching factory/removal proof: docs/reverse/stat-respec-marker-prerequisites.
    RemoveStateMarkers(client, true);
    auto& effects=profile.statRespec.effects;
    for(auto effect=effects.begin();effect!=effects.end();) {
        if(RetainStatRespecEffect(effect->type)){++effect;continue;}
        queued=ApplyStatRespecEffect(client,*effect,false)&&queued;
        effect=effects.erase(effect);
    }
    if(!ClearStatRespecChannels(profile))return false;
    for(const auto& effect:effects)queued=ApplyStatRespecEffect(client,effect,true)&&queued;
    AddStatRespecBaseChannels(profile);

    // The inventory retains its signed-IID order and all metadata. Invoke only
    // effect application: no load validation, DB4/5 or wear5/6 transitions.
    for(auto& item:profile.inventory) {
        if(!(item.info&protocol::item_info::equipped))continue;
        const auto definition=itemDefinitions_.Find(item.index,config_.country);
        if(item.weapon.present)queued=UpdateWeaponEquipment(client,item,definition.weapon,true)&&queued;
        else if(item.armor.present)queued=UpdateArmorEquipment(client,item,definition.armor,true)&&queued;
        else if(item.ornament)queued=ApplyOrnamentModifiers(client,item,true)&&queued;
        else if(item.cocoon.present)queued=ApplyCocoonWear(client,item.cocoon.grade,item.cocoon.species,true)&&queued;
    }
    for(unsigned slot=0;slot<84;++slot) {
        const auto passive=ReapplyStatRespecPassive(profile,static_cast<std::uint8_t>(slot));
        for(std::size_t index=0;index<passive.count;++index) {
            const auto packet=protocol::EncodePlayerModifierNotice(passive.notices[index],client.worldCharacterId);
            queued=QueueOutput(client,packet.data(),static_cast<DWORD>(packet.size()),true)&&queued;
        }
        if(passive.partyHpChanged)queued=QueuePartyMemberHealth(client,profile.MaximumHp())&&queued;
    }
    AssignStatRespecPoints(profile);
    const auto points=protocol::EncodeStatRespecPoints(profile.properties.propertyPoints);
    queued=QueueOutput(client,points.data(),static_cast<DWORD>(points.size()),true)&&queued;
    FinalizeStatRespec(profile);
    const auto properties=protocol::EncodeStatRespecSnapshot(profile);
    queued=QueueOutput(client,properties.data(),static_cast<DWORD>(properties.size()),true)&&queued;
    const auto completed=protocol::EncodeStatRespecCompleted();
    queued=QueueOutput(client,completed.data(),static_cast<DWORD>(completed.size()),true)&&queued;
    const bool saved=QueuePlayerPropertySave(database_,client.characterId,profile);
    return saved&&queued;
}
}
