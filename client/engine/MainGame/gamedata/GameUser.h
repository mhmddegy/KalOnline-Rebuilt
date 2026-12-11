#ifndef __GAMEUSER_H__INCLUDED_
#define __GAMEUSER_H__INCLUDED_

#include "GameObject.h"
#include "GameMonster.h"
#include "GameCharacter.h"

#define METAMO_YUNGSANG		0	// 융상개군제
#define METAMO_TUGUK		4	// 투극
#define METAMO_GUNCHI		6	// 건치
#define METAMO_ORIGIN		15	// 원래의 형태

class CGameUser : public CGameTarget {
public:
	CGameUser();
	~CGameUser();

	void			ClearParts();

	void			OnChangedBone();
	void			OnChangedAni();
	void			OnChangedPart();
	void			OnChangedWeapon();

	void			Metamorphose(int type, int level);

	void			ModelChange(int	mAcNo, int mAcSubNo=1, BYTE byType=0);
	void			CharacterAnimation( int mAcNo, int mAcSubNo);
	void			GetPositionY();
	
	bool			SetMove(D3DXVECTOR3 &vPick);    

#ifndef _SOCKET_TEST
	void			ModelAttack(D3DXVECTOR3 &vPick);
#endif

	int				GetRandAttack();

	void			OnAnimationComplete();

	virtual void	FrameMove(DWORD dwTime);

	virtual void	RenderFlag(int flag);
	virtual void	RenderFlagShadow(int flag);
	virtual void	Render();
	virtual void	RenderShadow();
	virtual void	ProcessDirection(BYTE iDataNo);
	void			SetWeapon();	
	
	void			WearItem( WORD wItemIndex);

	void			Chk_MState( __int64 n64MState);		



	void			SetotherEffect(DWORD dMState, int targetID);

	/// 해당 유저에 펫을 부착한다!!!
	void			AttachPet(int kind);
	void			DetachPet();
	void			AddPetEffect(int type);
	void			DeleteWeaponEffect();

	

	/// 화주 이펙트 삭제시 사용한다.
	void			DeleteDefenceEffect();


	void			ChangeHelmetOption();

#ifdef _SOCKET_TEST
	void			ModelSkill(BYTE bySkill, int targetID, BYTE gubun, WORD wCurHP, WORD wCurHP_ADD, BYTE bSuccess);


	int				ActionType(int nAcNo, BYTE byRest=0);
#endif












	char			szGamerName[MAX_PATH];
	char			szGamerGuildName[MAX_PATH];
	char			szGamerGuildClass[MAX_PATH];
	int				m_SpeciesNo;
	int				m_JobNo;

    //! 무기장착 유무 무기를 가지고 있으면 1 가지지 않았다면 0
	int				m_ModeNo;

	int				m_PartNo[GO_PART];
	int				m_MotionNo[2]; //[GM_BIPCNT];

	int				m_ClothesItem[GO_PART];
	int				m_ClothesGubun[GO_PART];

	int				m_iWeaponSlot[4][2];

    //! 무기의 action을 저장하고 이 action으로 모델링 이름을 찾는다. action은 inititem에 존재
	int				m_WeaponNo[2];

	CStaticModel	m_ModelWeapon;
	int				m_ShieldNo[2];
	CStaticModel	m_ModelShield;
	int				m_FlagNo[2];
	CModel			m_ModelFlag;
	D3DXMATRIXA16	m_flagEffectMatrix;
	int				m_hWeaponParticle;
	int				m_hDefenseParticle;			            // 셋트 아이템 이펙트 파티클 
	BYTE			m_byHair;
	BYTE			m_byFace;
	BYTE			m_bSkillAttackSuccess;
	int				m_nTargetID_PvP;

	int 			m_metamoType;
	int				m_metamoLevel;

	BYTE			m_byAttackType;

	// 깃발 관련
	CTexture *		m_pFlagMarkTexture;
	int				m_hFlagParticle;
	D3DXCOLOR		m_flagInnerColor;
	D3DXCOLOR		m_flagOuterColor;
	D3DXVECTOR3		m_flagOrigin;

	int				m_petKind;
	CModel *		m_petModel;
	D3DXVECTOR3		m_petPos;
	float			m_petYaw;
	int				m_petYawTime;
	int				m_petMoveTime;
	int				m_petParticle;
	D3DXVECTOR3		m_pet_a, m_pet_b;
	float			m_pet_d1, m_pet_d2;

	float			m_oldRotate;

	// 조합 이펙트 위치 저장 sea 2006-03-10
	int nEffectCount;
    // 최종 이펙트 위치를 저장할 위치 값 ( 한 아이템에 최대 5개의 이펙트 )  00 -> 시작점 01 끝점 
	D3DXVECTOR3 vResultVec3[5];

    D3DXVECTOR3     m_vKite;

	
private:
	D3DXMATRIXA16	m_matWorld_Weapon_Prev;
	D3DXMATRIXA16	m_matWorld_Weapon_Current;

	DWORD			m_subTargets[64];
	int				m_numSubTargets;

    //! 65무기용 이펙트 고유번호
    int             m_effectExtension;



};

#endif // __GAMEUSER_H__INCLUDED_
