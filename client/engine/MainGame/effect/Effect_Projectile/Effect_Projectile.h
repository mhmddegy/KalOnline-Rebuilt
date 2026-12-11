#ifndef _EFFECT_ENTITY_H_INCLUDED_
#define _EFFECT_ENTITY_H_INCLUDED_

#include "../../XSystem.h"

#define MAX_SUB_TARGETS		256

//------------------------------------------------------------------------------------------------
// Effect Type
//
// NOTE: 여기 번호가 바뀌면 캐릭터 애니메이션 스크립트에 있는 이펙트 번호도 바껴야된다 (따라서 아래쪽에 추가할것)
// (관련있는 이펙트 = 마령군 침뱉기, 회복술 준비)
//------------------------------------------------------------------------------------------------
typedef enum
{
	ET_INVALID = 0,	
	ET_ICEBOLT,						// 빙격술 날라	
	ET_DEVILSPIRIT_SPIT,			// 마령군 침뱉기
	ET_FIREBALL,					// 폭화술
	ET_FIREBALL_SUBTARGET,
	ET_ICE_NOVA,					// 빙염술
	ET_FROST_BLAST,					// 
	ET_LIGHTNING,					// 낙뢰술 번개
	ET_LIGHTNING_RED,				// 빨간 번개
	ET_LIGHTNING_IMPACT_PREP,		// 충격술 준비
	ET_LIGHTNING_IMPACT,			// 충격술
	ET_SPARK,						// 환뢰술
	ET_MEDITATION,					// 명상
	ET_SELFHEALING,					// 치유
	ET_HEALING_PREP,				// 회복술 준비
	ET_HEALING,						// 회복술
	ET_LIGHT_REMEDY,				// 항전복술
	ET_LIGHT_REFECTION,				// 원기회복
	ET_RESURRECTION_PREP,			// 소생술 준비
	ET_RESURRECTION,				// 소생술
	ET_HASTE,						// 극표술
	ET_STONESHIELD,					// 인염술
	ET_STONESHIELD_PREP,			// 인염술 준비
	ET_BEHEADINGCHARM,				// 주술사 참수 부적 날라
	ET_STONE,						// 돌 날라
	ET_ARROW,						// 기본 화살
	ET_NEGATIVE_ARROW,				// 소극적 공격 화살
	ET_POISON_ARROW,				// 독 화살
	ET_EXPLOSION_ARROW,				// 폭열의 화살
	ET_IMMOLATION_ARROW,			// 희생의 일격 화살
	ET_STUNNING_ARROW,				// 심장 쏘기
	ET_CRITICAL_CHANCE,				// 치명적 타격 기회
	ET_WILD_STRENGTH,				// 
	ET_TAUNT,						// 우롱하기
	ET_UPPER_SLASH,					// 올려베기
	ET_LIGHTNING_EDGE,				// 섬광찌르기
	ET_WILD_ACCURACY,				//
	ET_FATAL_WOUNDS,				// 상처 벌리기
	ET_UPPER_SMASH,					// 강력한 올려베기
	ET_INFERNAL_ATTACK,				// 극악무도한 일격
	ET_INFERNAL_ATTACK_TH,			// 극악무도한 일격 (양손)
	ET_RAINFORCE_DEFENCE,			// 방어의 기운
	ET_CHANT_OF_PROTECT,			// 방어의 외침
	ET_CHANT_OF_HEALING,
	ET_CHARGED_ARROW_PREP,			// 모아서 쏘기 준비
	ET_CHARGED_ARROW,				// 모아서 쏘기
	ET_INFLECT_SURFFERING_PREP,		// 고통 준비
	ET_INFLECT_SURFFERING,			// 고통 
	ET_VITALITY_DRAIN,
	ET_CALL_LIGHTNING_PREP,			// 뇌격 소환술 준비
	ET_CALL_LIGHTNING,				// 뇌격 소환술
	ET_ICE_LANCE_PREP,				// 극빙술 준비
	ET_ICE_LANCE,					// 극빙술
	ET_EXPLOSION_PREP,				// 폭염술 준비
	ET_EXPLOSION,					// 폭염술`
	ET_MESMERIZATION_PREP,			// 최면하기 준비
	ET_MESMERIZATION,				// 최면하기
	ET_SPIRIT_BLAST_PREP,			
	ET_SPIRIT_BLAST,
	ET_SNOW_FIELD_PREP,
	ET_SNOW_FIELD,
	ET_ENCHANT_WEAPON_PREP,
	ET_ENCHANT_WEAPON,
	ET_AURA_OF_SHIELD_PREP,
	ET_AURA_OF_SHIELD,
	ET_MESH_OF_SPEED,
	ET_DARKNESS_VISION_PREP,
	ET_DARKNESS_VISION,	
	ET_SHIELD_ATTACK,
	ET_DASH_PREP,
	ET_MYSTIC_ARROW,
	ET_PALSY_DAMAGE,
	ET_FIREBOLT,					// 화공술 날라
	ET_METAMO_FOG_YUNGSANG,			// 둔갑 구름 융상개군제
	ET_METAMO_FOG_GUNCHI,			// 둔갑 구름 건치현령황선
	ET_METAMO_FOG_TUGUK,			// 둔갑 구름 투극
//	ET_YUNGSANG_FATAL_BLOW_PREP,	// 융상 강타 준비
	ET_YUNGSANG_FATAL_BLOW,			// 융상 강타 발동
//	ET_YUNGSANG_DEMOLITION_PREP,	// 융상 파괴 준비
	ET_YUNGSANG_DEMOLITION,			// 융상 파괴 발동
//	ET_YUNGSANG_FURY,				// 웅상 분노
//	ET_TUGUK_GROUND_SPLINTER_PREP,	// 투극 땅의 가시 준비
	ET_TUGUK_GROUND_SPLINTER,		// 투극 땅의 가시 발동
//	ET_TUGUK_SHADOW_FANG_PREP,		// 투극 그림자 송곳니 준비
	ET_TUGUK_SHADOW_FANG,			// 투극 그림자 송곳니 발동
	ET_TUGUK_DIAMOND_CLAW,			// 투극 금강조
//	ET_GUNCHI_ICE_TEMPEST_PREP,		// 건치 얼음 폭풍우 준비
	ET_GUNCHI_ICE_TEMPEST,			// 건치 얼음 폭풍우 발동
//	ET_GUNCHI_PHOENIX,				// 건치 불사조

	ET_BERSERK,						// 광포
	ET_FULL_SWING,					// 일섬
	ET_SACRIFICE,					// 희생
	ET_CHANT_OF_LIGHTNING,			// 뇌격방어의 외침
	ET_CHANT_OF_ICE,				// 빙격방어의 외침
	ET_CHANT_OF_FLAME,				// 화염방어의 외침
	ET_CHANGE_TO_VITALITY_PREP,		// 생명력 강화 준비
	ET_CHANGE_TO_VITALITY,			// 생명력 강화
	ET_CHANT_OF_ACCURACY,			// 명중 향상의 외침
	ET_CHANT_OF_BATTLE,				// 물리 공격 향상	
	ET_REINCARNATE_PREP,			// 소생 준비
	ET_REINCARNATE,					// 소생
	ET_SHIELD_OF_RESILIENCE,		// 생존 본능

	ET_RESIST_LIGHTNING,			// 전격 주술 저항
	ET_RESIST_ICE,					// 빙격 주술 저항
	ET_RESIST_FIRE,					// 화염 주술 저항
	ET_SILENT_SHOT_PREP,			// 강력한 침묵의 화살 준비
	ET_SILENT_SHOT,					// 강력한 침묵의 화살
	ET_RESIST_CURSE,				// 저주 주술 저항
	ET_RESIST_SPIRIT,				// 무속성 저항
	ET_EMERGENCY_ESCAPE,			// 긴급 탈출
	ET_CLOUD_SIGHT,					// 사정거리 감소
	ET_MANA_BURN_PREP,				// 기력 증발 준비
	ET_MANA_BURN,					// 기력 증발
	ET_MESH_OF_CHANCE,				// 치명적 타격의 저주
	ET_MESH_OF_FORCE,				// 힘의 저주
	ET_MESH_OF_HEALTH,				// 건강의 저주
	ET_MESH_OF_AGILITY,				// 민첩의 저주
	ET_CONSTRICT_MIND,				// 지능의 저주
	ET_CONSTRICT_WISDOM,			// 지혜의 저주
	ET_VANISH_WALL,					// 방어의 저주
	ET_POISON_CLOUD_PREP,			// 독구름 준비
	ET_POISON_CLOUD,				// 독구름
	ET_VANISH_CONFIDENCE,			// 자신감 상실
	ET_DESTROY_SIGHT_PREP,			// 시야 봉쇄 준비
	ET_DESTROY_SIGHT,				// 시야 봉쇄
	ET_BENEFIT_ABLATION_PREP,		// 마법 제거 준비
	ET_BENEFIT_ABLATION,			// 마법 제거

	ET_CHAIN_LIGHTNING_PREP,		// 환격술, 발동은 ET_LIGHTNING 을 사용
	ET_THUNDER,						// 낙뢰진 공술		 
	ET_THUNDER_STORM_PREP,			// 번개 폭풍 준비
	ET_THUNDER_STORM,				// 번개 폭풍		
	ET_ICE_REQUIEM_PREP,			// 냉기의 속박술 준비
	ET_ICE_REQUIEM,					// 냉기의 속박술
	ET_ICE_STORM_PREP,				// 얼음 폭풍 준비
	ET_ICE_STORM,					// 얼음 폭풍
	ET_EXPLOSIVE_BURST_PREP,		// 발화술 준비
	ET_EXPLOSIVE_BURST,				// 발화술
	ET_FIRE_RAIN_PREP,				// 화염의 폭풍 준비	
	ET_BLESSED_STRENGTH,			// 근력 강화술
	ET_BLESSED_HEALTH,				// 체력 강화술
	ET_BLESSED_DEXTURITY,			// 신속 강화술
	ET_BLESSED_INTELIGENCE,			// 지력 강화술
	ET_ANGELIC_DEXTURITY,			// 치명적 일격 향상
	ET_PURGE_PREP,					// 정화 준비
	ET_PURGE,						// 정화
//	ET_INSTANCE_HEAL,				// 완전한 회복술
	ET_REINFORCE_SIGHT,				// 사정거리 상승
//	ET_PARTY_HEAL,					// 전체회복술
//	ET_PARTY_INSTANCE_HEAL,			// 완전한 전체회복술
//	ET_GREATE_REFACTION,			// 완전치유의 비술
	ET_AMNESIA_PREP,				// 기억상실 준비
	ET_AMNESIA,						// 기억상실

	ET_DOKKEBI_ANGER_PREP,			// 도깨비의 분노 준비
	ET_DOKKEBI_ANGER,				// 도깨비의 분노
	ET_DOKKEBI_ANGER_DAMAGE,		// 도깨비의 분노 데미지
	ET_DOKKEBI_FURY_PREP,			// 도깨비의 진노 준비
	ET_DOKKEBI_FURY,				// 도깨비의 진노
	ET_DOKKEBI_FURY_DAMAGE,			// 도깨비의 진노 데미지
	ET_DOKKEBI_SUMMON_PREP,			// 도깨비의 소환 준비
	ET_DOKKEBI_SUMMON,				// 도깨비의 소환
	ET_DOKKEBI_SLAM_GROUND_PREP,	// 대지의 땅울림 준비
	ET_DOKKEBI_SLAM_GROUND,			// 대지의 땅울림 
	ET_DOKKEBI_TELEPORT_PREP,		// 공간이동 준비
	ET_DOKKEBI_TELEPORT,			// 공간이동
	ET_DOKKEBI_SUCK_SOUL_FIRE_PREP,	// 혼불 흡수 준비
	ET_DOKKEBI_SUCK_SOUL_FIRE,		// 혼불 흡수
	ET_DOKKEBI_MOON_SKIN_PREP,		// 도깨비 달의 외피 준비
	ET_DOKKEBI_MOON_SKIN,			// 도깨비 달의 외피
	ET_DOKKEBI_PROTECTION_OF_MOON_PREP, // 달의 보호 준비
	ET_DOKKEBI_PROTECTION_OF_MOON,	// 달의 보호
	ET_DOKKEBI_SUBLIMATION_PREP,	// 승화 준비
	ET_DOKKEBI_SUBLIMATION_PREP_DAMAGE,	// 승화 준비 데미지
	ET_DOKKEBI_SUBLIMATION,			// 승화
	ET_DOKKEBI_SUBLIMATION_DAMAGE,	// 승화 데미지
	ET_DOKKEBI_POKJU_PREP,			// 도깨비의 폭주 준비
	ET_DOKKEBI_POKJU,				// 도깨비의 폭주

	ET_IGNITION,					// 완전발화
	ET_SUNKEN,
	ET_ACID_SPORE,					// 염산 덩어리
	ET_PURGATORIAL_FLAME,			// 연옥의 불길
	ET_ANNIHILATE_FLAME,			// 섬멸의 불길

	ET_MONSTER_LIGHTNING,
	ET_MONSTER_SPARK,
	ET_MONSTER_FIREBOLT,
	ET_MONSTER_DEATHPERFECTION,		// 완전한 죽음

	ET_MONSTER_SIEGEGUNSHOOTING,		// sea 2006-01-19 발사 
	ET_MONSTER_SIEGEGUNBOOM,			// sea 2006-01-19 폭발

	ET_ITEMMIXING_FLAME,			// 조합 시스템
	ET_ITEMMIXING_ICE,
	ET_ITEMMIXING_LIGHT,
	ET_ITEMMIXING_POISON,
	ET_ITEMMIXING_PARAL,

	ET_MONSTER_SAMURAI,
	ET_MONSTER_MOUNTAIN,
	ET_MONSTER_VACUUM,
	ET_MONSTER_MOUNTAIN_2,

//	ET_MONSTER_SOULOFGOUND,			
	ET_MONSTER_YAMATOBLAST,			// 야마토의 폭발
	ET_MONSTER_YAMATOBLAST2,		// 야마토의 폭발 시전
	ET_MONSTER_KIHONSOOL,			// 귀혼술... 
	ET_MONSTER_SOULOFGOUND,			// 대지의 혼 

	ET_MONSTER_WOLFRPARED,			// 늑대의 포효
	ET_MONSTER_STRIKE,				// 설인의 내려치기 








	MAX_EFFECT_TYPES
} effectType_t;

class CBaseEffectEntity {
public:
	friend class CEffectEntityManager;

	virtual bool			FrameMove(float time) = 0;
	virtual void			Render() = 0;

	virtual bool			OnCreate() = 0;
	virtual void			OnDestroy() = 0;

protected:
	DWORD					m_casterID;			// 시전자 id
	DWORD					m_targetID;			// 대상자 id
	BYTE					m_flags;
	float					m_extra;
	char					m_modelName[64];
	D3DXVECTOR3				m_position;
	float					m_angle;

	bool					m_selfDelete;
	bool					m_postDelete;



	CBaseEffectEntity *		m_prev;
	CBaseEffectEntity *		m_next;	
};

/**
 * 이펙트 개체를 관리하는 클래스
 *
 * \date 2007-08-20
 * write oen
 */
class CEffectEntityManager {
public:
	void					Init();                 //!<  초기화
	void					Shutdown();             //!<  모든 개체 삭제

	void					FrameMove(float time);  //!<  프레임당 호출 함수

	void					Render();               //!<  렌더 함수

// 이펙트 관리 클래스( diob)

    CBaseEffectEntity *		CreateEffect(effectType_t type, DWORD casterID, DWORD targetID,
                                    BYTE flags, float extra = 0.0f, bool selfDelete = true);


	/**
	 *  이펙트 개체 삭제
	 * \param *ent 
	 */
	void					DeleteEffect(CBaseEffectEntity *ent);

	/**
	 *  뒤 이펙트 삭제?
	 * \param *ent 
	 */
	void					PostDeleteEffect(CBaseEffectEntity *ent);

private:
	// CreateEffect 함수 내부적으로 호출
	CBaseEffectEntity *		CreateEffectInternal(effectType_t type, bool selfDelete = true);

	CBaseEffectEntity *		m_pEntityList;              //!<  이펙트 리스트
	int						m_numEntities;              //!<  이펙트 수
};

extern CEffectEntityManager	g_effectEntityManager;

#endif