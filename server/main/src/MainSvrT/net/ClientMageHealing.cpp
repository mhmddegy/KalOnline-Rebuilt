#include "ClientConnection.h"

#include "mainsvrt/protocol/ActiveSkillPackets.h"
#include "mainsvrt/protocol/CharacterPropertyPackets.h"
#include "mainsvrt/protocol/CharacterSkills.h"
#include "mainsvrt/world/MageHealing.h"
#include "mainsvrt/world/SkillDefinitions.h"

#include <algorithm>
#include <array>
#include <utility>

namespace mainsvrt {

bool CClientListener::HandleMageHealing(Connection& client,std::uint8_t index,std::uint8_t row,
    const std::uint8_t* data,std::size_t size)
{
    auto& caster=*client.loadedCharacter;
    auto& mp=caster.properties.currentMp;
    const auto slot=protocol::FindPersistedSkillSlot(caster.skills,index);
    const auto* definition=skillDefinitions_.Find(caster.characterClass,index);
    if (slot==caster.skills.size() || !definition) return true;
    const auto skill=static_cast<MageHealingSkill>(index);
    const bool targeted=skill==MageHealingSkill::Targeted || skill==MageHealingSkill::Plus || skill==MageHealingSkill::Quick || skill==MageHealingSkill::Restoration || skill==MageHealingSkill::Instance;
    const bool partyHealing=skill==MageHealingSkill::Party || skill==MageHealingSkill::PartyPlus || skill==MageHealingSkill::PartyInstance;
    const auto rank=static_cast<std::uint32_t>(caster.skills[slot].level);
    const auto cost=MageHealingMpCost(skill,definition->mpCost,rank);
    const auto broadcast=[&](const auto& packet) {
        return BroadcastPlayerSightPacket(client,packet.data(),static_cast<DWORD>(packet.size()),
            caster.properties.x,caster.properties.y);
    };

    std::shared_ptr<Connection> target;
    if (targeted) {
        protocol::ActiveSkillRequest request{};
        if (!protocol::DecodeActiveSkillRequest(row,data,size,request)) return true;
        // Index10 resolves the DWORD as a player ID independently of the kind byte.
        target=FindRegisteredCharacter(request.targetId);
    }
    auto* recipient=targeted?target.get():&client;
    if (!recipient || !recipient->loadedCharacter || !caster.CanAttack() ||
        (caster.GeneralState()&character_state::skillBlocked) || !caster.weapon.itemId || static_cast<std::int32_t>(mp)<cost ||
        (targeted && (!recipient->loadedCharacter->CanAttack() ||
            recipient->loadedCharacter->properties.map!=caster.properties.map))) {
        if (skill==MageHealingSkill::Self || !definition->delay[0]) return true;
        return broadcast(protocol::EncodeActorAction(client.worldCharacterId,protocol::main_to_client::ActorAction::SkillAborted));
    }

    const auto interval=static_cast<std::uint32_t>(definition->delay[0])+static_cast<std::uint32_t>(definition->delay[1]);
    MageHealingEffect effect;
    const MageHealingInput input{tickSource_(),caster.skillDeadlines[index],interval,rank,caster.properties.level,
        caster.EffectiveAttribute(PlayerAttribute::Wisdom),recipient->loadedCharacter->MaximumHp()};
    if (!ResolveMageHealing(skill,input,[this]{return random_.Next();},effect)) return true;
    caster.skillDeadlines[index]=effect.nextDeadline;

    const auto amountFor=[&](const Connection& healed) {
        if (skill!=MageHealingSkill::PartyInstance) return effect.amount;
        const auto product=effect.amount*healed.loadedCharacter->MaximumHp();
        return static_cast<std::uint32_t>(static_cast<std::int32_t>(product)/100);
    };
    const auto heal=[&](Connection& healed,std::uint32_t amount) {
        auto& profile=*healed.loadedCharacter;
        const auto maximumHp=profile.MaximumHp();
        auto& hp=profile.properties.currentHp;
        hp=static_cast<std::uint32_t>((std::min)(static_cast<std::int32_t>(hp+amount),static_cast<std::int32_t>(maximumHp)));
        const auto vitality=protocol::EncodePropertyWord(protocol::character_property::currentHp,static_cast<std::uint16_t>(hp));
        const auto queued=QueueOutput(healed,vitality.data(),static_cast<DWORD>(vitality.size()),true);
        return QueuePartyMemberHealth(healed,maximumHp) && queued;
    };
    const auto announcePartyHeal=[&](const Connection& healed,std::uint32_t amount) {
        if (skill==MageHealingSkill::PartyPlus || skill==MageHealingSkill::PartyInstance) {
            const auto form=skill==MageHealingSkill::PartyPlus ? protocol::main_to_client::skill_effect::Form::PartyPlusHealing :
                protocol::main_to_client::skill_effect::Form::PartyInstanceHealing;
            return broadcast(protocol::EncodeAreaSkillDamage(index,client.worldCharacterId,healed.worldCharacterId,
                static_cast<std::uint16_t>(amount),0,form));
        }
        return broadcast(protocol::EncodePartyHealingEffect(index,client.worldCharacterId,healed.worldCharacterId,
            static_cast<std::uint16_t>(amount)));
    };

    bool queued=true;
    if (partyHealing && client.partyId) {
        std::array<std::shared_ptr<Connection>,protocol::maxPartyMembers> recipients{};
        std::size_t count=0;
        const auto party=parties_.find(client.partyId);
        if (party!=parties_.end()) {
            // Original prepends eligible retained members before writing any HP update.
            for (auto remaining=party->second.count;remaining;--remaining) {
                auto member=FindRegisteredCharacter(party->second.members[remaining-1]);
                if (!member || !member->loadedCharacter || !member->loadedCharacter->CanAttack()) continue;
                const auto& position=member->loadedCharacter->properties;
                if (InMagePartyHealingRange(caster.properties.x,caster.properties.y,position.x,position.y)) {
                    recipients[count++]=std::move(member);
                }
            }
        }
        for (std::size_t i=0;i<count;++i) {
            const auto amount=amountFor(*recipients[i]);
            queued=heal(*recipients[i],amount) && queued;
            queued=announcePartyHeal(*recipients[i],amount) && queued;
        }
    } else {
        const auto amount=amountFor(*recipient);
        queued=heal(*recipient,amount);
        if (partyHealing) queued=announcePartyHeal(*recipient,amount) && queued;
    }

    mp=static_cast<std::uint32_t>((std::max)(static_cast<std::int32_t>(mp-static_cast<std::uint32_t>(cost)),0));
    const auto mana=protocol::EncodePropertyWord(protocol::character_property::currentMp,static_cast<std::uint16_t>(mp));
    queued=QueueOutput(client,mana.data(),static_cast<DWORD>(mana.size()),true) && queued;
    const auto notice=protocol::EncodeSupportSkillResult(index,client.worldCharacterId,recipient->worldCharacterId,
        static_cast<std::uint8_t>(rank));
    return broadcast(notice) && queued;
}

} // namespace mainsvrt
