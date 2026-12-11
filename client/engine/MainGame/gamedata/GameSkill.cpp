#include "StdAfx.h"
#include "GameSkill.h"
#include "../Effect/Effect_Projectile/Effect_Projectile.h"

// NOTE: 앞에 숫자 3개 대로 순서 지킬것!!
static const skillEffect_t g_skillEffects[] =
{
	// 무사 스킬 이펙트 - 시전
	{ 0, 0, 21, ET_DASH_PREP, 0 },
	//	{ 0, 0, 33, 0, 0 },								// 생존 본능
	{ 0, 0, 34, ET_CHANGE_TO_VITALITY_PREP, 0 },		// 생명력 강화
	{ 0, 0, 35, ET_REINCARNATE_PREP, 0 },				// 소생술

	// 무사 스킬 이펙트 - 발동
	//	{ 0, 1, 3, 0, 0 },								// 벼락치기
	{ 0, 1, 4, ET_TAUNT, 0 },							// 우롱하기
	//	{ 0, 1, 5, 0, 0 },								// 초월의 일격
	{ 0, 1, 8, ET_TAUNT, 0 },	
	{ 0, 1, 10, ET_WILD_ACCURACY, 0 },					// wild accuracy
	{ 0, 1, 16, ET_UPPER_SMASH, 0 },					// 올려 치기
	{ 0, 1, 17, ET_INFERNAL_ATTACK, 0 },				// 극악무도한 공격
	{ 0, 1, 18, ET_RAINFORCE_DEFENCE, 0 },				// 방어의 기운
	//	{ 0, 1, 19, 0, 0 },								// 방어의 외침
	{ 0, 1, 22, ET_SHIELD_ATTACK, 0 },
	{ 0, 1, 23, ET_CHANT_OF_HEALING, 0 },				// 회복의 외침
	{ 0, 1, 24, ET_BERSERK, 0 },						// 광포
	{ 0, 1, 25, ET_FULL_SWING, 0 },						// 일섬
	{ 0, 1, 26, ET_SACRIFICE, 0 },						// 희생
	{ 0, 1, 27, ET_CHANT_OF_LIGHTNING, 0 },				// 뇌격방어의 외침
	{ 0, 1, 28, ET_CHANT_OF_ICE, 0 },					// 빙격방어의 외침
	{ 0, 1, 29, ET_CHANT_OF_FLAME, 0 },					// 화염방어의 외침
	{ 0, 1, 30, ET_CHANGE_TO_VITALITY, 0 },				// 생명력 강화
	{ 0, 1, 31, ET_CHANT_OF_ACCURACY, 0 },				// 명중 향상의 외침
	{ 0, 1, 32, ET_CHANT_OF_BATTLE, 0 },				// 물리 공격 향상의 외침
	{ 0, 1, 33, ET_CHANGE_TO_VITALITY, 0 },				// 생존 본능
	{ 0, 1, 34, ET_SHIELD_OF_RESILIENCE, 0 },			// 탄력의 방패
	{ 0, 1, 35, ET_REINCARNATE, 0 },					// 소생술

	// 주술사 스킬 이펙트 - 시전
	{ 1, 0,	9, ET_LIGHTNING_IMPACT_PREP, 0 },			// 충격술
	{ 1, 0, 10, ET_HEALING_PREP, 0 },					// 회복술	
	{ 1, 0, 16, ET_RESURRECTION_PREP, 0 },				// 소생술
	{ 1, 0, 17, ET_STONESHIELD_PREP, 0 },				// 인염술
	{ 1, 0, 18, ET_STONESHIELD_PREP, 0 },				// 인염술
	{ 1, 0, 19, ET_STONESHIELD_PREP, 0 },				// 인염술
	{ 1, 0, 20, ET_STONESHIELD_PREP, 0 },				// 인염술
	{ 1, 0, 21, ET_STONESHIELD_PREP, 0 },				// 인염술
	{ 1, 0, 22, ET_HEALING_PREP, 0 },					// 회복술
	{ 1, 0, 31, ET_CALL_LIGHTNING_PREP, 0 },			// 뇌격 소환술
	{ 1, 0, 32, ET_ICE_LANCE_PREP, 0 },					// 극빙술
	{ 1, 0, 33, ET_EXPLOSION_PREP, 0 },					// 폭염술
	{ 1, 0, 34, ET_RESURRECTION_PREP, 0 },				// 소환술
	{ 1, 0, 35, ET_HEALING_PREP, 0 },					// 대회복술
	{ 1, 0, 36, ET_MESMERIZATION_PREP, 0 },				// 최면술
	{ 1, 0, 37, ET_SNOW_FIELD_PREP, 0 }, 
	{ 1, 0, 38, ET_ENCHANT_WEAPON_PREP, 0 }, 
	{ 1, 0, 39, ET_AURA_OF_SHIELD_PREP, 0 }, 
	{ 1, 0, 40, ET_SPIRIT_BLAST_PREP, 0 }, 
	{ 1, 0, 41, ET_CHAIN_LIGHTNING_PREP, 0 },			// 환격술
	{ 1, 0, 42, ET_CALL_LIGHTNING_PREP, 0 },			// 낙뢰진 공술
	{ 1, 0, 43, ET_THUNDER_STORM_PREP, 0 },				// 번개 폭풍
	{ 1, 0, 44, ET_ICE_REQUIEM_PREP, 0 },				// 냉기의 속박술
	{ 1, 0, 45, ET_ICE_STORM_PREP, 0 },					// 얼음 폭풍
	{ 1, 0, 46, ET_EXPLOSION_PREP, 0 },					// 폭염술
	{ 1, 0, 47, ET_EXPLOSIVE_BURST_PREP, 0 },			// 발화술
	{ 1, 0, 48, ET_FIRE_RAIN_PREP, 0 },					// 화염의 폭풍
	{ 1, 0, 49, ET_AURA_OF_SHIELD_PREP, 0 },			// 근력 강화술
	{ 1, 0, 50, ET_AURA_OF_SHIELD_PREP, 0 },			// 체력 강화술
	{ 1, 0, 51, ET_AURA_OF_SHIELD_PREP, 0 },			// 신속 강화술
	{ 1, 0, 52, ET_AURA_OF_SHIELD_PREP, 0 },			// 지력 강화술
	{ 1, 0, 53, ET_AURA_OF_SHIELD_PREP, 0 },			// 치명적 일격 향상
	{ 1, 0, 54, ET_PURGE_PREP, 0 },						// 정화
	{ 1, 0, 61, ET_AMNESIA_PREP, 0 },					// 기억상실
	{ 1, 0, 63, ET_STONESHIELD_PREP, 0 },				// 인표술

	// 주술사 스킬 이펙트 - 발동
	{ 1, 1, 1, ET_BEHEADINGCHARM, 0 },					// 주술사 참수
	{ 1, 1, 2, ET_FIREBOLT, 0 },						// 화공술
	{ 1, 1, 3, ET_ICEBOLT, 0 },							// 빙격술
	{ 1, 1, 4, ET_LIGHTNING, 0 },						// 뇌격술
	{ 1, 1, 8, ET_HEALING, 0 },
	{ 1, 1, 9, ET_LIGHTNING_IMPACT, 0 },				// 충격술		
	{ 1, 1, 10, ET_HEALING, 0 },						// 회복술
	{ 1, 1, 15, ET_MEDITATION, 0 },						// 명상
	{ 1, 1, 16, ET_RESURRECTION, 0 },					// 소생술		
	{ 1, 1, 17, ET_STONESHIELD, 0 },					// 인염술
	{ 1, 1, 18, ET_STONESHIELD, 0 },
	{ 1, 1, 19, ET_STONESHIELD, 0 },
	{ 1, 1, 20, ET_STONESHIELD, 0 },
	{ 1, 1, 21, ET_STONESHIELD, 0 },
	{ 1, 1, 22, ET_HEALING, 0 },						// 전흔술
	{ 1, 1, 23, ET_SPARK, 0 },							// 환뢰술
	{ 1, 1, 24, ET_ICE_NOVA, 0 },						// 빙염술
	{ 1, 1, 25, ET_FIREBALL, ET_FIREBALL_SUBTARGET },	// 폭화술
	//{ 1, 1, 26, ET_HASTE, 0 },						// 극표술 (현재는 애니메이션 스크립트 상에 있으므로 무시)
	{ 1, 1, 27, ET_FROST_BLAST, 0 },					// 결빙술
	{ 1, 1, 28, 0, ET_LIGHT_REMEDY },					// 항전복술
	{ 1, 1, 29, ET_LIGHT_REFECTION, 0 },				// 원기회복
	{ 1, 1, 31, ET_CALL_LIGHTNING, 0 },					// 뇌격 소환술
	{ 1, 1, 32, ET_ICE_LANCE, 0 },						// 극빙술
	{ 1, 1, 33, ET_EXPLOSION, 0 },						// 폭염술
	{ 1, 1, 34, ET_RESURRECTION, 0 },					// 소환술
	{ 1, 1, 35, ET_HEALING, 0 },						// 대회복술
	{ 1, 1, 36, ET_MESMERIZATION, 0 },					// 최면술
	{ 1, 1, 37, ET_SNOW_FIELD, 0 },						// 한기의 결박술
	{ 1, 1, 38, ET_ENCHANT_WEAPON, 0 },					// 무기 강화
	{ 1, 1, 39, ET_AURA_OF_SHIELD, 0 },
	{ 1, 1, 40, ET_SPIRIT_BLAST, 0 },
	{ 1, 1, 41, ET_LIGHTNING, ET_LIGHTNING },			// 환격술
	{ 1, 1, 42, ET_THUNDER, 0 },						// 낙뢰진 공술
	//	{ 1, 1, 43, ET_THUNDER_STORM, 0 },				// 번개 폭풍 (S2C_CREATEMONSTER 로 온다)
	{ 1, 1, 44, ET_ICE_REQUIEM, 0 },					// 냉기의 속박술
	//	{ 1, 1, 45, ET_ICE_STORM, 0 },					// 얼음 폭풍 (S2C_CREATEMONSTER 로 온다)
	{ 1, 1, 46, ET_EXPLOSION, 0 },						// 폭발술
	{ 1, 1, 47, ET_EXPLOSIVE_BURST, ET_EXPLOSIVE_BURST },// 발화술
	//	{ 1, 1, 48, ET_FIRE_RAIN, 0 },					// 화염의 폭풍 (S2C_CREATEMONSTER 로 온다)
	{ 1, 1, 49, ET_BLESSED_STRENGTH, 0 },				// 근력 강화술
	{ 1, 1, 50, ET_BLESSED_HEALTH, 0 },					// 체력 강화술
	{ 1, 1, 51, ET_BLESSED_DEXTURITY, 0 },				// 신속 강화술
	{ 1, 1, 52, ET_BLESSED_INTELIGENCE, 0 },			// 지력 강화술
	{ 1, 1, 53, ET_ANGELIC_DEXTURITY, 0 },				// 치명적 일격 향상
	{ 1, 1, 54, ET_PURGE, 0 },							// 정화
	{ 1, 1, 55, ET_HEALING, 0 },						// 완전한 회복술
	{ 1, 1, 56, ET_REINFORCE_SIGHT, 0 },				// 사정거리 상승
	{ 1, 1, 57, ET_HEALING, ET_HEALING },				// 전체회복술
	{ 1, 1, 58, ET_HEALING, ET_HEALING },				// 완전한 전체회복술
	{ 1, 1, 59, ET_HEALING, 0 },						// 완전치유의 비술
	{ 1, 1, 61, ET_AMNESIA, 0 },						// 기억상실
	{ 1, 1, 63, ET_STONESHIELD, 0 },					// 인표술


    // 궁수 스킬 이펙트 - 시전
	{ 2, 0, 16, ET_CHARGED_ARROW_PREP, 0 },				// 모아서 쏘기
	{ 2, 0, 19, ET_INFLECT_SURFFERING_PREP, 0 },		// 고통
	{ 2, 0, 23, ET_DARKNESS_VISION_PREP, 0 },
	{ 2, 0, 27, ET_SILENT_SHOT_PREP, 0 },				// 강력한 침묵의 화살
	{ 2, 0, 34, ET_MANA_BURN_PREP, 0 },					// 기력 증발
	{ 2, 0, 41, ET_VANISH_WALL, 0 },					// 방어의 저주
	{ 2, 0, 42, ET_POISON_CLOUD_PREP, 0 },				// 독구름
	{ 2, 0, 44, ET_DESTROY_SIGHT_PREP, 0 },				// 시야 봉쇄
	{ 2, 0, 45, ET_BENEFIT_ABLATION_PREP, 0 },			// 마법 제거	

	// 궁수 스킬 이펙트 - 발동
	{ 2, 1, 4, ET_NEGATIVE_ARROW, 0 },					// 소극적 공격
	{ 2, 1, 5, ET_IMMOLATION_ARROW, 0 },				// 희생의 일격
	{ 2, 1, 7, ET_CRITICAL_CHANCE, 0 },					// 치명적 타격 기회
	{ 2, 1, 9, ET_STUNNING_ARROW, 0 },					// 심장쏘기
	{ 2, 1, 10, ET_WILD_STRENGTH, 0 },					// 근력 강화
	{ 2, 1, 13, ET_POISON_ARROW, 0 },					// 독화살
	{ 2, 1, 14, ET_EXPLOSION_ARROW, 0 },				// 폭열화살
	{ 2, 1, 16, ET_CHARGED_ARROW, 0 },					// 모아서 쏘기
	{ 2, 1, 18, ET_VITALITY_DRAIN, 0 },					// 생명력 흡수
	{ 2, 1, 19, ET_INFLECT_SURFFERING, 0 },				// 고통
	//	{ 2, 1, 21, ET_MYSTIC_ARROW, 0 },				// 신비한 화살 (따로 처리)
	{ 2, 1, 22, ET_MESH_OF_SPEED, 0 },
	{ 2, 1, 23, ET_DARKNESS_VISION, 0 },
	{ 2, 1, 24, ET_RESIST_LIGHTNING, 0 },				// 전격 주술 저항
	{ 2, 1, 25, ET_RESIST_ICE, 0 },						// 빙격 주술 저항
	{ 2, 1, 26, ET_RESIST_FIRE, 0 },					// 화염 주술 저항
	{ 2, 1, 27, ET_SILENT_SHOT, 0 },					// 강력한 침묵의 화살
	{ 2, 1, 28, ET_RESIST_CURSE, 0 },					// 저주 주술 저항
	{ 2, 1, 29, ET_RESIST_SPIRIT, 0 },					// 무속성 저항
	{ 2, 1, 31, ET_EMERGENCY_ESCAPE, 0 },				// 긴급 탈출
	{ 2, 1, 33, ET_CLOUD_SIGHT, 0 },					// 사정거리 감소
	{ 2, 1, 34, ET_MANA_BURN, 0 },						// 기력 증발
	{ 2, 1, 35, ET_MESH_OF_CHANCE, 0 },					// 치명적 타격의 저주
	{ 2, 1, 36, ET_MESH_OF_FORCE, 0 },					// 힘의 저주
	{ 2, 1, 37, ET_MESH_OF_HEALTH, 0 },					// 건강의 저주
	{ 2, 1, 38, ET_MESH_OF_AGILITY, 0 },				// 민첩의 저주
	{ 2, 1, 39, ET_CONSTRICT_MIND, 0 },					// 지능의 저주
	{ 2, 1, 40, ET_CONSTRICT_WISDOM, 0 },				// 지혜의 저주
	{ 2, 1, 41, ET_VANISH_WALL, 0 },					// 방어의 저주
	//	{ 2, 1, 42, ET_POISON_CLOUD, 0 },				// 독구름 (S2C_CREATEMONSTER 로 온다)
	{ 2, 1, 43, ET_VANISH_CONFIDENCE, 0 },				// 자신감 상실
	{ 2, 1, 44, ET_DESTROY_SIGHT, 0 },					// 시야 봉쇄
	{ 2, 1, 45, ET_BENEFIT_ABLATION, 0 },				// 마법 제거

	// 몬스터 스킬 이펙트 - 시전
	{ 3, 0, 0, ET_DOKKEBI_ANGER_PREP, 0 },				// 도깨비의 분노
	{ 3, 0, 1, ET_DOKKEBI_FURY_PREP, 0 },				// 도깨비의 분노
	{ 3, 0, 2, ET_DOKKEBI_SUMMON_PREP, 0 },				// 도깨비의 진노
	{ 3, 0, 3, ET_DOKKEBI_SLAM_GROUND_PREP, 0 },		// 대지의 땅울림
	{ 3, 0, 4, ET_DOKKEBI_TELEPORT_PREP, 0 },			// 공간이동
	{ 3, 0, 5, ET_DOKKEBI_SUCK_SOUL_FIRE_PREP, 0 },		// 혼불 흡수
	{ 3, 0, 6, ET_DOKKEBI_MOON_SKIN_PREP, 0 },			// 도깨비 달의 외피
	{ 3, 0, 7, ET_DOKKEBI_PROTECTION_OF_MOON_PREP, 0 },	// 달의 보호
	{ 3, 0, 8, ET_DOKKEBI_SUBLIMATION_PREP, ET_DOKKEBI_SUBLIMATION_PREP_DAMAGE },// 승화
	{ 3, 0, 13, ET_DOKKEBI_POKJU_PREP, 0 },				// 도깨비의 폭주

	{ 3, 0, 17, ET_MONSTER_DEATHPERFECTION },			// 완전한 죽음	

//	{ 3, 0, 29, ET_LIGHTNING_PREP, 0 },					// 몬스터 낙뢰술
//	{ 3, 0, 30, ET_SPARK_PREP, 0 },						// 몬스터 환뢰술
//	{ 3, 0, 31, ET_FIREBOLT_PREP, 0 },					// 몬스터 화공술
//	{ 3, 0, 32, ET_LIGHTNING_IMPACT_PREP, 0 },			// 몬스터 충격술
//	{ 3, 0, 33, ET_FIREBALL_PREP, 0 },		`			// 몬스터 폭화술	

	// 몬스터 스킬 이펙트 - 발동
	{ 3, 1, 0, ET_DOKKEBI_ANGER, ET_DOKKEBI_ANGER_DAMAGE },	// 도깨비의 분노
	{ 3, 1, 1, ET_DOKKEBI_FURY, ET_DOKKEBI_FURY_DAMAGE },// 도깨비의 진노
	{ 3, 1, 2, ET_DOKKEBI_SUMMON, 0 },					// 도깨비의 소환
	{ 3, 1, 3, ET_DOKKEBI_SLAM_GROUND, 0 },				// 대지의 땅울림 
	{ 3, 1, 4, ET_DOKKEBI_TELEPORT, 0 },				// 공간이동
	{ 3, 1, 5, ET_DOKKEBI_SUCK_SOUL_FIRE, 0 },			// 혼불 흡수
	{ 3, 1, 6, ET_DOKKEBI_MOON_SKIN, 0 },				// 도깨비 달의 외피
	{ 3, 1, 7, ET_DOKKEBI_PROTECTION_OF_MOON, 0 },		// 달의 보호
	{ 3, 1, 8, ET_DOKKEBI_SUBLIMATION, ET_DOKKEBI_SUBLIMATION_DAMAGE },	// 승화
	{ 3, 1, 13, ET_DOKKEBI_POKJU, 0 },					// 도깨비의 폭주

//	{ 3, 1, 14, ET_ }, // 벌레 부화
//	{ 3, 1, 15, ET_ }, // 유충 부화
//	{ 3, 1, 16, ET_ }, // 알 소환
//	{ 3, 1, 17, ET_ }, // 완전한 죽음
//	{ 3, 1, 18, ET_ }, // 휘두르기1
//	{ 3, 1, 19, ET_ }, // 휘두르기2
//	{ 3, 1, 20, ET_ }, // 대지의 땅울림
	//{ 3, 1, 21, ET_DOKKEBI_POKJU },					// 화염초 소환
	{ 3, 1, 22, ET_ACID_SPORE },						// 염산 덩어리
	{ 3, 1, 23, ET_IGNITION },							// 완전 발화
	//{ 3, 1, 24, ET_DOKKEBI_POKJU },					// 분리
	{ 3, 1, 25, ET_PURGATORIAL_FLAME },					// 불덩이 발사
	{ 3, 1, 26, ET_PURGATORIAL_FLAME },					// 연옥의 불길
	{ 3, 1, 27, ET_ANNIHILATE_FLAME },					// 섬멸의 불길
	//{ 3, 1, 28, ET_DOKKEBI_POKJU },					// 괴수 소환
	{ 3, 1, 29, ET_MONSTER_LIGHTNING, 0 },				// 몬스터 낙뢰술
	{ 3, 1, 30, ET_MONSTER_SPARK, 0 },					// 몬스터 환뢰술
	{ 3, 1, 31, ET_MONSTER_FIREBOLT, 0 },				// 몬스터 화공술
	{ 3, 1, 32, ET_LIGHTNING_IMPACT, 0 },				// 몬스터 충격술
	{ 3, 1, 33, ET_FIREBALL, ET_FIREBALL_SUBTARGET },	// 몬스터 폭화술	

//	{ 3, 1, 35, ET_SUNKEN, 0 },							// 촉수 공격		// sea 2006-01-19 스킬에서 공격으로 변경

//- sea 2006-01-19 발사, 폭발---------------------------------------------------------------------------------------
	{ 3, 1, 35,	ET_MONSTER_SIEGEGUNSHOOTING},
	{ 3, 1, 36,	ET_MONSTER_SIEGEGUNBOOM},
	
//- 독도이벤트 sea 2006-05-26---------------------------------------------------------------------------------------
	{ 3, 1, 37, ET_MONSTER_SAMURAI },				// 사무라이 검기 
	{ 3, 1, 38, ET_MONSTER_MOUNTAIN, 0 },				// 후지산 폭발
	{ 3, 1, 39, ET_MONSTER_VACUUM, 0 },	// 진공파
	{ 3, 1, 40, ET_MONSTER_MOUNTAIN_2, 0 },	// 후지산 폭발 광역
	
	{ 3, 1, 41, ET_MONSTER_YAMATOBLAST, 0 },	// 야마토의 폭발
	{ 3, 1, 42, ET_MONSTER_KIHONSOOL, 0 },		//  귀혼술...
	{ 3, 1, 43, ET_MONSTER_YAMATOBLAST2, 0 },	// 야마토의 폭발 광역
	{ 3, 1, 44, ET_MONSTER_SOULOFGOUND, 0 },	// 대지의 혼

//- 크리스마스 이벤트 sea 2006-12-06----------------------------------------------------------------------------------
	{ 3, 1, 45, ET_MONSTER_WOLFRPARED, 0 },	// 늑대의 포효
	{ 3, 1, 46, ET_MONSTER_STRIKE, 0 },	// 설인의 내려치기 



	// 신수 스킬 이펙트 - 시전
//	{ 255, 0, 64, 0, 0 },								// 건치 한줄기 강한 번개
//	{ 255, 0, 65, ET_GUNCHI_ICE_TEMPEST_PREP, 0 },		// 건치 얼음폭풍우
//	{ 255, 0, 67, ET_YUNGSANG_FATAL_BLOW_PREP, 0 },		// 융상 강타
//	{ 255, 0, 68, ET_YUNGSANG_DEMOLITION_PREP, 0 },		// 융상 파괴
//	{ 255, 0, 70, ET_TUGUK_GROUND_SPLINTER_PREP, 0 },	// 투극 땅의 가시
//	{ 255, 0, 71, ET_TUGUK_SHADOW_FANG_PREP, 0 },		// 투극 그림자 송곳니	


	// 신수 스킬 이펙트 - 발동
	{ 255, 1, 64, ET_LIGHTNING_RED, 0 },				// 건치 한줄기 강한 번개
	{ 255, 1, 65, ET_GUNCHI_ICE_TEMPEST, 0 },			// 건치 얼음폭풍우
//	{ 255, 1, 66, ET_GUNCHI_PHOENIX, 0 },				// 건치 불사조
	{ 255, 1, 67, ET_YUNGSANG_FATAL_BLOW, 0 },			// 융상 강타
	{ 255, 1, 68, ET_YUNGSANG_DEMOLITION, 0 },			// 융상 파괴
//	{ 255, 1, 69, ET_YUNGSANG_FURY, 0 },				// 융상 분노
	{ 255, 1, 70, ET_TUGUK_GROUND_SPLINTER },			// 투극 땅의가시
	{ 255, 1, 71, ET_TUGUK_SHADOW_FANG, 0 },			// 투극 그림자 송곳니
	{ 255, 1, 72, ET_TUGUK_DIAMOND_CLAW, 0 },			// 투극 금강조

};

const skillEffect_t *FindSkillEffect(int job, int type, int skill)
{
	const skillEffect_t *se;
	int key, findkey;
	int count;
	int start, end, mid;	

	findkey = (job << 16) + (type << 8) + skill;
	count = sizeof(g_skillEffects) / sizeof(g_skillEffects[0]);
	start = 0;
	end = count - 1;

	while (start <= end)
	{
		mid = (start + end) >> 1;
		
		se = &g_skillEffects[mid];
		key = (se->job << 16) + (se->type << 8) + (se->skill);
		if (findkey == key)
		{
			return se;
		}

		if (findkey > key)
			start = mid + 1;
		else
			end = mid - 1;
	}

	return NULL;
}