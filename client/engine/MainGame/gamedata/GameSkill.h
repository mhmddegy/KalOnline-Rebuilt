#ifndef _GAME_SKILL_H_INCLUDED_
#define _GAME_SKILL_H_INCLUDED_

typedef struct skillEffect_s {
	int		job;			// 직업인덱스 (0: 무사, 1: 주술사, 2: 궁수, 3: 몬스터, 255: 신수)	
	int		type;			// 스킬 이펙트 타입 구분 (0: 시전, 1: 발동)
	int		skill;			// 스킬 인덱스	

	int		effect;			// 스킬 이펙트 (gubun == 1)
	int		effect2;		// 스킬 이펙트 (gubun == 2)
} skillEffect_t;

const skillEffect_t *FindSkillEffect(int job, int type, int skill);

#endif