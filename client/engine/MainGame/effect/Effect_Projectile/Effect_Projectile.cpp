#include "stdafx.h"
#include "../../kgamesys.h"
#include "../../kgamesysex.h"
#include "../../XSound.h"
#include "effect_projectile.h"
#include "../Effect_Sprite/Effect_Sprite.h"
#include "../Effect_Fx/Effect_Fx.h"
#include "../Effect_Polyline/Effect_Polyline.h"
#include "../Effect_Donut/Effect_Donut.h"
#include "../../GameData/GameCharacter.h"
#include "../../GameData/GameUser.h"
#include "../../GameData/GameMonster.h"
#include "../../GameData/GameEffect.h"
#include "../../D3DFramework/d3dfont.h"


//================================================================================================
//
// General Effect Class
//
//================================================================================================

class CGeneralEffect : public CBaseEffectEntity {
public:
	CGeneralEffect(int etype, bool selfDelete);

	virtual bool		OnCreate();
	virtual void		OnDestroy();

	virtual bool		FrameMove(float time);
	virtual void		Render();

	int					m_etype;
	bool				m_selfDelete;
	int					m_hParticle;
	int					m_hFx[3];
	XSound				*m_pSound;		
};

CGeneralEffect::CGeneralEffect(int etype, bool selfDelete)
{
	m_etype = etype;
	m_selfDelete = selfDelete;
	m_hParticle = -1;
	m_hFx[0] = -1;
	m_hFx[1] = -1;
	m_hFx[2] = -1;
}	

bool CGeneralEffect::OnCreate()
{
	CGameTarget *caster = CGame_Character::FindCharacter( m_casterID);
	CGameTarget *target = CGame_Character::FindCharacter( m_targetID);

	switch( m_etype)
	{
		case ET_HASTE:
			pG_EffectGroup.AddTarget("haste", m_targetID, &target->m_matrix, 0);
			return true;
		case ET_METAMO_FOG_YUNGSANG:
		case ET_METAMO_FOG_GUNCHI:
		case ET_METAMO_FOG_TUGUK:
			g_particleEntityManager.AddParticle("metamo_fog", *(D3DXVECTOR3 *)&caster->m_matrix._41);
			return true;
/*		case ET_YUNGSANG_FATAL_BLOW_PREP:
			if (!caster)
				return false;

			m_hParticle = g_particleEntityManager.AddParticleToTargetBone("yungsang_fatal_blow_prep", m_casterID, 4, D3DXVECTOR3(0, 0, 0), false);
			return true;*/
		case ET_YUNGSANG_FATAL_BLOW:
			if (!target)
				return false;

			g_particleEntityManager.AddParticleToTargetBone("yungsang_fatal_blow", m_targetID, 1, false, D3DXVECTOR3(0, 0, 0));

			if (caster)
				CGame_Character::ActionDamage(m_targetID, caster);
			return true;
/*		case ET_YUNGSANG_DEMOLITION_PREP:
			if (!caster)
				return false;

			m_hParticle = g_particleEntityManager.AddParticleToTargetBone("yungsang_demolition_prep", m_casterID, 3, D3DXVECTOR3(0, 0, -2), false);
			return true;*/
		case ET_YUNGSANG_DEMOLITION:
			if (!target)
				return false;

			g_particleEntityManager.AddParticleToTargetBone("yungsang_demolition", m_targetID, 1, false, D3DXVECTOR3(0, 0, 0));

			if (caster)
				CGame_Character::ActionDamage(m_targetID, caster);
			return true;
/*		case ET_TUGUK_GROUND_SPLINTER_PREP:
			m_hParticle = g_particleEntityManager.AddParticleToTargetBone("darkaura", m_casterID, 2, D3DXVECTOR3(0, 0, -4.5), false);
			return true;*/
/*		case ET_TUGUK_SHADOW_FANG_PREP:
			if (!caster)
				return false;
			m_hParticle = g_particleEntityManager.AddParticle("darkaura_ground", *(D3DXVECTOR3 *)&caster->m_matrix._41, false);
			return true;*/
		case ET_TUGUK_SHADOW_FANG:
			if (!caster)
				return false;
			g_particleEntityManager.AddParticle("shadowfang_crush", *(D3DXVECTOR3 *)&target->m_matrix._41);
			return true;
/*		case ET_GUNCHI_ICE_TEMPEST_PREP:
			if (!caster)
				return false;
			m_hParticle = g_particleEntityManager.AddParticleToTargetBone("gunchi_ice_tempest_prep", m_casterID, 2, D3DXVECTOR3(0, 0, 0), false);
			return true;
		case ET_GUNCHI_ICE_TEMPEST:
			if (!caster)
				return false;

			g_particleEntityManager.AddParticleToTargetBone("gunchi_ice_tempest_spark", m_casterID, 2, D3DXVECTOR3(0, 0, 0));
			g_particleEntityManager.AddParticleToTargetBone("gunchi_ice_tempest_snow", m_casterID, 2, D3DXVECTOR3(0, -10, 0));

			XSoundSystem::PlaySound("efs017", *target->GetEffectBoneTranslation(EFFECTBONE_HEAD), TRUE);
			return true;*/
		case ET_CHARGED_ARROW_PREP:
			m_hFx[0] = g_fxEntityManager.AddFxToTarget("effect_ef040", m_casterID, false);
			m_hFx[1] = g_fxEntityManager.AddFxToTarget("effect_ef040a", m_casterID, false);
			g_fxEntityManager.AddFxToTarget("effect_ef040b", m_casterID);
			return true;
		case ET_INFLECT_SURFFERING_PREP:
			m_hFx[0] = g_fxEntityManager.AddFxToTarget("effect_ef052", m_casterID, false);
			return true;
		case ET_INFLECT_SURFFERING:
			g_fxEntityManager.AddFxToTarget("effect_ef053a", m_casterID);
			g_fxEntityManager.AddFxToTarget("effect_ef053b", m_targetID);
			return true;
		case ET_CALL_LIGHTNING_PREP:		
			m_hFx[0] = g_fxEntityManager.AddFxToTarget("effect_ef074", m_casterID, false);
			m_hFx[1] = g_fxEntityManager.AddFxToTarget("effect_ef074_1", m_casterID, false);
			return true;
		case ET_CALL_LIGHTNING:
			g_fxEntityManager.AddFxToTarget("effect_ef075", m_targetID);
			g_fxEntityManager.AddFxToTarget("effect_ef075a", m_targetID);
			g_fxEntityManager.AddFxToTarget("effect_ef075b", m_targetID);
			g_fxEntityManager.AddFxToTarget("effect_ef075c", m_targetID);
			return true;
		case ET_ICE_LANCE_PREP:
			m_hFx[0] = g_fxEntityManager.AddFxToTarget("effect_ef080", m_casterID, false);
			m_hFx[1] = g_fxEntityManager.AddFxToTarget("effect_ef080_1", m_casterID, false);
			return true;
		case ET_ICE_LANCE:
			g_fxEntityManager.AddFxToTarget("effect_ef081a_ice1", m_targetID);
			g_fxEntityManager.AddFxToTarget("effect_ef081a_ice2", m_targetID);
			g_fxEntityManager.AddFxToTarget("effect_ef081a_ice3", m_targetID);
			g_fxEntityManager.AddFxToTarget("effect_ef081a_ice4", m_targetID);
			return true;
		case ET_EXPLOSION_PREP:
			m_hFx[0] = g_fxEntityManager.AddFxToTarget("effect_ef088", m_casterID, false);
			m_hFx[1] = g_fxEntityManager.AddFxToTarget("effect_ef088_1", m_casterID, false);
			return true;
		case ET_EXPLOSION:
			g_fxEntityManager.AddFxToTarget("effect_ef089a", m_targetID);
			g_fxEntityManager.AddFxToTarget("effect_ef089b", m_targetID);
			g_fxEntityManager.AddFxToTarget("effect_ef089c", m_targetID);
			return true;
		case ET_MESMERIZATION_PREP:
			m_hFx[0] = g_fxEntityManager.AddFxToTarget("effect_ef113", m_casterID, false);
			return true;
		case ET_MESMERIZATION:
			g_fxEntityManager.AddFxToTarget("effect_ef114", m_targetID);
			return true;
		case ET_UPPER_SMASH:
			g_fxEntityManager.AddFxToTarget("effect_ef019", m_casterID);
			return true;
		case ET_INFERNAL_ATTACK:
		case ET_INFERNAL_ATTACK_TH:
			g_fxEntityManager.AddFxToTarget("effect_ef021", m_casterID);
			g_fxEntityManager.AddFxToTarget("effect_strike01", m_targetID);
			return true;
		case ET_RAINFORCE_DEFENCE:
			g_fxEntityManager.AddFxToTarget("effect_ef024", m_targetID);
			return true;
		case ET_SPIRIT_BLAST_PREP:
			m_hFx[0] = g_fxEntityManager.AddFxToTarget("effect_ef115", m_casterID, false);
			return true;
		case ET_SNOW_FIELD_PREP:
			m_hFx[0] = g_fxEntityManager.AddFxToTarget("effect_ef082", m_casterID, false);
			return true;
		case ET_ENCHANT_WEAPON_PREP:
			m_hFx[0] = g_fxEntityManager.AddFxToTarget("effect_ef094", m_casterID, false);
			return true;
		case ET_AURA_OF_SHIELD_PREP: // 모든 종류의 중방의장 버프 시전 이펙트
			m_hFx[0] = g_fxEntityManager.AddFxToTarget("effect_ef098", m_casterID, false);
			return true;
		case ET_SNOW_FIELD:
			g_fxEntityManager.AddFxToTarget("effect_ef083", m_targetID);
			return true;
		case ET_ENCHANT_WEAPON:
			g_fxEntityManager.AddFxToTarget("effect_ef095", m_casterID);
			g_fxEntityManager.AddFxToTarget("effect_ef095a", m_targetID);
			return true;
		case ET_AURA_OF_SHIELD:
			g_fxEntityManager.AddFxToTarget("effect_ef099", m_casterID);
			g_fxEntityManager.AddFxToTarget("effect_ef099a", m_targetID);
			return true;
		case ET_CHANT_OF_HEALING:
			g_fxEntityManager.AddFxToTarget("effect_ef033", m_targetID);
			return true;
		//case ET_CHANT_OF_PROTECT:
		//	g_fxEntityManager.AddFxToTarget("effect_ef025", m_targetID);
		//	return true;		
		case ET_MESH_OF_SPEED:
			g_fxEntityManager.AddFxToTarget("effect_ef055", m_casterID);
			g_fxEntityManager.AddFxToTarget("effect_ef055a", m_targetID);
			return true;
		case ET_DARKNESS_VISION_PREP:
			m_hFx[0] = g_fxEntityManager.AddFxToTarget("effect_ef058", m_casterID, false);
			return true;
		case ET_DARKNESS_VISION:
			g_fxEntityManager.AddFxToTarget("effect_ef059", m_casterID);
			g_fxEntityManager.AddFxToTarget("effect_ef059a", m_targetID);
			return true;
		case ET_SHIELD_ATTACK:
			g_fxEntityManager.AddFxToTarget("effect_ef026", m_casterID);
			return true;
		case ET_DASH_PREP:
			m_hFx[0] = g_fxEntityManager.AddFxToTarget("effect_ef020", m_casterID, false);
			return true;
		case ET_PALSY_DAMAGE:
			g_fxEntityManager.AddFxToTarget("palsy dmg2", m_targetID);
			return true;
		case ET_BERSERK:
			g_fxEntityManager.AddFxToTarget("effect_ef023", m_casterID);
			return true;
		case ET_FULL_SWING:
			g_fxEntityManager.AddFxToTarget("effect_ef039", m_casterID);
			return true;
		case ET_SACRIFICE:
			g_fxEntityManager.AddFxToTarget("effect_ef027", m_casterID);
			g_fxEntityManager.AddFxToTarget("effect_ef027a", m_targetID);
			return true;
		case ET_CHANT_OF_LIGHTNING:
			g_fxEntityManager.AddFxToTarget("effect_ef028", m_casterID);
			return true;
		case ET_CHANT_OF_ICE:
			g_fxEntityManager.AddFxToTarget("effect_ef029", m_casterID);
			return true;
		case ET_CHANT_OF_FLAME:
			g_fxEntityManager.AddFxToTarget("effect_ef030", m_casterID);
			return true;		
		case ET_CHANT_OF_ACCURACY:
			g_fxEntityManager.AddFxToTarget("effect_ef031", m_casterID);
			return true;
		case ET_CHANT_OF_BATTLE:
			g_fxEntityManager.AddFxToTarget("effect_ef032", m_casterID);
			return true;
		case ET_CHANGE_TO_VITALITY_PREP:
			m_hFx[0] = g_fxEntityManager.AddFxToTarget("effect_ef034", m_casterID, false);
			return true;
		case ET_CHANGE_TO_VITALITY:
			g_fxEntityManager.AddFxToTarget("effect_ef035", m_casterID);
			return true;
		case ET_SHIELD_OF_RESILIENCE:
			g_fxEntityManager.AddFxToTarget("effect_ef036", m_casterID);
			return true;
		case ET_REINCARNATE_PREP:
			m_hFx[0] = g_fxEntityManager.AddFxToTarget("effect_ef037", m_casterID, false);
			return true;
		case ET_REINCARNATE:
			g_fxEntityManager.AddFxToTarget("effect_ef038", m_casterID);
			return true;
		case ET_RESIST_LIGHTNING:
			g_fxEntityManager.AddFxToTarget("effect_ef042", m_casterID);
			return true;
		case ET_RESIST_ICE:
			g_fxEntityManager.AddFxToTarget("effect_ef043", m_casterID);
			return true;
		case ET_RESIST_FIRE:
			g_fxEntityManager.AddFxToTarget("effect_ef044", m_casterID);
			return true;
		case ET_RESIST_CURSE:
			g_fxEntityManager.AddFxToTarget("effect_ef047", m_casterID);
			return true;
		case ET_RESIST_SPIRIT:
			g_fxEntityManager.AddFxToTarget("effect_ef048", m_casterID);
			return true;
		case ET_CLOUD_SIGHT:
			g_fxEntityManager.AddFxToTarget("effect_ef054", m_casterID);
			g_fxEntityManager.AddFxToTarget("effect_ef054a", m_targetID); // 빠졌음 확인할것
			return true;
		case ET_MESH_OF_CHANCE:
			g_fxEntityManager.AddFxToTarget("effect_ef060", m_casterID);
			g_fxEntityManager.AddFxToTarget("effect_ef060a", m_targetID);
			return true;
		case ET_MESH_OF_FORCE:
			g_fxEntityManager.AddFxToTarget("effect_ef061", m_casterID);
			g_fxEntityManager.AddFxToTarget("effect_ef061a", m_targetID);
			return true;
		case ET_MESH_OF_HEALTH:
			g_fxEntityManager.AddFxToTarget("effect_ef062", m_casterID);
			g_fxEntityManager.AddFxToTarget("effect_ef062a", m_targetID);
			return true;
		case ET_MESH_OF_AGILITY:
			g_fxEntityManager.AddFxToTarget("effect_ef063", m_casterID);
			g_fxEntityManager.AddFxToTarget("effect_ef063a", m_targetID);
			return true;
		case ET_CONSTRICT_MIND:
			g_fxEntityManager.AddFxToTarget("effect_ef064", m_casterID);
			g_fxEntityManager.AddFxToTarget("effect_ef064a", m_targetID);
			return true;
		case ET_CONSTRICT_WISDOM:
			g_fxEntityManager.AddFxToTarget("effect_ef065", m_casterID);
			g_fxEntityManager.AddFxToTarget("effect_ef065a", m_targetID);
			return true;
		case ET_SILENT_SHOT_PREP:
			m_hFx[0] = g_fxEntityManager.AddFxToTarget("effect_ef045", m_casterID, false);
			return true;
		case ET_EMERGENCY_ESCAPE:
			g_fxEntityManager.AddFxToTarget("effect_ef050", m_casterID);
			return true;
		case ET_MANA_BURN_PREP:
			m_hFx[0] = g_fxEntityManager.AddFxToTarget("effect_ef056", m_casterID, false);
			return true;
		case ET_VANISH_WALL:
			g_fxEntityManager.AddFxToTarget("effect_ef066", m_casterID);
			g_fxEntityManager.AddFxToTarget("effect_ef066a", m_targetID);
			return true;
		case ET_POISON_CLOUD_PREP:
			m_hFx[0] = g_fxEntityManager.AddFxToTarget("effect_ef067", m_casterID, false);
			return true;
		case ET_VANISH_CONFIDENCE:
			g_fxEntityManager.AddFxToTarget("effect_ef069", m_casterID);
			g_fxEntityManager.AddFxToTarget("effect_ef069a", m_targetID);
			return true;
		case ET_DESTROY_SIGHT_PREP:
			m_hFx[0] = g_fxEntityManager.AddFxToTarget("effect_ef070", m_casterID, false);
			return true;
		case ET_DESTROY_SIGHT:
			g_fxEntityManager.AddFxToTarget("effect_ef071", m_casterID);
			g_fxEntityManager.AddFxToTarget("effect_ef071a", m_targetID);
			return true;
		case ET_BENEFIT_ABLATION_PREP:
			m_hFx[0] = g_fxEntityManager.AddFxToTarget("effect_ef072", m_casterID, false);
			return true;
		case ET_BENEFIT_ABLATION:
			g_fxEntityManager.AddFxToTarget("effect_ef073", m_casterID);
			g_fxEntityManager.AddFxToTarget("effect_ef073a", m_targetID);
			return true;
		case ET_THUNDER:
			g_fxEntityManager.AddFxToTarget("effect_ef077a", m_targetID);
			return true;
		case ET_CHAIN_LIGHTNING_PREP:
			m_hFx[0] = g_fxEntityManager.AddFxToTarget("effect_ef077", m_casterID, false);
			return true;
		case ET_THUNDER_STORM_PREP:
			m_hFx[0] = g_fxEntityManager.AddFxToTarget("effect_ef078", m_casterID, false);
			return true;
		case ET_THUNDER_STORM:
			g_fxEntityManager.AddFxToTarget("effect_ef079", m_targetID);
			return true;
		case ET_ICE_REQUIEM_PREP:
			m_hFx[0] = g_fxEntityManager.AddFxToTarget("effect_ef084", m_casterID, false);
			return true;
		case ET_ICE_REQUIEM:
			g_fxEntityManager.AddFxToTarget("effect_ef085", m_casterID);
			g_fxEntityManager.AddFxToTarget("effect_ef085a", m_targetID);
			return true;
		case ET_ICE_STORM_PREP:
			m_hFx[0] = g_fxEntityManager.AddFxToTarget("effect_ef086", m_casterID, false);
			return true;
		case ET_EXPLOSIVE_BURST_PREP:
			m_hFx[0] = g_fxEntityManager.AddFxToTarget("effect_ef090", m_casterID, false);
			return true;
		case ET_EXPLOSIVE_BURST:
			g_fxEntityManager.AddFxToTarget("effect_ef091", m_targetID);
			return true;
		case ET_FIRE_RAIN_PREP:
			m_hFx[0] = g_fxEntityManager.AddFxToTarget("effect_ef092", m_casterID, false);
			return true;
		case ET_BLESSED_STRENGTH:
			g_fxEntityManager.AddFxToTarget("effect_ef100", m_casterID);
			g_fxEntityManager.AddFxToTarget("effect_ef100b", m_targetID);
			return true;
		case ET_BLESSED_HEALTH:
			g_fxEntityManager.AddFxToTarget("effect_ef101", m_casterID);
			g_fxEntityManager.AddFxToTarget("effect_ef101a", m_targetID);
			return true;
		case ET_BLESSED_DEXTURITY:
			g_fxEntityManager.AddFxToTarget("effect_ef102", m_casterID);
			g_fxEntityManager.AddFxToTarget("effect_ef102a", m_targetID);
			return true;
		case ET_BLESSED_INTELIGENCE:
			g_fxEntityManager.AddFxToTarget("effect_ef103", m_casterID);
			g_fxEntityManager.AddFxToTarget("effect_ef103b", m_targetID);
			return true;
		case ET_ANGELIC_DEXTURITY:
			g_fxEntityManager.AddFxToTarget("effect_ef104", m_casterID);
			g_fxEntityManager.AddFxToTarget("effect_ef104a", m_targetID);
			return true;		
		case ET_PURGE_PREP:
			m_hFx[0] = g_fxEntityManager.AddFxToTarget("effect_ef111", m_casterID, false);
			return true;
		case ET_PURGE:
			g_fxEntityManager.AddFxToTarget("effect_ef112", m_casterID);
			g_fxEntityManager.AddFxToTarget("effect_ef112a", m_targetID);
			return true;
		case ET_AMNESIA_PREP:
			m_hFx[0] = g_fxEntityManager.AddFxToTarget("effect_ef117", m_casterID, false);
			return true;
		case ET_AMNESIA:
			g_fxEntityManager.AddFxToTarget("effect_ef118", m_casterID);
			g_fxEntityManager.AddFxToTarget("effect_ef118a", m_targetID);
			return true;
		case ET_CRITICAL_CHANCE:
		case ET_WILD_STRENGTH:
		case ET_WILD_ACCURACY:
			g_particleEntityManager.AddParticleToTargetBone("resurrection_p", m_targetID, EFFECTBONE_SPINE1, false, D3DXVECTOR3(0, 0, 0));
			return true;
		case ET_TAUNT:
			g_particleEntityManager.AddParticleToTargetBone("taunt", m_targetID, EFFECTBONE_SPINE1, false, D3DXVECTOR3(0, 0, 0));
			return true;
		case ET_LIGHTNING_IMPACT:
			g_particleEntityManager.AddParticle("lightning_impact", *target->GetEffectBoneTranslation(EFFECTBONE_SPINE1));
			XSoundSystem::PlaySound("efs021", *target->GetEffectBoneTranslation(EFFECTBONE_SPINE1), TRUE);
			return true;
		case ET_DOKKEBI_ANGER_PREP:				// 도깨비의 분노
			m_hFx[0] = g_fxEntityManager.AddFxToTarget("Doggaebi_05", m_casterID, false);
			return true;
		case ET_DOKKEBI_FURY_PREP:				// 도깨비의 진노
			m_hFx[0] = g_fxEntityManager.AddFxToTarget("Doggaebi_45", m_casterID, false);
			return true;
		case ET_DOKKEBI_SUMMON_PREP:			// 도깨비의 소환
			m_hFx[0] = g_fxEntityManager.AddFxToTarget("Doggaebi_23", m_casterID, false);
			return true;
		case ET_DOKKEBI_SLAM_GROUND_PREP:		// 대지의 땅울림
			m_hFx[0] = g_fxEntityManager.AddFxToTarget("Doggaebi_19", m_casterID, false);
			return true;
		case ET_DOKKEBI_TELEPORT_PREP:			// 공간이동
			m_hFx[0] = g_fxEntityManager.AddFxToTarget("Doggaebi_16", m_casterID, false);
			g_fxEntityManager.AddFxToTarget("Doggaebi_12", m_targetID, false);
			return true;
		case ET_DOKKEBI_SUCK_SOUL_FIRE_PREP:	// 혼불 흡수
			m_hFx[0] = g_fxEntityManager.AddFxToTarget("Doggaebi_13", m_casterID, false);
			XSoundSystem::PlaySound("ursinsuck", *caster->GetEffectBoneTranslation(EFFECTBONE_SPINE1), TRUE);
			return true;
		case ET_DOKKEBI_MOON_SKIN_PREP:			// 도깨비 달의 외피
			m_hFx[0] = g_fxEntityManager.AddFxToTarget("Doggaebi_10", m_casterID, false);
			return true;
		case ET_DOKKEBI_PROTECTION_OF_MOON_PREP:// 달의 보호
			m_hFx[0] = g_fxEntityManager.AddFxToTarget("Doggaebi_50", m_casterID, false);
			return true;
		case ET_DOKKEBI_SUBLIMATION_PREP:		// 승화
			m_hFx[0] = g_fxEntityManager.AddFxToTarget("Doggaebi_48", m_casterID, false);
			return true;
		case ET_DOKKEBI_SUBLIMATION_PREP_DAMAGE:// 승화 데미지
			return true;
		case ET_DOKKEBI_ANGER:					// 도깨비의 분노
			g_fxEntityManager.AddFxToTarget("Doggaebi_11", m_casterID);
			return true;
		case ET_DOKKEBI_ANGER_DAMAGE:			// 도깨비의 분노 데미지
			return true;
		case ET_DOKKEBI_FURY:					// 도깨비의 진노
			g_fxEntityManager.AddFxToTarget("Doggaebi_46", m_casterID);
			return true;
		case ET_DOKKEBI_FURY_DAMAGE:			// 도깨비의 진노 데미지
			return true;
		case ET_DOKKEBI_SUMMON:					// 도깨비의 소환
			g_fxEntityManager.AddFxToTarget("Doggaebi_24", m_targetID);
			return true;
		case ET_DOKKEBI_SLAM_GROUND:			// 대지의 땅울림 
			g_fxEntityManager.AddFxToTarget("Doggaebi_01", m_casterID);
			return true;
		case ET_DOKKEBI_TELEPORT:				// 공간이동
			g_fxEntityManager.AddFxToTarget("Doggaebi_12", m_casterID);
			return true;		
		case ET_DOKKEBI_MOON_SKIN:				// 도깨비 달의 외피
			g_fxEntityManager.AddFxToTarget("Doggaebi_07", m_casterID);
			return true;
		case ET_DOKKEBI_PROTECTION_OF_MOON:		// 달의 보호
			g_fxEntityManager.AddFxToTarget("Doggaebi_21", m_casterID);
			return true;
		case ET_DOKKEBI_SUBLIMATION:			// 승화 
			g_fxEntityManager.AddFxToTarget("Doggaebi_47", m_casterID);
			return true;
		case ET_DOKKEBI_SUBLIMATION_DAMAGE:		// 승화 데미지
			return true;
		case ET_DOKKEBI_POKJU_PREP:				// 도깨비의 폭주
			return true;
		case ET_DOKKEBI_POKJU:					// 도깨비의 폭주 데미지
			g_fxEntityManager.AddFxToTarget("Doggaebi_57", m_targetID);
			XSoundSystem::PlaySound("ursinimpact", *target->GetEffectBoneTranslation(EFFECTBONE_SPINE1), TRUE);
			return true;
		case ET_IGNITION:
			g_particleEntityManager.AddParticleToTargetBone("MonTargetHit_017", m_targetID, 1, false, D3DXVECTOR3(0,0,0));			
			return true;
		case ET_PURGATORIAL_FLAME:
			g_fxEntityManager.AddFxToTarget("MonTargetHit_021", m_targetID);
			return true;
		case ET_ITEMMIXING_FLAME: // 조합 시스템
			g_fxEntityManager.AddFxToTarget("MonTargetHit_022", m_targetID);
			return true;
		case ET_ITEMMIXING_ICE:
			g_fxEntityManager.AddFxToTarget("MonTargetHit_022", m_targetID);
			return true;
		case ET_ITEMMIXING_LIGHT:
			g_fxEntityManager.AddFxToTarget("MonTargetHit_022", m_targetID);
			return true;
		case ET_ITEMMIXING_POISON:
			g_fxEntityManager.AddFxToTarget("MonTargetHit_022", m_targetID);
			return true;
		case ET_ITEMMIXING_PARAL:
			g_fxEntityManager.AddFxToTarget("MonTargetHit_022", m_targetID);
			return true;
		case ET_MONSTER_SAMURAI:		// 사무라이 검기 
			g_particleEntityManager.AddParticleToTargetBone("MonTargetHit_001", m_targetID, 1, false, D3DXVECTOR3(0,0,0));
			return true;
		case ET_MONSTER_VACUUM:		// 진공파
//			g_particleEntityManager.AddParticleToTargetBone("iland02", m_targetID, -1, false, D3DXVECTOR3(0,0,0));
			g_fxEntityManager.AddFxToTarget("iland02", m_casterID);
			return true; 
//		case ET_MONSTER_SOULOFGOUND:					
//			break;
//		case ET_MONSTER_YAMATOBLAST:		// 야마토의 폭발			
//			break;
//		case ET_MONSTER_YAMATOBLAST2:		// 야마토의 폭발 광역			
//			break;
//		case ET_MONSTER_KIHONSOOL:			// 귀혼술... 
//			break;
		case ET_MONSTER_SOULOFGOUND:		// 대지의 혼 
			g_fxEntityManager.AddFxToTarget("island_boss02", m_targetID);
			break;
		case ET_MONSTER_WOLFRPARED:
			g_fxEntityManager.AddFxToTarget("test_wolf_skill", m_targetID);
			break;		


	}

	return false;
}

void CGeneralEffect::OnDestroy()
{
	if (m_hParticle != -1)
		g_particleEntityManager.RemoveParticle(m_hParticle, false);
	if (m_hFx[0] != -1)
		g_fxEntityManager.RemoveFx(m_hFx[0]);
	if (m_hFx[1] != -1)
		g_fxEntityManager.RemoveFx(m_hFx[1]);
	if (m_hFx[2] != -1)
		g_fxEntityManager.RemoveFx(m_hFx[2]);
}

bool CGeneralEffect::FrameMove(float time)
{
	if (!m_selfDelete)
		return true;

	return false;
}

void CGeneralEffect::Render()
{
}

//================================================================================================
//
// 뇌격술 (Lightning)
//
//================================================================================================

#define LIGHTNING_MAX_POINTS		24
#define LIGHTNING_SEGMENT_LENGTH	18.f
#define LIGHTNING_JIGGLE_OFFSET		3.5f

class CLightning : public CBaseEffectEntity {
public:
	CLightning(effectType_t type);

	virtual bool		FrameMove(float time);
	virtual void		Render();

	virtual bool		OnCreate();
	virtual void		OnDestroy();

	effectType_t		m_effectType;
	polyLinePoint_t		m_points[2][LIGHTNING_MAX_POINTS];	
	float				m_liveTime;
	float				m_time;
	int					m_count;
	float				m_lightningWidth;

	CTexture			*m_texture;	
};

CLightning::CLightning(effectType_t type)
{
	m_effectType = type;
}

bool CLightning::OnCreate()
{
	CGameTarget *player;
	CGameTarget *target;
	D3DXVECTOR3	pos;
	char		*textureName;
	char		*spriteName[2];
	char		*soundName;

	player = CGame_Character::FindCharacter(m_casterID);
	target = CGame_Character::FindCharacter(m_targetID);
	if (!target || !player)
		return false;

	m_liveTime = 1.0f;
	m_time = 0.f;

	switch (m_effectType)
	{
		case ET_LIGHTNING:
		case ET_SPARK:
			textureName = "Data\\Effect\\Tex\\Lightning.dds";
			spriteName[0] = "lightning_flare";
			spriteName[1] = "lightning_impact";
			soundName = "efs021";
			m_lightningWidth = 3.5f;
			break;
		case ET_LIGHTNING_RED:
			textureName = "Data\\Effect\\Tex\\LightningRed.dds";
			spriteName[0] = "lightningRed_flare";
			spriteName[1] = "lightningRed_impact";
			soundName = "efs021";
			m_lightningWidth = 3.5f;
			break;
		case ET_SPIRIT_BLAST:
			textureName = "Data\\Effect\\Tex\\Lightning02.dds";
			spriteName[0] = "Player_EF_code_EF106";
			spriteName[1] = "lightning_impact";
			soundName = "efs021";
			m_lightningWidth = 3.5f;
			break;
		case ET_MANA_BURN:
			textureName = "Data\\Effect\\Tex\\LightningRed.dds";
			spriteName[0] = "lightningRed_flare";
			spriteName[1] = "lightningRed_impact";
			soundName = "efs021";
			m_lightningWidth = 3.5f;
			break;
		case ET_MONSTER_DEATHPERFECTION:
			textureName = "Data\\Effect\\Tex\\Lightning01.dds";
			spriteName[0] = "lightning_flare01";
			spriteName[1] = "lightning_impact01";
			soundName = "efs027";
			m_lightningWidth = 10.0f;
			break;
		case ET_MONSTER_LIGHTNING:
		case ET_MONSTER_SPARK:
			textureName = "Data\\Effect\\Tex\\ef_image000471.dds";
			spriteName[0] = "MonTargetHit_028";
			spriteName[1] = "MonTargetHit_029";
			soundName = "efs021";
			m_lightningWidth = 2.5f;
			break;

	}

	XSystem::SetPath(0, "");
	m_texture = CTexture::Load(textureName, 0);

	g_particleEntityManager.AddParticleToTargetBone(spriteName[0], m_casterID, EFFECTBONE_EFFECT, false, D3DXVECTOR3(0, 0, 0));
	g_particleEntityManager.AddParticle(spriteName[1], *target->GetEffectBoneTranslation(EFFECTBONE_SPINE1));	

	XSoundSystem::PlaySound(soundName, *player->GetEffectBoneTranslation(EFFECTBONE_EFFECT), TRUE);

	if (m_effectType == ET_SPARK || m_effectType == ET_MONSTER_SPARK)
		m_count = 2;
	else
		m_count = 1;
	
	return true;
}
void CLightning::OnDestroy()
{
	m_texture->Release();	
}

bool CLightning::FrameMove(float time)
{
	CGameTarget *target, *player;

	player = CGame_Character::FindCharacter(m_casterID);
	target = CGame_Character::FindCharacter(m_targetID);
	if (!player || !target)
		return false;

	m_time += time;
	if (m_time >= m_liveTime)
		return false;

	return true;
}
void CLightning::Render()
{
	CGameTarget *target, *player;
	D3DXMATRIX	mat;
	D3DXVECTOR3	vec;
	D3DXVECTOR3	v, start, end;
	D3DXVECTOR3	tmp;
	float		len;
	int			numPoints;
	int			i, j;

	player = CGame_Character::FindCharacter(m_casterID);
	target = CGame_Character::FindCharacter(m_targetID);
	
	if (!player || !target)
		return;
	
	start = *player->GetEffectBoneTranslation(EFFECTBONE_EFFECT);
	end = *target->GetEffectBoneTranslation(EFFECTBONE_SPINE1);

	vec = end - start;
	len = D3DXVec3Length(&vec);
	numPoints = max(3, min(LIGHTNING_MAX_POINTS, (int)(len / LIGHTNING_SEGMENT_LENGTH)));

	// normalize
	D3DXVec3Scale(&vec, &vec, 1.f/len);

	for (j=0; j < m_count; j++)
	{
		for (i=0; i < numPoints; i++)
		{
			m_points[j][i].alpha = (m_liveTime - m_time) / m_liveTime;
			m_points[j][i].point = start + (end - start) * ((float)i / (numPoints-1));

			if (i != 0 && i != numPoints-1)
			{
				v.x = RANDOM_FLOAT(-1.f, 1.f);
				v.y = RANDOM_FLOAT(-1.f, 1.f);
				v.z = RANDOM_FLOAT(-1.f, 1.f);
				D3DXVec3Cross(&tmp, &v, &vec);
				D3DXVec3Normalize(&tmp, &tmp);
				D3DXVec3Scale(&tmp, &tmp, LIGHTNING_JIGGLE_OFFSET);

				m_points[j][i].point += tmp;
			}
		}
	}

	D3DXMatrixIdentity(&mat);
	XSystem::m_pDevice->SetTransform(D3DTS_WORLD, &mat);

	XSystem::m_pDevice->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
	XSystem::m_pDevice->SetRenderState(D3DRS_LIGHTING, FALSE);

	XSystem::m_pDevice->SetVertexShader(0);
//	XSystem::m_pDevice->SetVertexDeclaration(0);

	for (i=0; i < m_count; i++)
	{
		XSystem::m_pDevice->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_ONE);
		XSystem::m_pDevice->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_ONE);
		XSystem::m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE,TRUE);
		XSystem::m_pDevice->SetRenderState(D3DRS_ALPHATESTENABLE,FALSE);
		XSystem::m_pDevice->SetRenderState(D3DRS_ZWRITEENABLE,FALSE);

		DrawPolyLine(m_points[i], numPoints, m_texture, D3DCOLOR_XRGB(255, 255, 255), 4.f, m_lightningWidth, -m_time*4);

		XSystem::m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE,FALSE);
		XSystem::m_pDevice->SetRenderState(D3DRS_ALPHATESTENABLE,FALSE);
		XSystem::m_pDevice->SetRenderState(D3DRS_ZWRITEENABLE,TRUE);
	}
	
	XSystem::m_pDevice->SetRenderState(D3DRS_LIGHTING, TRUE);
	XSystem::m_pDevice->SetRenderState(D3DRS_CULLMODE, D3DCULL_CCW);
}

//================================================================================================
//
// 충격술 시전 준비 (Lightning Impact Preparation)
//
//================================================================================================

class CLightningImpactPrep : public CBaseEffectEntity {
public:
	virtual bool		FrameMove(float time);
	virtual void		Render();

	virtual bool		OnCreate();
	virtual void		OnDestroy();

	polyLinePoint_t		m_polyLinePoints[2][16];
	int					m_numPoints;
	CTexture			*m_texture;
	float				m_angles[2];
	float				m_time;
};

bool CLightningImpactPrep::OnCreate()
{
	CGameTarget *player;
	D3DXVECTOR3 vec;
	int i, j;

	player = CGame_Character::FindCharacter(m_casterID);
	if (!player)
		return false;
	
	m_time = 0.f;
	m_angles[0] = 0.f;
	m_angles[1] = D3DX_PI;

	m_numPoints = sizeof(m_polyLinePoints[0]) / sizeof(m_polyLinePoints[0][0]);

	XSystem::SetPath(0, "");
	m_texture = CTexture::Load("Data\\Effect\\Tex\\Lightning.dds", 0);

	for (i=0; i < 2; i++)
	{	
		for (j=0; j < m_numPoints; j++)
		{
			m_polyLinePoints[i][j].point = *player->GetEffectBoneTranslation(EFFECTBONE_EFFECT);
			m_polyLinePoints[i][j].alpha = 1.f;
		}
	}

	XSoundSystem::PlaySound("efs020", *player->GetEffectBoneTranslation(EFFECTBONE_EFFECT), TRUE);

	return true;
}
void CLightningImpactPrep::OnDestroy()
{
	m_texture->Release();
}

bool CLightningImpactPrep::FrameMove(float time)
{
	if (!CGame_Character::FindCharacter(m_targetID))
		return false;

	m_time += time;

	m_angles[0] += time * 12;
	m_angles[1] -= time * 12;

	return true;
}
void CLightningImpactPrep::Render()
{
	CGameTarget *player;
	D3DXMATRIX	rot;
	D3DXVECTOR3	vec;
	int			i, j;

	player = CGame_Character::FindCharacter(m_casterID);
	if (!player)
	{
		g_effectEntityManager.PostDeleteEffect(this);
		return;
	}

	for (i = 0; i < 2; i++)
	{
		// 잔상 복사
		for (j = m_numPoints-1; j > 0; j--)
		{
			m_polyLinePoints[i][j].point = m_polyLinePoints[i][j-1].point;
			m_polyLinePoints[i][j].alpha = 1.f;// - ((float)j / (float)(m_numPoints-1));
		}

		if (i == 0)
		{		
			D3DXMatrixRotationYawPitchRoll(&rot, m_time, 0.f, m_angles[i]);
			vec = D3DXVECTOR3(2.f, 0.f, 0.f);
		}
		else
		{
			D3DXMatrixRotationYawPitchRoll(&rot, m_time, m_angles[i], 0.f);
			vec = D3DXVECTOR3(0.f, 0.f, 2.f);
		}

		D3DXVec3TransformCoord(&vec, &vec, &rot);

		m_polyLinePoints[i][0].point = *player->GetEffectBoneTranslation(EFFECTBONE_EFFECT) + vec;
		m_polyLinePoints[i][0].alpha = 1.f;

		XSystem::m_pDevice->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_ONE);
		XSystem::m_pDevice->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_ONE);
		XSystem::m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE,TRUE);
		XSystem::m_pDevice->SetRenderState(D3DRS_ALPHATESTENABLE,FALSE);
		XSystem::m_pDevice->SetRenderState(D3DRS_ZWRITEENABLE,FALSE);
		
		DrawPolyLine(m_polyLinePoints[i], m_numPoints, m_texture, D3DCOLOR_XRGB(50, 150, 255), (float)m_numPoints, 0.5f);

		XSystem::m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE,FALSE);
		XSystem::m_pDevice->SetRenderState(D3DRS_ALPHATESTENABLE,FALSE);
		XSystem::m_pDevice->SetRenderState(D3DRS_ZWRITEENABLE,TRUE);
	}
}

//================================================================================================
//
// 명상 (Meditation)
//
//================================================================================================

class CMeditation : public CBaseEffectEntity {
public:
	virtual bool		FrameMove(float time);
	virtual void		Render();

	virtual bool		OnCreate();
	virtual void		OnDestroy();

	polyLinePoint_t		m_polyLinePoints[2][16];
	int					m_numPoints;
	CTexture			*m_texture;
	float				m_angles[2];
	float				m_time;
	float				m_lifeTime;
};

bool CMeditation::OnCreate()
{
	D3DXVECTOR3 vec;
	int i, j;
	
	m_lifeTime = 10.f;
	m_time = 0.f;
	m_angles[0] = 0.f;
	m_angles[1] = D3DX_PI * 0.5f;

	m_numPoints = sizeof(m_polyLinePoints[0]) / sizeof(m_polyLinePoints[0][0]);

	XSystem::SetPath(0, "");
	m_texture = CTexture::Load("Data\\Effect\\Tex\\GenericGlow.dds", 0);

	for (i=0; i < 2; i++)
	{
		for (j=0; j < m_numPoints; j++)
		{
			m_polyLinePoints[i][j].point = D3DXVECTOR3(0, 0, 0);
			m_polyLinePoints[i][j].alpha = 1.f;
		}
	}

	return true;
}
void CMeditation::OnDestroy()
{
	m_texture->Release();
}

bool CMeditation::FrameMove(float time)
{
	m_time += time;
	if (m_time > m_lifeTime)
		return false;
	
	m_angles[0] += time * 8;
	m_angles[1] += time * 8;

	return true;
}
void CMeditation::Render()
{
	CGameTarget *target;
	D3DXMATRIX	rot;
	D3DXVECTOR3	vec;
	int			i, j;

	target = CGame_Character::FindCharacter(m_casterID);
	if (!target)
	{
		g_effectEntityManager.PostDeleteEffect(this);
		return;
	}

	for (i = 0; i < 2; i++)
	{
		// 잔상 복사
		for (j = m_numPoints-1; j > 0; j--)
		{
			m_polyLinePoints[i][j].point = m_polyLinePoints[i][j-1].point;
			m_polyLinePoints[i][j].alpha = 1.f - (m_time / m_lifeTime);
		}

		if (i == 0)
		{
			float s = sinf(m_time);
			D3DXMatrixRotationY(&rot, m_angles[i]);
			vec = D3DXVECTOR3(1.f + (1.f - abs(s)) * 7.f, 8.f*s, 0.f);
		}
		else
		{
			float s = -sinf(m_time);
			D3DXMatrixRotationY(&rot, m_angles[i]);
			vec = D3DXVECTOR3(1.f + (1.f - abs(s)) * 7.f, 8.f*s, 0.f);
		}

		D3DXVec3TransformCoord(&vec, &vec, &rot);

		m_polyLinePoints[i][0].point = vec + D3DXVECTOR3(0.f, -3.f, 0.f);
		m_polyLinePoints[i][0].alpha = 1.f - (m_time / m_lifeTime);

		for (j = 0; j < m_numPoints; j++)
			m_polyLinePoints[i][j].point += *target->GetEffectBoneTranslation(EFFECTBONE_SPINE1);

		XSystem::m_pDevice->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_ONE);
		XSystem::m_pDevice->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_ONE);
		XSystem::m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE,TRUE);
		XSystem::m_pDevice->SetRenderState(D3DRS_ALPHATESTENABLE,FALSE);
		XSystem::m_pDevice->SetRenderState(D3DRS_ZWRITEENABLE,FALSE);
		
		DrawPolyLine(m_polyLinePoints[i], m_numPoints, m_texture, D3DCOLOR_XRGB(127, 255, 100), (float)m_numPoints, 1.0f);

		XSystem::m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE,FALSE);
		XSystem::m_pDevice->SetRenderState(D3DRS_ALPHATESTENABLE,FALSE);
		XSystem::m_pDevice->SetRenderState(D3DRS_ZWRITEENABLE,TRUE);

		for (j = 0; j < m_numPoints; j++)
			m_polyLinePoints[i][j].point -= *target->GetEffectBoneTranslation(EFFECTBONE_SPINE1);
	}
}

//================================================================================================
//
// 회복술 (Healing)
//
//================================================================================================

class CHealing : public CBaseEffectEntity {
public:
	CHealing(effectType_t type);

	virtual bool		FrameMove(float time);
	virtual void		Render();

	virtual bool		OnCreate();
	virtual void		OnDestroy();

	effectType_t	m_type;
	D3DXVECTOR3			m_pos;
	CTexture			*m_texture;
	float				m_lifeTime;
	float				m_time;	
};

CHealing::CHealing(effectType_t type)
{
	m_type = type;
}

bool CHealing::OnCreate()
{
	CGameTarget *target = CGame_Character::FindCharacter(m_targetID);
	if (!target)
		return false;

	XSystem::SetPath(0, "");
	m_texture = CTexture::Load("Data\\Effect\\Tex\\healing.dds", 0);

	g_particleEntityManager.AddParticle("healing", *(D3DXVECTOR3 *)&target->m_matrix._41);	

	XSoundSystem::PlaySound("efs022", *(D3DXVECTOR3 *)&target->m_matrix._41, TRUE);

	m_lifeTime = 2.0f;
	m_time = 0.f;

	return true;
}
void CHealing::OnDestroy()
{
	m_texture->Release();
}

bool CHealing::FrameMove(float time)
{
	CGameTarget *target = CGame_Character::FindCharacter(m_targetID);
	if (!target)
		return false;

	m_time += time;
	if (m_time > m_lifeTime)
		return false;

	m_pos = *(D3DXVECTOR3 *)&target->m_matrix._41;

	return true;
}
void CHealing::Render()
{
	float		alpha;
	
	if (m_time * 2.f < m_lifeTime)
		alpha = 2.f * m_time / m_lifeTime;
	else
		alpha = 2.f - 2.f * m_time / m_lifeTime;

	DrawDonut(m_pos, 5.f, 5.f, 0.f, 30.f, 4, m_texture, D3DCOLOR_XRGB(255, 255, 255), alpha, 4.f, m_time);
}

//================================================================================================
//
// 소생술 준비 (Resurrection Preparation)
//
//================================================================================================

class CResurrectionPrep : public CBaseEffectEntity {
public:
	virtual bool		FrameMove(float time);
	virtual void		Render();

	virtual bool		OnCreate();
	virtual void		OnDestroy();

	polyLinePoint_t		m_polyLinePoints[2][16];
	int					m_numPoints;
	CTexture			*m_texture;
	float				m_angles[2];
	float				m_time;
};

bool CResurrectionPrep::OnCreate()
{
	CGameTarget *player;
	D3DXVECTOR3 vec;
	int i, j;

	player = CGame_Character::FindCharacter(m_casterID);
	if (!player)
		return false;

	m_time = 0.f;
	m_angles[0] = 0.f;
	m_angles[1] = D3DX_PI;

	m_numPoints = sizeof(m_polyLinePoints[0]) / sizeof(m_polyLinePoints[0][0]);

	XSystem::SetPath(0, "");
	m_texture = CTexture::Load("Data\\Effect\\Tex\\GenericGlow.dds", 0);
	
	for (i=0; i < 2; i++)
	{	
		for (j=0; j < m_numPoints; j++)
		{
			m_polyLinePoints[i][j].point = *player->GetEffectBoneTranslation(EFFECTBONE_EFFECT);
			m_polyLinePoints[i][j].alpha = 1.f;
		}
	}

	return true;
}
void CResurrectionPrep::OnDestroy()
{
	m_texture->Release();
}

bool CResurrectionPrep::FrameMove(float time)
{
	if (!CGame_Character::FindCharacter(m_targetID))
		return false;
	
	m_time += time;

	m_angles[0] += time * 12;
	m_angles[1] -= time * 12;

	return true;
}
void CResurrectionPrep::Render()
{
	CGameTarget *player;
	D3DXMATRIX	rot;
	D3DXVECTOR3	vec;
	int			i, j;

	player = CGame_Character::FindCharacter(m_casterID);
	if (!player)
	{
		g_effectEntityManager.PostDeleteEffect(this);
		return;
	}

	for (i = 0; i < 2; i++)
	{
		// 잔상 복사
		for (j = m_numPoints-1; j > 0; j--)
		{
			m_polyLinePoints[i][j].point = m_polyLinePoints[i][j-1].point;
			m_polyLinePoints[i][j].alpha = 1.f;
		}

		if (i == 0)
		{		
			D3DXMatrixRotationYawPitchRoll(&rot, m_time, 0.f, m_angles[i]);
			vec = D3DXVECTOR3(2.f, 0.f, 0.f);
		}
		else
		{
			D3DXMatrixRotationYawPitchRoll(&rot, m_time, m_angles[i], 0.f);
			vec = D3DXVECTOR3(0.f, 0.f, 2.f);
		}

		D3DXVec3TransformCoord(&vec, &vec, &rot);

		m_polyLinePoints[i][0].point = *player->GetEffectBoneTranslation(EFFECTBONE_EFFECT) + vec;
		m_polyLinePoints[i][0].alpha = 1.f;

		XSystem::m_pDevice->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_ONE);
		XSystem::m_pDevice->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_ONE);
		XSystem::m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE,TRUE);
		XSystem::m_pDevice->SetRenderState(D3DRS_ALPHATESTENABLE,FALSE);
		XSystem::m_pDevice->SetRenderState(D3DRS_ZWRITEENABLE,FALSE);

		DrawPolyLine(m_polyLinePoints[i], m_numPoints, m_texture, D3DCOLOR_XRGB(255, 255, 255), (float)m_numPoints, 0.4f);

		XSystem::m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE,FALSE);
		XSystem::m_pDevice->SetRenderState(D3DRS_ALPHATESTENABLE,FALSE);
		XSystem::m_pDevice->SetRenderState(D3DRS_ZWRITEENABLE,TRUE);
	}
}

//================================================================================================
//
// 소생술 (Resurrection)
//
//================================================================================================

class CResurrection : public CBaseEffectEntity {
public:
	virtual bool		FrameMove(float time);
	virtual void		Render();

	virtual bool		OnCreate();
	virtual void		OnDestroy();

	D3DXVECTOR3			m_pos;
	CTexture			*m_texture;
	float				m_lifeTime;
	float				m_time;
};

bool CResurrection::OnCreate()
{
	CGameTarget *target;

	target = CGame_Character::FindCharacter(m_targetID);
	if (!target)
		return false;	

	XSystem::SetPath(0, "");
	m_texture = CTexture::Load("Data\\Effect\\Tex\\whiteres.dds", 0);

	g_particleEntityManager.AddParticle("resurrection_p", *(D3DXVECTOR3 *)&target->m_matrix._41);

	XSoundSystem::PlaySound("efs022", *(D3DXVECTOR3 *)&target->m_matrix._41, TRUE);

	m_lifeTime = 3.f;
	m_time = 0.f;

	return true;
}
void CResurrection::OnDestroy()
{
	m_texture->Release();
}

bool CResurrection::FrameMove(float time)
{
	CGameTarget *target = CGame_Character::FindCharacter(m_targetID);
	if (!target)
		return false;
	
	m_time += time;
	if (m_time > m_lifeTime)
		return false;

	m_pos = *(D3DXVECTOR3 *)&target->m_matrix._41;
	
	return true;
}
void CResurrection::Render()
{
	float alpha;

	if (m_time * 2.f < m_lifeTime)
		alpha = 2.f * m_time / m_lifeTime;
	else
		alpha = 1.f - 2.f * m_time / m_lifeTime;

	DrawDonut(m_pos, 4.5f, 5.f, 60.f, 0.f, 4, m_texture, D3DCOLOR_XRGB(255, 255, 255), alpha, 4.f, m_time*0.2f);
}

//================================================================================================
//
// 인염술 준비 (Stone Shield Preparation)
//
//================================================================================================

class CStoneShieldPrep : public CBaseEffectEntity {
public:
	virtual bool		FrameMove(float time);
	virtual void		Render();

	virtual bool		OnCreate();
	virtual void		OnDestroy();

	polyLinePoint_t		m_polyLinePoints[3][16];
	int					m_numPoints;
	CTexture			*m_texture;
	float				m_angles[3];
	float				m_time;
	float				m_lifeTime;	
};

bool CStoneShieldPrep::OnCreate()
{
	D3DXVECTOR3 vec;
	int i, j;

	m_time = 0.f;
	m_lifeTime = 3.f;
	m_angles[0] = 0.f;
	m_angles[1] = D3DX_PI * 0.5f;
	m_angles[2] = D3DX_PI;

	m_numPoints = sizeof(m_polyLinePoints[0]) / sizeof(m_polyLinePoints[0][0]);

	XSystem::SetPath(0, "");
	m_texture = CTexture::Load("Data\\Effect\\Tex\\lig01.dds", 0);

	for (i=0; i < 3; i++)
	{
		for (j=0; j < m_numPoints; j++)
		{
			m_polyLinePoints[i][j].point = D3DXVECTOR3(0, 0, 0);
			m_polyLinePoints[i][j].alpha = 1.f - (m_time / m_lifeTime);
		}
	}

	return true;
}
void CStoneShieldPrep::OnDestroy()
{
	m_texture->Release();
}

bool CStoneShieldPrep::FrameMove(float time)
{
	m_time += time;
	if (m_time > m_lifeTime)
		return false;

	m_angles[0] += time * 5;
	m_angles[1] += time * 5;
	m_angles[2] += time * 5;

	return true;
}
void CStoneShieldPrep::Render()
{
	CGameTarget *target;
	D3DXVECTOR3	pos;
	D3DXMATRIX	rot, tmp1, tmp2;
	D3DXVECTOR3	vec;
	int			i, j;

	target = CGame_Character::FindCharacter(m_targetID);
	if (!target)
	{
		g_effectEntityManager.PostDeleteEffect(this);
		return;
	}

	pos = *target->GetEffectBoneTranslation(EFFECTBONE_SPINE1);

	for (i = 0; i < 3; i++)
	{
		// 잔상 복사
		for (j = m_numPoints-1; j > 0; j--)
		{
			m_polyLinePoints[i][j].point = m_polyLinePoints[i][j-1].point;
			m_polyLinePoints[i][j].alpha = 1.f - (m_time / m_lifeTime);
		}

		if (i == 0)
		{
			D3DXMatrixRotationY(&tmp1, m_angles[i]);
			D3DXMatrixRotationZ(&tmp2, m_time*2);
			D3DXMatrixMultiply(&rot, &tmp1, &tmp2);
			vec = D3DXVECTOR3(6.f, 0.f, 0.f);
		}
		else if (i == 1)
		{
			D3DXMatrixRotationZ(&tmp1, m_angles[i]);
			D3DXMatrixRotationX(&tmp2, m_time*2);
			D3DXMatrixMultiply(&rot, &tmp1, &tmp2);
			vec = D3DXVECTOR3(0.f, 6.f, 0.f);
		}
		else if (i == 2)
		{
			D3DXMatrixRotationX(&tmp1, m_angles[i]);
			D3DXMatrixRotationY(&tmp2, m_time*2);
			D3DXMatrixMultiply(&rot, &tmp1, &tmp2);
			vec = D3DXVECTOR3(0.f, 0.f, 6.f);
		}
		
		D3DXVec3TransformCoord(&vec, &vec, &rot);
		vec.y *= 1.5f;

		m_polyLinePoints[i][0].point = vec + D3DXVECTOR3(0.f, -3.f, 0.f);
		m_polyLinePoints[i][0].alpha = 1.f - (m_time / m_lifeTime);

		for (j = 0; j < m_numPoints; j++)
			m_polyLinePoints[i][j].point += pos;

		XSystem::m_pDevice->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_ONE);
		XSystem::m_pDevice->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_ONE);
		XSystem::m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE,TRUE);
		XSystem::m_pDevice->SetRenderState(D3DRS_ALPHATESTENABLE,FALSE);
		XSystem::m_pDevice->SetRenderState(D3DRS_ZWRITEENABLE,FALSE);

		DrawPolyLine(m_polyLinePoints[i], m_numPoints, m_texture, D3DCOLOR_XRGB(50, 127, 255), (float)m_numPoints, 1.0f);

		XSystem::m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE,FALSE);
		XSystem::m_pDevice->SetRenderState(D3DRS_ALPHATESTENABLE,FALSE);
		XSystem::m_pDevice->SetRenderState(D3DRS_ZWRITEENABLE,TRUE);

		for (j = 0; j < m_numPoints; j++)
			m_polyLinePoints[i][j].point -= pos;
	}
}


//================================================================================================
//
// 인염술 (Stone Shield)
//
//================================================================================================

class CStoneShield : public CBaseEffectEntity {
public:
	virtual bool		FrameMove(float time);
	virtual void		Render();

	virtual bool		OnCreate();
	virtual void		OnDestroy();
};

bool CStoneShield::OnCreate()
{
	return false;
}
void CStoneShield::OnDestroy()
{
}

bool CStoneShield::FrameMove(float time)
{
	return false;
}
void CStoneShield::Render()
{
	
}

//================================================================================================
//
// Base Projectile
//
//================================================================================================

class CBaseProjectile : public CBaseEffectEntity {
public:
	bool				InitProjectile(int srcEffectBone, int dstEffectBone, float speed, float parabolaHeight = 0.f, float parabolaAngle = 0.f, bool inverse = false);

	virtual bool		FrameMove(float time);
	virtual void		OnCrash() = 0;

	DWORD				m_srcID;
	DWORD				m_dstID;
	int					m_srcEffectBone;
	int					m_dstEffectBone;
	float				m_speed;
	float				m_parabolaHeight;	// 포물선 최대 높이
	float				m_parabolaAngle;	// 포물선 회전각
	float				m_dist;

	D3DXVECTOR3			m_position;
	D3DXVECTOR3			m_src;
	D3DXVECTOR3			m_dest;
	D3DXVECTOR3			m_parabolaPos;
	D3DXVECTOR3			m_parabolaDir;
	bool				m_crashed;
};

bool CBaseProjectile::InitProjectile(int srcEffectBone, int dstEffectBone, float speed, float parabolaHeight, float parabolaAngle, bool inverse)
{
	CGameTarget *src;
	CGameTarget *dst;
	D3DXVECTOR3 tmp;

	if (!inverse)
	{
		m_srcID = m_casterID;
		m_dstID = m_targetID;
		m_srcEffectBone = srcEffectBone;
		m_dstEffectBone = dstEffectBone;
	}
	else
	{
		m_srcID = m_targetID;
		m_dstID = m_casterID;
		m_srcEffectBone = dstEffectBone;
		m_dstEffectBone = srcEffectBone;		
	}

	src = CGame_Character::FindCharacter(m_srcID);
	if (!src)
	{
		TRACE("CBaseProjectile::OnCreate: failed to find src %d\n", m_srcID);
		return false;
	}
	
	dst = CGame_Character::FindCharacter(m_dstID);
	if (!dst)
	{
		TRACE("CBaseProjectile::OnCreate: failed to find dst %d\n", m_dstID);
		return false;
	}	

	m_speed = speed;
	m_src = *src->GetEffectBoneTranslation(m_srcEffectBone);
	m_dest = *dst->GetEffectBoneTranslation(m_dstEffectBone);



	m_position = m_src;
	D3DXVec3Subtract(&tmp, &m_dest, &m_src);
	m_dist = D3DXVec3Length(&tmp);

	m_parabolaHeight = parabolaHeight;
	m_parabolaAngle = parabolaAngle;
	m_parabolaPos = m_position;
	D3DXVec3Normalize(&m_parabolaDir, &tmp);

	m_crashed = false;

	return true;
}

bool CBaseProjectile::FrameMove(float time)
{
	CGameTarget *dst;
	D3DXVECTOR3 pos;
	D3DXVECTOR3 vec;
	D3DXVECTOR3 offset;
	D3DXVECTOR3 mov;
	D3DXVECTOR3 dir;
	D3DXMATRIX	rot;
	float		length;
	float		curdist;

	if (m_crashed)
		return true;

	dst = CGame_Character::FindCharacter(m_dstID);
	if (!dst)
		return false;
	
	m_dest = *dst->GetEffectBoneTranslation(m_dstEffectBone);

	D3DXVec3Subtract(&dir, &m_dest, &m_position);
	length = D3DXVec3Length(&dir);
	D3DXVec3Normalize(&dir, &dir);
	
	if (m_speed * time < length)
		length = m_speed * time;
	else
		m_crashed = true;

	// 이동
	D3DXVec3Scale(&mov, &dir, length);
	D3DXVec3Add(&m_position, &m_position, &mov);

	// 현재까지 이동한 거리
	pos = m_position - m_src;
	curdist = D3DXVec3Length(&pos);

	// 포물선 옵셋벡터
	offset.y = m_parabolaHeight * sin(curdist * D3DX_PI / m_dist);
	offset.x = 0.f;
	offset.z = 0.f;

	m_parabolaDir = m_parabolaPos;
	D3DXMatrixRotationAxis(&rot, &dir, m_parabolaAngle);
	D3DXVec3TransformCoord(&vec, &offset, &rot);
	m_parabolaPos = m_position + vec;
	m_parabolaDir = m_parabolaPos - m_parabolaDir;
	D3DXVec3Normalize(&m_parabolaDir, &m_parabolaDir);
		
	if (m_crashed)
		OnCrash();

	return true;
}

//================================================================================================
//
// 화공술 (Fire Bolt)
//
//================================================================================================

class CFireBolt : public CBaseProjectile {
public:
	CFireBolt(effectType_t type);

	virtual bool		OnCreate();
	virtual void		OnDestroy();
	virtual void		OnCrash();

	virtual bool		FrameMove(float time);
	virtual void		Render();

	D3DXVECTOR3			m_prevPosition;
	CEffectAniModel		m_projModel;	
	effectType_t		m_effectType;
};

CFireBolt::CFireBolt(effectType_t type)
{
	m_effectType = type;
}

bool CFireBolt::OnCreate()
{
	if (!InitProjectile(EFFECTBONE_EFFECT, EFFECTBONE_SPINE1, 500.f))
		return false;

	m_projModel.Load("Data\\Skill\\Skill_R_2_1");
	m_projModel.PlayAnimation(0, 0);

	m_prevPosition = m_position;

	XSoundSystem::PlaySound("efs010", m_position, TRUE);

	return true;
}
void CFireBolt::OnDestroy()
{
	m_projModel.RemoveModel();
}
void CFireBolt::OnCrash()
{
	CGameTarget *player = CGame_Character::FindCharacter(m_casterID);
	CGameTarget *target = CGame_Character::FindCharacter(m_targetID);
	D3DXVECTOR3 offset;
	int i;
	char *explosionName;
	char *fireName;

	switch (m_effectType)
	{
		case ET_FIREBOLT:
			explosionName = "firebolt_explosion";
			fireName = "firebolt_smallfire";
			break;
		case ET_MONSTER_FIREBOLT:
			explosionName = "MonTargetHit_025";
			fireName = "MonTargetHit_026";
			break;
	}

	g_particleEntityManager.AddParticle(explosionName, m_position);
	
	float s = 2.0f * target->m_pKMacroBone->target[3] * target->m_pKMacroCode->scale[0] / 16;

	for (i=0; i < 3; i++)
	{
		offset.x = RANDOM_FLOAT(-s, s);
		offset.y = RANDOM_FLOAT(-s, s);
		offset.z = RANDOM_FLOAT(-s, s);

		g_particleEntityManager.AddParticleToTargetBone(fireName, m_targetID, EFFECTBONE_SPINE1, false, offset);
	}
	
	XSoundSystem::PlaySound("efs009", m_position, TRUE);

	if (player)
		CGame_Character::ActionDamage(m_targetID, player);		
}

bool CFireBolt::FrameMove(float time)
{
	D3DXVECTOR3 vec;
	float dist;

	if (!CBaseProjectile::FrameMove(time))
		return false;

	if (m_crashed)
		return false;


	m_projModel.FrameMove((DWORD)(time * 1000.f));

	D3DXVec3Subtract(&vec, &m_prevPosition, &m_position);
	dist = D3DXVec3Length(&vec);

	switch (m_effectType)
	{
		case ET_FIREBOLT:
			g_particleEntityManager.AddParticle("firebolt_projectile", m_position);
			break;
		case ET_MONSTER_FIREBOLT:
			g_particleEntityManager.AddParticle("MonTargetHit_027", m_position);
			break;
	}

	m_prevPosition = m_position;

	return true;
}

void CFireBolt::Render()
{
	D3DXMATRIX	scale;
	D3DXMATRIX	rot;
	float		yaw;
	float		pitch;
	
	yaw = CGame_Character::CalcRotateYaw(m_dest, m_position);
	pitch = CGame_Character::CalcRotatePitch(m_dest, m_position);

	D3DXMatrixScaling(&scale, 1.f, 1.f, 1.f);
	D3DXMatrixRotationYawPitchRoll(&rot, yaw, pitch, 0);
	D3DXMatrixMultiply(&m_projModel.m_matrix, &rot, &scale);
	m_projModel.m_matrix._41 = m_position.x;
	m_projModel.m_matrix._42 = m_position.y;
	m_projModel.m_matrix._43 = m_position.z;

	m_projModel.Render();	
}

//================================================================================================
//
// 폭화술 (Fire Ball)
//
//================================================================================================

class CFireBall : public CBaseEffectEntity {
public:
	virtual bool		OnCreate();
	virtual void		OnDestroy();
	
	virtual bool		FrameMove(float time);
	virtual void		Render();
};

bool CFireBall::OnCreate()
{
	CGameTarget *player = CGame_Character::FindCharacter(m_casterID);
	CGameTarget *target = CGame_Character::FindCharacter(m_targetID);

	XSoundSystem::PlaySound("efs009", *target->GetEffectBoneTranslation(EFFECTBONE_SPINE1), TRUE);
		
	if (player)
		CGame_Character::ActionDamage(m_targetID, player);

	return true;
}
void CFireBall::OnDestroy()
{	
}

bool CFireBall::FrameMove(float time)
{
	return false;
}

void CFireBall::Render()
{	
}

class CFireBallSubTarget : public CBaseEffectEntity {
public:
	virtual bool		OnCreate();
	virtual void		OnDestroy();

	virtual bool		FrameMove(float time);
	virtual void		Render();
};

bool CFireBallSubTarget::OnCreate()
{
	CGameTarget *target = CGame_Character::FindCharacter(m_targetID);
	
	target = CGame_Character::FindCharacter(m_targetID);

	if (target)
	{
		pG_EffectGroup.AddTarget("Skill_R_2_2", m_targetID, &target->m_matrix, 1);
		g_particleEntityManager.AddParticle("explosion", *target->GetEffectBoneTranslation(EFFECTBONE_SPINE1));
	}

	return false;
}

void CFireBallSubTarget::OnDestroy()
{	
}

bool CFireBallSubTarget::FrameMove(float time)
{
	return false;
}

void CFireBallSubTarget::Render()
{	
}

//================================================================================================
//
// 빙격술 (Ice Bolt)
//
//================================================================================================

class CIceBolt : public CBaseProjectile {
public:
	virtual bool		OnCreate();
	virtual void		OnDestroy();
	virtual void		OnCrash();

	virtual bool		FrameMove(float time);
	virtual void		Render();

	CEffectAniModel		m_projModel;
};

bool CIceBolt::OnCreate()
{	
	if (!InitProjectile(EFFECTBONE_EFFECT, EFFECTBONE_SPINE1, 500.f))
		return false;

	m_projModel.Load("Data\\Skill\\Skill_R_3_1");
	m_projModel.PlayAnimation(0, 0);

	XSoundSystem::PlaySound("efs015", m_position, TRUE);

	return true;
}
void CIceBolt::OnDestroy()
{
	m_projModel.RemoveModel();
}
void CIceBolt::OnCrash()
{
//	CGameMonster *target = (CGameMonster *)CGame_Character::FindCharacter(m_targetID);
	CGameTarget *player = CGame_Character::FindCharacter(m_casterID);

	g_particleEntityManager.AddParticle("icebolt_explosion", m_position);

	XSoundSystem::PlaySound("efs017", m_position, TRUE);

	if (player)
		CGame_Character::ActionDamage(m_targetID, player);

//	target->ModelChange(9);
}

bool CIceBolt::FrameMove(float time)
{
	if (!CBaseProjectile::FrameMove(time))
		return false;

	if (m_crashed)
		return false;

	m_projModel.FrameMove((DWORD)(time * 1000.f));

	g_particleEntityManager.AddParticle("icebolt_projectile", m_position);

	return true;
}

void CIceBolt::Render()
{
	D3DXMATRIX	scale;
	D3DXMATRIX	rot;
	float		yaw;
	float		pitch;

	yaw = CGame_Character::CalcRotateYaw(m_dest, m_position);
	pitch = CGame_Character::CalcRotatePitch(m_dest, m_position);

	D3DXMatrixScaling(&scale, 1.f, 1.f, 1.f);
	D3DXMatrixRotationYawPitchRoll(&rot, yaw, pitch, 0);
	D3DXMatrixMultiply(&m_projModel.m_matrix, &rot, &scale);
	m_projModel.m_matrix._41 = m_position.x;
	m_projModel.m_matrix._42 = m_position.y;
	m_projModel.m_matrix._43 = m_position.z;

	m_projModel.Render();	
}

//================================================================================================
//
// 결빙술 (Frost Blast)
//
//================================================================================================

class CFrostBlast : public CBaseEffectEntity {
public:
	virtual bool		OnCreate();
	virtual void		OnDestroy();
	
	virtual bool		FrameMove(float time);
	virtual void		Render();
};

bool CFrostBlast::OnCreate()
{		
	CGameTarget *target = CGame_Character::FindCharacter(m_targetID);
	CGameTarget *player = CGame_Character::FindCharacter(m_casterID);

	g_particleEntityManager.AddParticle("icebolt_explosion", *target->GetEffectBoneTranslation(EFFECTBONE_SPINE1));

	XSoundSystem::PlaySound("efs017", *target->GetEffectBoneTranslation(EFFECTBONE_SPINE1), TRUE);

	if (player)
		CGame_Character::ActionDamage(m_targetID, player);

	return true;
}
void CFrostBlast::OnDestroy()
{	
}
bool CFrostBlast::FrameMove(float time)
{
	return false;
}

void CFrostBlast::Render()
{
}

//================================================================================================
//
// 주술사 부적날리기 참수 (Beheading Charm)
//
//================================================================================================

class CBeheadingCharm : public CBaseProjectile {
public:
	virtual bool		OnCreate();
	virtual void		OnDestroy();
	virtual void		OnCrash();

	virtual bool		FrameMove(float time);
	virtual void		Render();

	CEffectAniModel		m_projModel;
	CEffectAniModel		m_crashModel;
	D3DXMATRIX			m_crashModelMatrix;
	D3DXMATRIX			m_scaleMatrix;
};

bool CBeheadingCharm::OnCreate()
{
	CGameTarget *target;
	D3DXMATRIX	rot;
	float		s;
	float		yaw;

	if (!InitProjectile(EFFECTBONE_EFFECT, EFFECTBONE_HEAD, 220.f))
		return false;

	m_projModel.Load("Data\\Skill\\Skill_R_1_1");
	m_projModel.PlayAnimation(0, 0);

	m_crashModel.Load("Data\\Skill\\Skill_R_1_2");
	m_crashModel.PlayAnimation(0, 0);

	target = (CGameMonster *)CGame_Character::FindCharacter(m_targetID);
	s = target->m_pKMacroBone->target[3] * target->m_pKMacroCode->scale[0] / 16;
	D3DXMatrixScaling(&m_scaleMatrix, 1, 1, 1);

	yaw = CGame_Character::CalcRotateYaw(m_dest, m_position);
	D3DXMatrixRotationYawPitchRoll(&rot, yaw, 0, 0);
	D3DXMatrixMultiply(&m_crashModelMatrix, &rot, &m_scaleMatrix);
	
	return true;
}
void CBeheadingCharm::OnDestroy()
{
	m_projModel.RemoveModel();
	m_crashModel.RemoveModel();
}

void CBeheadingCharm::OnCrash()
{
	CGameTarget *player = CGame_Character::FindCharacter(m_casterID);	
	if (player)
		CGame_Character::ActionDamage(m_targetID, player);

	m_crashModel.m_matrix = m_crashModelMatrix;
	m_crashModel.m_matrix._41 = m_position.x;
	m_crashModel.m_matrix._42 = m_position.y;
	m_crashModel.m_matrix._43 = m_position.z;
}

bool CBeheadingCharm::FrameMove(float time)
{
	if (!CBaseProjectile::FrameMove(time))
		return false;

	if (!m_crashed)
	{
		//m_projModel.FrameMove((DWORD)(time * 1000));
	}
	else
	{
		m_crashModel.FrameMove((DWORD)(time * 1000.f));		
		if (m_crashModel.m_animationComplelte)
			return false;

		CGameTarget *target = CGame_Character::FindCharacter(m_targetID);
		if (!target)
			return false;

		*(D3DXVECTOR3 *)&m_crashModel.m_matrix._41 = *target->GetEffectBoneTranslation(m_dstEffectBone);
	}

	return true;
}

void CBeheadingCharm::Render()
{
	D3DXMATRIX	rot;
	float		yaw;
	float		pitch;

	if (!m_crashed)
	{
		yaw = CGame_Character::CalcRotateYaw(m_dest, m_position);
		pitch = 0;

		D3DXMatrixRotationYawPitchRoll(&rot, yaw, pitch, 0);
		D3DXMatrixMultiply(&m_projModel.m_matrix, &rot, &m_scaleMatrix);
		m_projModel.m_matrix._41 = m_position.x;
		m_projModel.m_matrix._42 = m_position.y;
		m_projModel.m_matrix._43 = m_position.z;

		m_crashModelMatrix = m_projModel.m_matrix;		

		m_projModel.Render();
	}
	else
	{
		yaw = CGame_Character::CalcRotateYaw(m_dest, m_position);
		pitch = 0;

		D3DXMatrixRotationYawPitchRoll(&rot, yaw, pitch, 0);
		D3DXMatrixMultiply(&m_projModel.m_matrix, &rot, &m_scaleMatrix);

		m_crashModel.Render();
	}		
}

//================================================================================================
//
// 마령군 침뱉기 (Devil Spirit Spit)
//
//================================================================================================

class CDevilSpiritSpit : public CBaseProjectile {
public:
	virtual bool		OnCreate();
	virtual void		OnDestroy();
	virtual void		OnCrash();

	virtual bool		FrameMove(float time);
	virtual void		Render();

	CTexture			*m_texture;
	polyLinePoint_t		m_polyLinePoints[2][16];
	int					m_numPoints;
	D3DXVECTOR3			m_rotationVec;
	float				m_crashTimer;	
};

bool CDevilSpiritSpit::OnCreate()
{
	D3DXVECTOR3 rvec;
	int i, j;

	if (!InitProjectile(EFFECTBONE_SPINE1, EFFECTBONE_SPINE1, 100.f))
		return false;
	
	m_numPoints = sizeof(m_polyLinePoints[0]) / sizeof(m_polyLinePoints[0][0]);	
	m_crashTimer = 0.5f;

	rvec.x = RANDOM_FLOAT(-1.f, 1.f);
	rvec.y = RANDOM_FLOAT(-1.f, 1.f);
	rvec.z = RANDOM_FLOAT(-1.f, 1.f);

	D3DXVec3Cross(&m_rotationVec, &m_parabolaDir, &rvec);
	D3DXVec3Normalize(&m_rotationVec, &m_rotationVec);
	D3DXVec3Scale(&m_rotationVec, &m_rotationVec, 3.0f);
	
	XSystem::SetPath(0, "");
	m_texture = CTexture::Load("Data\\Effect\\Tex\\ghost_blue.dds", 0);

	for (i=0; i < 2; i++)
	{
		for (j=0; j < m_numPoints; j++)
		{
			m_polyLinePoints[i][j].point = m_position;
			m_polyLinePoints[i][j].alpha = 1.f;
		}
	}

	XSoundSystem::PlaySound("efs006", m_position, TRUE);

	return true;
}
void CDevilSpiritSpit::OnDestroy()
{
	m_texture->Release();
}
void CDevilSpiritSpit::OnCrash()
{
	CGameTarget *player = CGame_Character::FindCharacter(m_casterID);

	if (m_flags)
		g_particleEntityManager.AddParticle("devilspirit_explosion", m_position);

	if (player)
		CGame_Character::ActionDamage(m_targetID, player);
}

bool CDevilSpiritSpit::FrameMove(float time)
{
	if (!CBaseProjectile::FrameMove(time))
		return false;

	if (m_crashed)
	{
		m_crashTimer -= time;
		if (m_crashTimer <= 0.f)
			return false;
	}

	return true;
}

void CDevilSpiritSpit::Render()
{
	D3DXVECTOR3 pos;
	D3DXVECTOR3	up;
	D3DXVECTOR3 vec, rvec;
	D3DXMATRIX	rot;
	float		size;
	int			i, j;

	for (i = 0; i < 2; i++)
	{
		// 잔상 복사
		for (j = m_numPoints-1; j > 0; j--)
		{
			m_polyLinePoints[i][j].point = m_polyLinePoints[i][j-1].point;
			m_polyLinePoints[i][j].alpha = 1.f - ((float)j / (float)(m_numPoints-1));
		}

		// 큰거
		if (i == 0)
		{
			size = 4.0f;
			m_polyLinePoints[i][0].point = m_position;
			m_polyLinePoints[i][0].alpha = 1.f;
		}
		// 작은거
		else
		{
			size = 1.0f;
			m_polyLinePoints[i][0].point = m_position;
			if (!m_crashed && m_dest != m_position)
			{
				D3DXMatrixRotationAxis(&rot, &m_parabolaDir, 0.3f);
				D3DXVec3TransformCoord(&m_rotationVec, &m_rotationVec, &rot);
				
				m_polyLinePoints[i][0].point += m_rotationVec;
			}

			m_polyLinePoints[i][0].alpha = 1.f;
		}

		XSystem::m_pDevice->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_ONE);
		XSystem::m_pDevice->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_ONE);
		XSystem::m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE,TRUE);
		XSystem::m_pDevice->SetRenderState(D3DRS_ALPHATESTENABLE,FALSE);
		XSystem::m_pDevice->SetRenderState(D3DRS_ZWRITEENABLE,FALSE);

		DrawPolyLine(m_polyLinePoints[i], m_numPoints, m_texture, D3DCOLOR_XRGB(255, 255, 255), (float)m_numPoints, size);

		XSystem::m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE,FALSE);
		XSystem::m_pDevice->SetRenderState(D3DRS_ALPHATESTENABLE,FALSE);
		XSystem::m_pDevice->SetRenderState(D3DRS_ZWRITEENABLE,TRUE);
	}	
}

//================================================================================================
//
// 돌날라~ (Stone Attack)
//
//================================================================================================

class CStone : public CBaseProjectile {
public:
	virtual bool		OnCreate();
	virtual void		OnDestroy();
	virtual void		OnCrash();

	virtual void		Render();

	CEffectStaticModel	m_projModel;
	CTexture			*m_texture;
	polyLinePoint_t		m_polyLinePoints[3];
	int					m_numPoints;	
};

bool CStone::OnCreate()
{
	int i;

	if (!InitProjectile(EFFECTBONE_EFFECT, EFFECTBONE_SPINE1, 420.f))
		return false;

	m_numPoints = sizeof(m_polyLinePoints) / sizeof(m_polyLinePoints[0]);	
	
	m_projModel.Load("Data\\Item\\Weapon\\M_stone");

	XSystem::SetPath(0, "");
	m_texture = CTexture::Load("Data\\Effect\\Tex\\ghost_grey.dds", 0);

	for (i=0; i < m_numPoints; i++)
	{
		m_polyLinePoints[i].point = m_position;
		m_polyLinePoints[i].alpha = 1.f;
	}

	XSoundSystem::PlaySound("efc005", m_position, TRUE);

	return true;
}
void CStone::OnDestroy()
{
	m_texture->Release();
	m_projModel.Destroy();
}
void CStone::OnCrash()
{
	CGameTarget *player;
	CGameTarget *target;

	player = CGame_Character::FindCharacter(m_casterID);
	if (player)
		CGame_Character::ActionDamage(m_targetID, player);	

	if (m_flags)
	{
		g_particleEntityManager.AddParticle("stone_crashdust", m_position);

		XSoundSystem::PlaySound("efc007", m_position, TRUE);
		target = CGame_Character::FindCharacter(m_targetID);

		if (m_flags & 2)
			pG_EffectGroup.AddTarget("effect_attack02_c", m_targetID, target->GetEffectBoneMatrix(EFFECTBONE_SPINE1), 0);
		else
			pG_EffectGroup.AddTarget("effect_attack02", m_targetID, target->GetEffectBoneMatrix(EFFECTBONE_SPINE1), 0);
	}

	g_effectEntityManager.PostDeleteEffect(this);
}

void CStone::Render()
{
	D3DXMATRIX	scale;
	D3DXMATRIX	rot;
	float		yaw;
	float		pitch;
	int			i;

	// 잔상 복사
	for (i = m_numPoints-1; i > 0; i--)
	{
		m_polyLinePoints[i].point = m_polyLinePoints[i-1].point;
		m_polyLinePoints[i].alpha = 1.f - ((float)i / (float)(m_numPoints-1));
	}

	m_polyLinePoints[0].point = m_position;
	m_polyLinePoints[0].alpha = 1.f;

	XSystem::m_pDevice->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_ONE);
	XSystem::m_pDevice->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_ONE);
	XSystem::m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE,TRUE);
	XSystem::m_pDevice->SetRenderState(D3DRS_ALPHATESTENABLE,FALSE);
	XSystem::m_pDevice->SetRenderState(D3DRS_ZWRITEENABLE,FALSE);

	// 잔상 그리기
	DrawPolyLine(m_polyLinePoints, m_numPoints, m_texture, D3DCOLOR_XRGB(127, 127, 127), (float)m_numPoints, 3.0f);

	XSystem::m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE,FALSE);
	XSystem::m_pDevice->SetRenderState(D3DRS_ALPHATESTENABLE,FALSE);
	XSystem::m_pDevice->SetRenderState(D3DRS_ZWRITEENABLE,TRUE);

	yaw = CGame_Character::CalcRotateYaw(m_dest, m_position);
	pitch = CGame_Character::CalcRotatePitch(m_dest, m_position);

	D3DXMatrixScaling(&scale, 1.f, 1.f, 1.f);
	D3DXMatrixRotationYawPitchRoll(&rot, yaw, pitch, 0);
	D3DXMatrixMultiply(&m_projModel.m_matrix, &rot, &scale);
	m_projModel.m_matrix._41 = m_position.x;
	m_projModel.m_matrix._42 = m_position.y;
	m_projModel.m_matrix._43 = m_position.z;
	m_projModel.Render();
}

//================================================================================================
//
// 생명력 흡수 (Vitality Drain)
//
//================================================================================================

class CVitalityDrain : public CBaseProjectile {
public:
	virtual bool		OnCreate();
	virtual void		OnDestroy();
	virtual void		OnCrash();

	virtual bool		FrameMove(float time);
	virtual void		Render();
};

bool CVitalityDrain::OnCreate()
{
	if (!InitProjectile(EFFECTBONE_EFFECT, EFFECTBONE_SPINE1, 200.f, 0, 0, true))
		return false;

	g_fxEntityManager.AddFxToTarget("effect_ef051", m_casterID);
	
	//XSoundSystem::PlaySound("efs010", m_position, TRUE);

	return true;
}
void CVitalityDrain::OnDestroy()
{
	
}
void CVitalityDrain::OnCrash()
{
	CGameTarget *player = CGame_Character::FindCharacter(m_casterID);
	CGameTarget *target = CGame_Character::FindCharacter(m_targetID);
	
	g_fxEntityManager.AddFxToTarget("effect_ef051a", m_targetID);
	
	XSoundSystem::PlaySound("efs014", m_position, TRUE);
}

bool CVitalityDrain::FrameMove(float time)
{
	if (!CBaseProjectile::FrameMove(time))
		return false;

	if (m_crashed)
		return false;

	g_particleEntityManager.AddParticle("Player_EF_code_EF051B", m_position);
	
	return true;
}

void CVitalityDrain::Render()
{	
}

//================================================================================================
//
// 혼불 흡수 (Soul fire suck)
//
//================================================================================================

class CSoulFireSuck : public CBaseProjectile {
public:	
	virtual bool		OnCreate();
	virtual void		OnDestroy();
	virtual void		OnCrash();

	virtual bool		FrameMove(float time);
	virtual void		Render();

	int					hParticle;
};

bool CSoulFireSuck::OnCreate()
{
	if (!InitProjectile(EFFECTBONE_EFFECT, EFFECTBONE_HEAD, 20.f, 30.f, 0, false))
		return false;

	g_fxEntityManager.AddFxToTarget("Doggaebi_17", m_casterID);

	hParticle = g_particleEntityManager.AddParticle("jufoot_soulfire", m_position, false);

	//XSoundSystem::PlaySound("efs010", m_position, TRUE);
	
	return true;
}
void CSoulFireSuck::OnDestroy()
{
	g_particleEntityManager.RemoveParticle(hParticle, false);
}
void CSoulFireSuck::OnCrash()
{
	CGameTarget *player = CGame_Character::FindCharacter(m_casterID);
	CGameTarget *target = CGame_Character::FindCharacter(m_targetID);

	//XSoundSystem::PlaySound("efs014", m_position, TRUE);
}

bool CSoulFireSuck::FrameMove(float time)
{
	if (!CBaseProjectile::FrameMove(time))
		return false;

	if (m_crashed)
		return false;

	g_particleEntityManager.MoveParticle(hParticle, m_position);

	return true;
}

void CSoulFireSuck::Render()
{	
}

//================================================================================================
//
// 염산 덩어리 (Acid Spore)
//
//================================================================================================

class CAcidSpore : public CBaseProjectile {
public:	
	virtual bool		OnCreate();
	virtual void		OnDestroy();
	virtual void		OnCrash();

	virtual bool		FrameMove(float time);
	virtual void		Render();

	int					m_hParticle;
};

bool CAcidSpore::OnCreate()
{
	if (!InitProjectile(EFFECTBONE_EFFECT, EFFECTBONE_SPINE1, 500.f))
		return false;
	
	//XSoundSystem::PlaySound("efs010", m_position, TRUE);

	return true;
}

void CAcidSpore::OnDestroy()
{
	
}

void CAcidSpore::OnCrash()
{
	CGameTarget *player = CGame_Character::FindCharacter(m_casterID);
	CGameTarget *target = CGame_Character::FindCharacter(m_targetID);

	g_fxEntityManager.AddFxToTarget("MonTargetHit_020", m_targetID);

	//XSoundSystem::PlaySound("efs014", m_position, TRUE);
}

bool CAcidSpore::FrameMove(float time)
{
	if (!CBaseProjectile::FrameMove(time))
		return false;

	if (m_crashed)
		return false;

	g_particleEntityManager.AddParticle("MonTargetHit_019", m_position, true);

	return true;
}

void CAcidSpore::Render()
{	
}

//================================================================================================
//
// 화살 공격 (Arrow Attack)
//
//================================================================================================

class CArrow : public CBaseProjectile {
public:
	CArrow(effectType_t type);
	~CArrow();

	virtual bool		OnCreate();
	virtual void		OnDestroy();
	virtual void		OnCrash();

	virtual bool		FrameMove(float time);
	virtual void		Render();

	effectType_t		m_effectType;
	CEffectStaticModel	m_projModel;
	CTexture			*m_texture;
	polyLinePoint_t		m_polyLinePoints[16];
	int					m_numPoints;
	D3DXMATRIXA16		m_localMatrix;
	float				m_crashTimer;
	
//	int	x_nCrash;
//	D3DXMATRIXA16	x_projModel;
//	D3DXMATRIXA16	x_bone;
//	D3DXMATRIXA16	x_rot;
};

CArrow::CArrow(effectType_t type)
{
	m_effectType = type;	
	//x_nCrash = 0;
}

CArrow::~CArrow()
{}

bool CArrow::OnCreate()
{
	int i;

	if (!InitProjectile(EFFECTBONE_EFFECT, EFFECTBONE_SPINE1, 500.f, 
		m_effectType == ET_MYSTIC_ARROW ? 12.f : 0.f, m_extra * D3DX_PI * 2))
		return false;

	m_numPoints = sizeof(m_polyLinePoints) / sizeof(m_polyLinePoints[0]);
	m_crashTimer = 4.f;

	m_projModel.Load("Data\\Item\\Weapon\\M_arrow");
	D3DXMatrixIdentity(&m_projModel.m_matrix);
	
	XSystem::SetPath(0, "");
	m_texture = CTexture::Load("Data\\Effect\\Tex\\ghost_grey.dds", 0);

	D3DXMatrixIdentity(&m_localMatrix);

	for (i=0; i < m_numPoints; i++)
	{
		m_polyLinePoints[i].point = m_position;
		m_polyLinePoints[i].alpha = 1.f;
	}

	if (m_effectType == ET_CHARGED_ARROW)
	{
		g_fxEntityManager.AddFxToTarget("effect_ef041", m_casterID);
	}

	return true;
}

void CArrow::OnDestroy()
{
	m_texture->Release();
	m_projModel.Destroy();
}

/**
 *  화살 공격이 충격시 처리
 */
void CArrow::OnCrash()
{
	CGameTarget	*player;
	CGameTarget *target;
	D3DXMATRIX	rot;
	D3DXMATRIX	inv;
	float		s;

	player = CGame_Character::FindCharacter(m_casterID);
	if (player && m_extra == 0.f)
		CGame_Character::ActionDamage(m_targetID, player);

	if (m_flags)
	{
		target = CGame_Character::FindCharacter(m_targetID);

		if (m_extra == 0.f)
		{
			XSoundSystem::PlaySound("efc007", m_position, TRUE);			
			
			if (m_effectType == ET_EXPLOSION_ARROW)
			{
				g_particleEntityManager.AddParticleToTargetBone("explosion", m_targetID, EFFECTBONE_HEAD, false, D3DXVECTOR3(0, 0, -4));
				XSoundSystem::PlaySound("efs009", m_position, TRUE);
			}
			else if (m_effectType == ET_SILENT_SHOT)
			{
				g_fxEntityManager.AddFxToTarget("effect_ef046a", m_targetID);
			}
			else
			{
				if (m_flags & 2)
					pG_EffectGroup.AddTarget("effect_attack02_c", m_targetID, target->GetEffectBoneMatrix(EFFECTBONE_SPINE1), 0);
				else
					pG_EffectGroup.AddTarget("effect_attack02", m_targetID, target->GetEffectBoneMatrix(EFFECTBONE_SPINE1), 0);


				if (m_flags & 8)
					g_effectEntityManager.CreateEffect(ET_PALSY_DAMAGE, m_casterID, m_targetID, m_flags);					
			}
		}
		
		m_projModel.m_matrix._41 = m_position.x;
		m_projModel.m_matrix._42 = m_position.y;
		m_projModel.m_matrix._43 = m_position.z;

		//x_nCrash++;
		//x_projModel = m_projModel.m_matrix;
		//x_bone = *target->GetEffectBoneMatrix(EFFECTBONE_SPINE1);

		D3DXMatrixInverse(&inv, NULL, target->GetEffectBoneMatrix(EFFECTBONE_SPINE1));
		D3DXMatrixMultiply(&m_localMatrix, &m_projModel.m_matrix, &inv);
		D3DXMatrixRotationYawPitchRoll(&rot, 0, RANDOM_FLOAT(-0.2f, 0.2f), RANDOM_FLOAT(-D3DX_PI, D3DX_PI));
		D3DXMatrixMultiply(&m_localMatrix, &rot, &m_localMatrix);
		//s = target->m_pKMacroBone->target[3] * target->m_pKMacroCode->scale[0] / 16;
		s = target->m_pKMacroBone->target[3] * (1.0f / 16.0f);
		m_localMatrix._41 += (RANDOM_FLOAT(-1.5f, 1.5f) * s);
		m_localMatrix._42 += (RANDOM_FLOAT(-2.0f, 2.0f) * s);
		m_localMatrix._43 += (RANDOM_FLOAT(-1.5f, 1.5f) * s);
		//x_rot = rot;
	}
}

bool CArrow::FrameMove(float time)
{
	if (!CBaseProjectile::FrameMove(time))
		return false;

	if (m_crashed)
	{
		if (!m_flags)
			return false;

		m_crashTimer -= time;
		if (m_crashTimer <= 0.f)
			return false;
	}
	else
	{
        D3DXVECTOR3 tmp = m_position + m_parabolaDir;
        float yaw = CGame_Character::CalcRotateYaw(m_dest, m_position);
        float pitch = CGame_Character::CalcRotatePitch(m_dest, m_position);

		D3DXMATRIX	scale;
		D3DXMATRIX	rot;
		D3DXMatrixScaling(&scale, 1.f, 1.f, 1.f);
		D3DXMatrixRotationYawPitchRoll(&rot, yaw, pitch, 0);
		D3DXMatrixMultiply(&m_projModel.m_matrix, &rot, &scale);

		m_projModel.m_matrix._41 = m_parabolaPos.x;
		m_projModel.m_matrix._42 = m_parabolaPos.y;
		m_projModel.m_matrix._43 = m_parabolaPos.z;
	}

	return true;
}

void CArrow::Render()
{
	D3DCOLOR	color;
	int			i;


	CGameTarget *target = CGame_Character::FindCharacter(m_targetID);
	if (!target)
	{
		g_effectEntityManager.PostDeleteEffect(this);
		return;
	}

    // 결국 잔상의 이동량은 이펙트의 이동량과 동일하다!
	// 잔상 복사
	for (i = m_numPoints-1; i > 0; i--)
	{
        // 위치
		m_polyLinePoints[i].point = m_polyLinePoints[i-1].point;

        // 투명도
		m_polyLinePoints[i].alpha = 1.f - ((float)i / (float)(m_numPoints-1));
	}

    // 가장 처음 포인터는 해당 이펙트위 위치이며 알파는 없다!(불투명이다)
	m_polyLinePoints[0].point = m_parabolaPos;
	m_polyLinePoints[0].alpha = 1.f;

	switch (m_effectType)
	{
		case ET_NEGATIVE_ARROW:
			color = D3DCOLOR_XRGB(255, 255, 0);
			XSystem::m_pDevice->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_ONE);
			XSystem::m_pDevice->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_ONE);
			break;
		case ET_POISON_ARROW:
			color = D3DCOLOR_XRGB(0, 255, 0);
			XSystem::m_pDevice->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_ONE);
			XSystem::m_pDevice->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_ONE);
			break;
		case ET_IMMOLATION_ARROW:
			color = D3DCOLOR_XRGB(255, 0, 0);
			XSystem::m_pDevice->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_ONE);
			XSystem::m_pDevice->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_ONE);
			break;
		case ET_EXPLOSION_ARROW:
			color = D3DCOLOR_XRGB(255, 127, 0);
			XSystem::m_pDevice->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_ONE);
			XSystem::m_pDevice->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_ONE);
			break;
		case ET_STUNNING_ARROW:
			color = D3DCOLOR_XRGB(255, 64, 0);
			XSystem::m_pDevice->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_ONE);
			XSystem::m_pDevice->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_ONE);
			break;
		case ET_CHARGED_ARROW:
			color = D3DCOLOR_XRGB(255, 255, 0);
			XSystem::m_pDevice->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_ONE);
			XSystem::m_pDevice->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_ONE);
			break;
		case ET_MYSTIC_ARROW:
			color = D3DCOLOR_XRGB(60, 255, 120);
			XSystem::m_pDevice->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_ONE);
			XSystem::m_pDevice->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_ONE);
			break;
		case ET_SILENT_SHOT:
			color = D3DCOLOR_XRGB(0, 0, 0);
			XSystem::m_pDevice->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_SRCALPHA);
			XSystem::m_pDevice->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_INVSRCALPHA);
			break;
		default:			
			color = D3DCOLOR_XRGB(127, 127, 127);
			XSystem::m_pDevice->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_ONE);
			XSystem::m_pDevice->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_ONE);
			break;
	}
	
	XSystem::m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE,TRUE);
	XSystem::m_pDevice->SetRenderState(D3DRS_ALPHATESTENABLE,FALSE);
	XSystem::m_pDevice->SetRenderState(D3DRS_ZWRITEENABLE,FALSE);
	
	// 잔상 그리기
	DrawPolyLine(m_polyLinePoints, m_numPoints, m_texture, color, (float)m_numPoints, 1.0f);

	XSystem::m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE,FALSE);
	XSystem::m_pDevice->SetRenderState(D3DRS_ALPHATESTENABLE,FALSE);
	XSystem::m_pDevice->SetRenderState(D3DRS_ZWRITEENABLE,TRUE);
		
	if (m_crashed)
	{
		D3DXMatrixMultiply(&m_projModel.m_matrix, &m_localMatrix, target->GetEffectBoneMatrix(EFFECTBONE_SPINE1));
#if		0
		D3DXMATRIX &m = m_projModel.m_matrix;
		float l;
		l = D3DXVec3Length((D3DXVECTOR3 *) &m._11) ;
		l /= target->m_pKMacroCode->scale[0];
		if (!(l < 1.2f))
			DebugBreak();
		l = D3DXVec3Length((D3DXVECTOR3 *) &m._21);
		l /= target->m_pKMacroCode->scale[0];
		if (!(l < 1.2f))
			DebugBreak();
		l = D3DXVec3Length((D3DXVECTOR3 *) &m._31);
		l /= target->m_pKMacroCode->scale[0];
		if (!(l < 1.2f))
			DebugBreak();
		D3DXVECTOR3 diff = *(D3DXVECTOR3 *) &m._41 - *(D3DXVECTOR3 *) &target->m_matrix._41;
		l = D3DXVec3Length(&diff);
		l /= target->m_pKMacroCode->scale[0];
		if (!(l < 20.0f))
			DebugBreak();
#endif
	}

	// 게임설정에 이펙트 '상'만 화살을 Render한다.
	if (KSetting::op.m_nEffect == 0 && target->m_nFrameNumber == XSystem::m_nFrameNumber)
		m_projModel.Render();
}

//================================================================================================
//
// 노바 (Nova)
//
//================================================================================================

class CIceNova : public CBaseEffectEntity {
public:
	virtual bool		OnCreate();
	virtual void		OnDestroy();

	virtual bool		FrameMove(float time);
	virtual void		Render();

	D3DXVECTOR3			m_pos;
	CTexture			*m_texture;
	float				m_lifeTime;
	float				m_time;	
};

bool CIceNova::OnCreate()
{
	CGameTarget *target = CGame_Character::FindCharacter(m_targetID);
	if (!target)
		return false;

	XSystem::SetPath(0, "");
	m_texture = CTexture::Load("Data\\Effect\\Tex\\whiteres.dds", 0);

	m_lifeTime = 0.5f;
	m_time = 0.f;

	XSoundSystem::PlaySound("efs017", *(D3DXVECTOR3 *)&target->m_matrix._41, TRUE);

//	CGameTarget *player = CGame_Character::FindCharacter(m_casterID);	
//	pG_EffectGroup.AddTarget("nova", m_casterID, &player->m_matrix, 0);

	return true;
}
void CIceNova::OnDestroy()
{	
	m_texture->Release();
}

bool CIceNova::FrameMove(float time)
{
	CGameTarget *target = CGame_Character::FindCharacter(m_targetID);
	if (!target)
		return false;

	m_time += time;
	if (m_time > m_lifeTime)
		return false;

	m_pos = *(D3DXVECTOR3 *)&target->m_matrix._41;

	return true;
}

void CIceNova::Render()
{
	float		fraction;
	float		radius1;
	float		radius2;
	D3DXVECTOR3	pos;

	fraction = m_time / m_lifeTime;

	radius1 = powf(fraction, 0.01f) * 64.f;
	radius2 = fraction * 64.f;

//	pos = m_pos + D3DXVECTOR3(0, 1.f, 0);
//	DrawDonut(pos, radius1, radius2, 10.f, 10.f, 6, m_texture, D3DCOLOR_XRGB(120, 200, 255), 1.f, 4.f);

	pos = m_pos - D3DXVECTOR3(0, 1.f, 0);
	DrawDonut(pos, radius1, radius2, 10.f, 10.f, 6, m_texture, D3DCOLOR_XRGB(120, 200, 255), 1.f, 4.f);
}

//================================================================================================
//
// 투극 땅의 가시 발동
//
//================================================================================================

class CTugukGroundSplinter : public CBaseEffectEntity {
public:
	virtual bool		OnCreate();
	virtual void		OnDestroy();

	virtual bool		FrameMove(float time);
	virtual void		Render();

	CEffectAniModel		m_model;
	D3DXVECTOR3			m_position;
	float				m_yaw;
	float				m_pitch;	
};

bool CTugukGroundSplinter::OnCreate()
{
	D3DXVECTOR3 dest;

	m_model.Load("Data\\Effect\\ef014");
	m_model.PlayAnimation(0, 0);

	CGameTarget *target = CGame_Character::FindCharacter(m_targetID);
	if (!target)
		return false;

	m_position = *(D3DXVECTOR3 *)&target->m_matrix._41;

	g_particleEntityManager.AddParticle("ground_splinter_dust", m_position);

	//XSoundSystem::PlaySound("efs010", m_position, TRUE);

	CGameTarget *player = CGame_Character::FindCharacter(m_casterID);
	if (player)
		CGame_Character::ActionDamage(m_targetID, player);

	m_yaw = CGame_Character::CalcRotateYaw(m_position, *(D3DXVECTOR3 *)&player->m_matrix._41);
	m_pitch = CGame_Character::CalcRotatePitch(m_position, *(D3DXVECTOR3 *)&player->m_matrix._41);
	
	return true;
}
void CTugukGroundSplinter::OnDestroy()
{	
	m_model.RemoveModel();
}
bool CTugukGroundSplinter::FrameMove(float time)
{
	if (m_model.m_animationComplelte)
		return false;

	m_model.FrameMove((DWORD)(time * 1000.f));

	return true;
}
void CTugukGroundSplinter::Render()
{
	D3DXMATRIX	scale;
	D3DXMATRIX	rot;

	D3DXMatrixScaling(&scale, 4.f, 4.f, 4.f);
	D3DXMatrixRotationYawPitchRoll(&rot, m_yaw, m_pitch, 0);
	D3DXMatrixMultiply(&m_model.m_matrix, &rot, &scale);
	m_model.m_matrix._41 = m_position.x;
	m_model.m_matrix._42 = m_position.y;
	m_model.m_matrix._43 = m_position.z;

	m_model.Render();
}

//================================================================================================
//
// 보스2 촉수
//
//================================================================================================

class CSunken : public CBaseEffectEntity {
public:
	virtual bool		OnCreate();
	virtual void		OnDestroy();

	virtual bool		FrameMove(float time);
	virtual void		Render();

	CEffectAniModel		m_model;
	D3DXVECTOR3			m_position;
	float				m_yaw;
	float				m_pitch;	
};

bool CSunken::OnCreate()
{
	D3DXVECTOR3 dest;

	m_model.Load("Data\\Effect\\effect_attack04");
	m_model.PlayAnimation(0, 0);

	CGameTarget *target = CGame_Character::FindCharacter(m_targetID);
	if (!target)
		return false;

	m_position = *(D3DXVECTOR3 *)&target->m_matrix._41;

	CGameTarget *player = CGame_Character::FindCharacter(m_casterID);
	if (player)
		CGame_Character::ActionDamage(m_targetID, player);

	m_yaw = CGame_Character::CalcRotateYaw(m_position, *(D3DXVECTOR3 *)&player->m_matrix._41);
	m_pitch = CGame_Character::CalcRotatePitch(m_position, *(D3DXVECTOR3 *)&player->m_matrix._41);

	if (m_flags & 2)
		pG_EffectGroup.AddTarget("effect_attack01_c", m_targetID, target->GetEffectBoneMatrix(EFFECTBONE_SPINE1), 0);
	else
		pG_EffectGroup.AddTarget("effect_attack01", m_targetID, target->GetEffectBoneMatrix(EFFECTBONE_SPINE1), 0);

	return true;
}
void CSunken::OnDestroy()
{	
	m_model.RemoveModel();
}
bool CSunken::FrameMove(float time)
{
	if (m_model.m_animationComplelte)
		return false;

	m_model.FrameMove((DWORD)(time * 1000.f));

	return true;
}
void CSunken::Render()
{
	D3DXMATRIX	scale;
	D3DXMATRIX	rot;

	D3DXMatrixScaling(&scale, 2.f, 2.f, 2.f);
	D3DXMatrixRotationYawPitchRoll(&rot, m_yaw, m_pitch, 0);
	D3DXMatrixMultiply(&m_model.m_matrix, &rot, &scale);
	m_model.m_matrix._41 = m_position.x;
	m_model.m_matrix._42 = m_position.y;
	m_model.m_matrix._43 = m_position.z;

	m_model.Render();
}


//////////////////////////////////////////////////////////////////////////////////////////////////

CEffectEntityManager	g_effectEntityManager;

void CEffectEntityManager::Init()
{
	m_pEntityList = NULL;
	m_numEntities = 0;
}

void CEffectEntityManager::Shutdown()
{
	CBaseEffectEntity *ent, *next;
	for (ent = m_pEntityList; ent; ent = next)
	{
		next = ent->m_next;
		DeleteEffect(ent);
	}
}

CBaseEffectEntity *CEffectEntityManager::CreateEffectInternal(effectType_t type, bool selfDelete)
{
	CBaseEffectEntity	*ent;

	if (type == ET_INVALID)
		return NULL;

	switch (type)
	{		
		case ET_LIGHTNING:
		case ET_SPARK:
		case ET_LIGHTNING_RED:
		case ET_SPIRIT_BLAST:
		case ET_MANA_BURN:
		case ET_MONSTER_DEATHPERFECTION:
		case ET_MONSTER_LIGHTNING:
		case ET_MONSTER_SPARK:
			ent = (CBaseEffectEntity *)new CLightning(type);
			break;
		case ET_LIGHTNING_IMPACT_PREP:
			ent = (CBaseEffectEntity *)new CLightningImpactPrep;
			break;
		case ET_MEDITATION:
			ent = (CBaseEffectEntity *)new CMeditation;
			break;
		case ET_SELFHEALING:
		case ET_HEALING:
		case ET_LIGHT_REMEDY:
		case ET_LIGHT_REFECTION:
			ent = (CBaseEffectEntity *)new CHealing(type);
			break;
		case ET_RESURRECTION_PREP:
			ent = (CBaseEffectEntity *)new CResurrectionPrep;
			break;
		case ET_RESURRECTION:
			ent = (CBaseEffectEntity *)new CResurrection;
			break;
		case ET_STONESHIELD_PREP:
			ent = (CBaseEffectEntity *)new CStoneShieldPrep;
			break;
		case ET_STONESHIELD:
			ent = (CBaseEffectEntity *)new CStoneShield;
			break;
		case ET_FIREBOLT:
		case ET_MONSTER_FIREBOLT:
			ent = (CBaseEffectEntity *)new CFireBolt(type);
			break;
		case ET_FIREBALL:
			ent = (CBaseEffectEntity *)new CFireBall;
			break;
		case ET_FIREBALL_SUBTARGET:
			ent = (CBaseEffectEntity *)new CFireBallSubTarget;
			break;
		case ET_ICEBOLT:
			ent = (CBaseEffectEntity *)new CIceBolt;
			break;
		case ET_FROST_BLAST:
			ent = (CBaseEffectEntity *)new CFrostBlast;
			break;
		case ET_BEHEADINGCHARM:
			ent = (CBaseEffectEntity *)new CBeheadingCharm;
			break;
		case ET_DEVILSPIRIT_SPIT:
			ent = (CBaseEffectEntity *)new CDevilSpiritSpit;
			break;
		case ET_STONE:
			ent = (CBaseEffectEntity *)new CStone;
			break;
		case ET_VITALITY_DRAIN:
			ent = (CBaseEffectEntity *)new CVitalityDrain;
			break;
		case ET_DOKKEBI_SUCK_SOUL_FIRE:
			ent = (CBaseEffectEntity *)new CSoulFireSuck;
			break;
		case ET_ARROW:
		case ET_NEGATIVE_ARROW:
		case ET_POISON_ARROW:
		case ET_EXPLOSION_ARROW:
		case ET_IMMOLATION_ARROW:
		case ET_STUNNING_ARROW:
		case ET_CHARGED_ARROW:
		case ET_MYSTIC_ARROW:
		case ET_SILENT_SHOT:
			ent = (CBaseEffectEntity *)new CArrow(type);
			break;		
		case ET_ICE_NOVA:
			ent = (CBaseEffectEntity *)new CIceNova;
			break;		
		case ET_TUGUK_GROUND_SPLINTER:
			ent = (CBaseEffectEntity *)new CTugukGroundSplinter;
			break;
		case ET_SUNKEN:
			ent = (CBaseEffectEntity *)new CSunken;
			break;
		case ET_ACID_SPORE:
			ent = (CBaseEffectEntity *)new CAcidSpore;
			break;
		default:
			ent = (CBaseEffectEntity *)new CGeneralEffect(type, selfDelete);
			break;
	}

	ent->m_selfDelete = selfDelete;
	ent->m_postDelete = false;

	ent->m_prev = NULL;
	ent->m_next = m_pEntityList;
	if (m_pEntityList)
		m_pEntityList->m_prev = ent;
	m_pEntityList = ent;

	m_numEntities++;

	ASSERT(ent);
	return ent;
}

// 발사체 이펙트 생성( diob)

CBaseEffectEntity *CEffectEntityManager::CreateEffect(effectType_t type, DWORD casterID, DWORD targetID, BYTE flags, float extra, bool selfDelete)
{
	CBaseEffectEntity *ent;
	
//	if (KSetting::op.m_nEffect == 2)
//		return -1;

	CGameTarget *target = CGame_Character::FindCharacter(targetID);
	CGameTarget *caster = CGame_Character::FindCharacter(casterID);

	if (!target)
	{
		TRACE("CEffectEntityManager::CreateEffect: failed to find target %d\n", targetID);
		return NULL;
	}

	if (!caster)
	{
		TRACE("CEffectEntityManager::CreateEffect: failed to find caster %d\n", casterID);
		return NULL;
	}

	if (casterID != CGame_Character::m_Master->m_CharaterID && targetID != CGame_Character::m_Master->m_CharaterID)
	{
		if (XSystem::m_nFrameNumber - target->m_nFrameNumber > 1 && XSystem::m_nFrameNumber - caster->m_nFrameNumber > 1)
			return NULL;
	}
	
	ent = CreateEffectInternal(type, selfDelete);
	if (!ent)
		return NULL;

	ent->m_casterID = casterID;
	ent->m_targetID = targetID;
	ent->m_flags = flags;	

	ent->m_extra = extra;


	if (!ent->OnCreate())
	{
		DeleteEffect(ent);
		return NULL;
	}
	
	return ent;
}


void CEffectEntityManager::PostDeleteEffect(CBaseEffectEntity *ent)
{
	ent->m_postDelete = true;
}

void CEffectEntityManager::DeleteEffect(CBaseEffectEntity *ent)
{
	if (!ent)
		return;

	ent->OnDestroy();

	if (m_pEntityList == ent)
		m_pEntityList = ent->m_next;

	if (ent->m_prev)
		ent->m_prev->m_next = ent->m_next;
	if (ent->m_next)
		ent->m_next->m_prev = ent->m_prev;
		
	SAFE_DELETE(ent);

	m_numEntities--;
}

void CEffectEntityManager::FrameMove(float time)
{
	CBaseEffectEntity *ent, *next;
	
	for (ent = m_pEntityList; ent; ent = next)
	{
		next = ent->m_next;
		
		if (ent->m_postDelete)
		{
			DeleteEffect(ent);
			continue;
		}

		if (!ent->FrameMove(time) && ent->m_selfDelete)
		{
			DeleteEffect(ent);
			continue;
		}
	}
}

void CEffectEntityManager::Render()
{
	CBaseEffectEntity *ent, *next;

	for (ent = m_pEntityList; ent; ent = next)
	{
		next = ent->m_next;
		if (ent->m_postDelete)
			continue;
		ent->Render();
	}
//	char sz[256];
//	sprintf(sz, "%d", m_numEntities);
//	CResource::m_pFont->DrawText(0, 0, D3DCOLOR_RGBA(255, 255, 255, 255), sz);
}