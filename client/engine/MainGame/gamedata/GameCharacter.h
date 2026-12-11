#ifndef __GAME_CHARACTER_H
#define __GAME_CHARACTER_H


#include "../Model.h"
#include "../../common/common.h"
#include "../XMacro.h"
//#include "../Effect/Effect_Sprite/Effect_TraceSprite.h"
#include "../Effect/Effect_Fx/Effect_Fx.h"
#include "../Effect/Effect_Projectile/Effect_Projectile.h"
//#include "../XPointSystem.h"


#define MAX_EFFECT_PARTICLES	32

class XFont;

class CGameUser;
class CGameMonster;
class CGameNpc;
class CGameEffect;
class CGameSound;
class CGameDropItem;
class XSound;

/**
 * 게임속에 등장하는 모든 캐릭터들(monster, npc, user)의 기본 특징을 가진 클래스
 *
 * \date 2007-08-14
 * write oen
 */
class CGameTarget : public CModel {

public:
	CGameTarget();
	~CGameTarget();


	DWORD				m_CharaterID;                       //@  캐릭터 고유 id

	DWORD				m_dwGID;                            //@  길드 ID
	const char *		m_pCharaterName;                    //@  캐릭터 명
	char				m_pCharaterGuildName[MAX_PATH];     //@  길드명
	char 				m_pCharaterGuildClassName[MAX_PATH];//@  길드등급명


	BYTE				m_byKind;		        //@  캐릭터종류 CK_PLAYER CK_MONSTER
	BYTE				m_byEnd;                //@  캐릭터끝?
	int					m_vServerPt[3];         //@  서버포인터?

	D3DXVECTOR3			m_vPosi;                //@  캐릭터위치
	D3DXVECTOR3			m_vAttack;              //@  캐릭터 공격 방향?
	D3DXVECTOR3			m_vMove;                //@  캐릭터 움직임(이동량일듯)

	D3DXMATRIX			m_matRotPos;            //@  회전위치행렬? 스케일 값 적용안된 행렬?

	int					m_nCurHP;               //@  현재 Health Point
	int					m_nMaxHP;               //@  최대 Health Point

	__int64				m_dwGState;             //@  현재 g 상태?
	__int64				m_dwGStateOld;          //@  이전 g 상태?


	__int64				m_n64MState;            //@  현재 m 상태?
	__int64				m_n64MState_EX;         //@  이전 m 상태?

	int					m_MoveGubun;	        //@  구번? 움직임 0:정지 1:이동
	BYTE				m_byRotateGubun;        //@  구번? 회전 0:회전 정지 ,1:회전 좌, 2:회전 우 
	float				m_fLastRotate;

	int					m_iDie;                 //@  죽음?


	float				m_Rotate;               //@  회전량?

	float				m_Pitch;                //@  
	int					m_ActionNo;             //@  행동 수?
	int					m_AcSubNo;              //@  
	float				m_fMotionNo;
	bool				m_bShieldRender;
	BYTE				m_bRest;
	BYTE				m_bRun;



	DWORD				m_dwWalk;
	double				m_animationMillisecondRemainder;
	BOOL				m_bOnGround;
	
	int					m_AttackAfterNo;        //@  공격후수?
	BYTE				m_bAttackSuccess;
	float				m_fEdgeZ;
	bool				m_bRender;

	DWORD				m_AttackID;             //@  공격id ?
	DWORD				m_DamageTime;           //@  데미지시간 ?
	bool				m_bAttack;

	KMacro::BoneInfo*	m_pKMacroBone;
	KMacro::CodeInfo*	m_pKMacroCode;

	D3DXMATRIXA16		m_effectBoneMatrix[EFFECTBONE_COUNT];
	bool				m_effectBoneMatrixUpdated;
	int					m_numPrtHandles;
	int					m_prtHandles[MAX_EFFECT_PARTICLES];

	int					m_iTraceNo;             //@  추적 수?
	int					m_iTraceCount;
	D3DXMATRIXA16		m_matWorld_Trace[5];

	CGameEffect *		m_pPreSkill;            //@  예비스킬?
	CBaseEffectEntity * m_pPrevEffect;

	XSound	*			m_PlaySound;            //@  음악재생
	BYTE				m_bSkillNo;
	KMacro::CSkill*		m_pMacroSkill;

	int					m_speedValue;           //@  이속
	int					m_nAddAttackSpeed;      //@  공속(Add는 뭐지?)
	
	int					m_hDustSprite;
	int					m_hPoisonSprite;
	int					m_hStunSprite;
	int					m_hSleepFx;
	int					m_hDefensePerFx;
	int					m_hMoveStopFx;
	DWORD				m_textColor;
	DWORD				m_dwNameColor;
	int					m_nWeaponItemIndex;
	int					m_nHelmetItemIndex;
	int					m_nBootsItemIndex;
	BOOL				m_bFishAniStart;
	BOOL				m_bShowName;
	int					m_nDontMove_Count;
	float				m_fWeaponDelay;
	BYTE				m_byWeaponType;
	int					m_nMagicStone;

    BOOL                m_bFxPlay;
	int					m_nSetItem;		// 셋 아이템 이펙트 숫자 
	int					m_hSetItemFx;
	int m_nHonorGrade;
	int m_nHonorOpt;

	//돌진(기술)
	BYTE				m_byDashkSkillCast;
	int					m_nDashSpeed;
	int					m_nDashSkillAttackDelayTime;
	BYTE				m_byDashSkill_Index;
	int					m_nDashSkill_TargetID;
	WORD				m_wDashSkill_CurHP;
	WORD				m_wDashSkill_CurHP_ADD;
	BYTE				m_byDashSkill_Success;
	//깃발 관련	// sea 2006-01-18 점령전 2차 패치 
	int					m_flagMarkIndex;
	int					m_flagInnerColorIndex;
	int					m_flagOuterColorIndex;
	D3DXVECTOR3			m_vLightDirection;
	D3DXVECTOR4			m_vLightColor;
	BOOL				m_bFlagDraw;	//- sea 2006-01-18 공성병기 NPC의 깃발 그리기 체크 ---------------------------------------------------------------------------------------

	//지역 선택(기술)
	BYTE				m_byRangeSkillIndex;
	BYTE				m_byRangeSkillCast;
	D3DXVECTOR3			m_vPosRangeSkill;

	int					m_blinkTimer;
	int					m_blinkTime;
	int					m_blendInTimer;
	int					m_blendInTime;
	int					m_blendOutTimer;
	int					m_blendOutTime;


	typedef std::map< DWORD, std::string > STL_MAP;




public:


    D3DXVECTOR3         GetCharacterDir();

	void				SetHelmetItemIndex(WORD ItemIndex); //@  멤버변수 헬멧의 인터페이스 함수
	void				SetBootsItemIndex(WORD ItemIndex);  
	void				SetWeaponItemIndex(WORD ItemIndex);
	WORD				GetWeaponItemIndex();
	void				SetTip(LPCTSTR pString, DWORD color, DWORD dwLife, BOOL bShowName = FALSE);
	void				SetTipEX(LPCTSTR pString, DWORD color);
	void				DeleteSetTip();
	void				DeleteSetTipEX();


	void				SetWeaponItemInfo(__int64 dwGSate);

	void				SetDefenscItemInfo(__int64 dwGSate);

	void				MoveEnd();
	void				ModelAttack(int targetID, WORD wCurHP, BYTE bSuccess, BYTE bGubun);
	BOOL				Chk_DashSkill(BYTE bySkill);
	BOOL				Chk_DashSkillRange(float flen, BYTE byType);
	BYTE				Chk_DashSkillCast();
	BOOL				Chk_DashSkillAttackDelay();
	void				End_DashSkill();    
	void				Start_DashSkill(int nID);
	void				Set_DashSkillCast(BYTE bySkill, int ntargetID, WORD wCurHP, WORD wCurHP_ADD, BYTE bySuccess);
	BOOL				Chk_RangeSkillCast();
		
	D3DXMATRIX *		GetEffectBoneMatrix(int index);
	D3DXVECTOR3 *		GetEffectBoneTranslation(int index);

	void				SetBlinkTimer(int milliseconds);
	void				SetBlendInTimer(int milliseconds);
	void				SetBlendOutTimer(int milliseconds);

	void				ClearEffectParticles();

	void				GStateModelChange(__int64 dwOldGState, __int64 dwNewGState);
    
    
    virtual void		OnChangeGState();

	BOOL				Chk_CollideBox();
	BOOL				Chk_CollidePoint();
	
    //#ifdef DEF_CANNON_TEST02_KENSHIN_2006_01_06 // 대포	
	BOOL				RotateCharacter(float fTime);
    //#endif

	BOOL				MoveCharacter(float fTime);

    //@ 상속받아 재 구현할 수 있는 함수들!!!
    virtual void		Destroy();

	virtual void		ModelPosition();
	virtual void		ModelPosition_Init();
	virtual void		OnAnimationOption(CKeyFrame *pKeyFrame);
	virtual void		PlayAniRepeat();

	virtual int			ActionType(int nAcNo, BYTE byRest=0) { ASSERT(0); return 0; }
	virtual void		ModelChange(int	mAcNo, int mAcSubNo=1, BYTE byType=0) { ASSERT(0); return; }
	virtual void		CharacterAnimation(int	mAcNo, int mAcSubNo) { ASSERT(0); return; }
#ifndef _SOCKET_TEST
	virtual void		ModelAttack(D3DXVECTOR3 & vPick) { ASSERT(0); return; }					
#endif
	virtual void		ModelSkill(BYTE bySkill, int targetID, BYTE gubun, WORD wCurHP, WORD wCurHP_ADD, BYTE bSuccess) { ASSERT(0); return; }
	virtual bool		SetMove(D3DXVECTOR3 & vPick) { ASSERT(0); return 0; }
	virtual bool		SetMove(D3DXVECTOR3 & vPick, char state) { ASSERT(0); return 0; }
	virtual void		RenderFlag(int flags);

	virtual void		CollidePoint();
	virtual	void		CollideRect();
	virtual void		CollideBox();

	virtual void		OnAnimationComplete() { ASSERT(0); return; }
	virtual void		ProcessTransform();
	virtual void		Render();
	virtual void		RenderShadow();
	virtual void		FrameMove(DWORD dwTime);
	virtual void		ProcessDirection(BYTE iDataNo);

	virtual void		OnCollectLight();
	virtual void		OnPreRender();



	XFont *				m_pFont;
	XFont *				m_pFontEX;
    int                 m_hFX[16];
    bool                IsFX(int handle_);
	DWORD				m_dwLife;

private:
	void				UpdateEffectBoneMatrix();
};

__inline CGameTarget::CGameTarget()
{

    m_bFxPlay = FALSE;
	m_CharaterID = 0;
	m_dwGID = 0;
	m_byKind = -1;
	m_pCharaterName = 0;
	m_nCurHP = 100;
	m_nMaxHP = 100;
	m_AttackID = 0;
	m_dwGState = 0;
	m_dwGStateOld = 0;
	m_n64MState = 0;
	m_n64MState_EX = 0;
	m_MoveGubun = 0;
//#ifdef DEF_CANNON_TEST02_KENSHIN_2006_01_06 // 대포
	m_byRotateGubun = 0;
	m_fLastRotate = 0.0f;
//#endif
	m_Rotate = 0;
	m_Pitch = 0;
	m_iDie = 0;

	m_ActionNo = -1;
	m_AttackAfterNo = 0;
	m_fMotionNo = -1;
	m_bRest = 0;
	m_AcSubNo = 0;
	m_pFont = NULL;
	m_pFontEX = NULL;
	m_bRun = 0;
	m_dwWalk = 0;
	m_animationMillisecondRemainder = 0.0;
	m_dwLife = 0;
	m_bAttackSuccess = 0;
	m_bRender = true;
	m_bShieldRender = true;
	m_DamageTime = 0;
	m_bAttack = 0;
	m_pKMacroBone = 0;
	m_pKMacroCode = 0;
	m_iTraceNo = -1;
	m_iTraceCount = 0;
	m_pPreSkill = 0;
	m_PlaySound = 0;
	m_bSkillNo = 0;
	m_pMacroSkill = 0;
	m_nWeaponItemIndex = 0;
	m_nHelmetItemIndex = 0;
	m_nBootsItemIndex = 0;
	m_bFishAniStart = 1;
	m_bShowName = 0;
	m_nDontMove_Count = 0;
	m_fWeaponDelay = 0.7f;
	m_byWeaponType = 0;
	m_nDashSpeed = 0;
	m_nDashSkillAttackDelayTime = -1;
	m_byDashkSkillCast = 0;
	m_flagInnerColorIndex = 0;
	m_flagOuterColorIndex = 0;
	m_flagMarkIndex = 0;
	m_byRangeSkillCast = 0;
	m_byRangeSkillIndex = 0;
	m_nMagicStone = 0;

	m_nSetItem = 0;		// 셋트 아이템 

	
	m_nHonorGrade = 0;
	m_nHonorOpt = 0;

	m_bFlagDraw = FALSE;	//- sea 2006-01-18 공성병기 NPC의 깃발 그리기 체크 ---------------------------------------------------------------------------------------

	m_pPrevEffect = NULL;
	D3DXMatrixIdentity(&m_matrix);
	memset(m_vServerPt, 0, sizeof(m_vServerPt) );
	memset(m_vPosi, 0, sizeof(m_vPosi));
	memset(m_vPosRangeSkill, 0, sizeof(m_vPosRangeSkill));
	m_vAttack = m_vMove = m_vPosi;
	m_textColor = RGB(255, 255, 255);
	m_dwNameColor = RGB(255, 255, 255);
	m_speedValue = 0;
	m_nAddAttackSpeed = 0;
	m_hDustSprite = -1;
	m_hPoisonSprite = -1;
	m_hStunSprite = -1;
	m_hSleepFx = -1;

	m_hDefensePerFx = -1;
	m_hMoveStopFx = -1;
	m_effectBoneMatrixUpdated = false;
	m_numPrtHandles = 0;
	sprintf(m_pCharaterGuildName, "");
	sprintf(m_pCharaterGuildClassName, "");
	m_blendInTimer = 0;
	m_blendInTime = 0;		
	m_blendOutTimer = 0;
	m_blendOutTime = 0;
	m_blinkTimer = 0;
	m_blinkTime = 0;
	m_nFrameNumber = 0;		
	m_bOnGround = FALSE;






    memset(m_hFX, 0, sizeof(m_hFX));
}

//////////////////////////////////////////////////////////////////////////////////////////////////

namespace CGame_Character {
	void Destroy(bool bTeleport = false);

    CGameTarget * FindCharacter(DWORD FindID);

	CGameTarget * FindCharacterName(const char* name);
	CGameTarget * FindCharacterName_Near(const char* name);
	CGameTarget * FindCharacter_Near();
	CGameTarget * FindFromPtr(CStaticModel* ptr);

    /**
    *  몬스터나 npc 의 index로 해당 타켓을 얻어온다.
    *  캐릭터(유저) 보다는 몬스터나 npc의 정보를 얻기 위해 사용된다.
     * \date 2008-04-17
     * \param type_ 정보를 얻을 종류 CK_PLAYER CK_NPC CK_MONSTER 사용
     * \param index_ 해당 종류의 인덱스
     * \return 해당 타켓
     */
    CGameTarget* FindGameTargetIndex(int type_, int index_);

	void ChangeCharacter_GuildName(char* szChkName, char* szChangeName);

    bool DeleteCharacter(DWORD  FindID);

	bool GroupFrameMove(float m_fElapsedTime, DWORD dwTime);
	HRESULT InvalidateDeviceObjects();

	void CalcCannonAngle(float fFirstLookDegree, D3DXVECTOR3* pvLeft, D3DXVECTOR3* pvRigth);
	BYTE    CalcDegreeAndLeftRight(float fFirstLookDegree, float fNowDegree, float fClikDegree, BOOL* bLeftAndRigetCheck);
	BOOL    CalcLeftRightUpdate(float fNowDegree, float fClikDegree, BOOL* bLeftAndRigetCheck);
	float	CalcRotateYaw(D3DXVECTOR3 & m_vP1, D3DXVECTOR3 & m_vP0);
	float	CalcRotatePitch(D3DXVECTOR3 & m_vP1, D3DXVECTOR3 & m_vP0);
	float	CalcRotateYawDir(WORD wDir);
	inline	float  CalcNormalizeAngle(float dx, float dz )
	{
		float angle;
		if (dz == 0 && dx == 0 )
			angle = 0; 
		else if (dz < 0 )
			angle = atanf(dx / dz) + D3DX_PI ;
		else if (dz == 0 )
		{
			if (dx > 0 ) angle = D3DX_PI / 2;
			else angle = -D3DX_PI / 2;
		}
		else
			angle = atanf(dx / dz);
		return angle;
	}
	inline	float  RadianLimit(float mValue)
	{
		if (mValue > D3DX_PI ) mValue -= D3DX_PI*2;
		else if (mValue < -D3DX_PI ) mValue += D3DX_PI*2;
		return mValue;
	}


    CGameTarget * CreateUser(PCHARDESC pDesc, D3DXVECTOR3 & vPos);
    CGameTarget * CreateMonster(PMONSTERDESC pDesc, D3DXVECTOR3 & vPos);
    CGameTarget * CreateNpc(int nPID, BYTE  nShape, WORD wIndex, D3DXVECTOR3 & vPos);


	extern	CGameUser * m_Master;
	extern  int m_nCannonID;
	extern	DWORD		m_DebugID;
	extern	bool	m_bAttackAuto;
	extern	FLOAT	m_fAttackTime;
	extern	bool	m_bFollow;
	extern  bool	m_bGetItemFailed;
	extern	BYTE	m_bSkillCast;
	extern	FLOAT	m_fSkillTime;
	extern  BOOL	m_bComboSkill;
	extern  BYTE	m_byComboLevel;
	extern  BYTE	m_byUseComboSkill;
	extern  BOOL	m_bReturnSkill_DontMove;
	extern  BOOL	m_bNextAttackTime_IsSkill;
	extern  int		m_nNextAttackTime_SkillNumber;
	extern	KMacro::CJobSystem* m_pJobSys;
	extern  BYTE	m_byRenderFlag;

	void	Send_Move(int nMove, bool bAttack=false);
	void	Send_Rest();
	void	Send_ComboSkill();
	void	Reset_PileSkill();
	void	Reset_RangeSkill();
	BOOL	Reset_ComboSkill(int nType=0);
	BOOL	Chk_SkillCast();
	BOOL	Send_Skill(BYTE bySkill, BYTE bGubun=0);
	BOOL	Send_Item(int fmax);
	BOOL	Chk_BuffSkill(BYTE bySkill);
	void	ActionDamage(DWORD	TargetID, CGameTarget* pThis);
	CGameDropItem * FindNearItem(int fmax);
	void    Debug_Target(int fmax);
	void	Debug_Rest(CGameTarget * pThis);
	void	Debug_Item(CGameTarget * pTarget);
	void	Set_RenderFlag(BYTE byFlag);
	BOOL	Chk_RenderFlag(CGameTarget* pTarget);
	void	Action_Animation(int nAni);		// sea 20051026 캐릭터 애니메이션     



	class TargetInfo
	{
	public:
		TargetInfo():m_pTarget(0)
		{};
		~TargetInfo()
		{
			SAFE_DELETE(m_pTarget);
		}
		CGameTarget * m_pTarget;
	};

	typedef std::map< int, TargetInfo> t_TargetInfoMap;
	extern t_TargetInfoMap m_TargetInfoMap;

	enum RENDERFLAG
	{
		RENDERFLAG_NONE=0, 
		RENDERFLAG_PLAYER=1, 
		RENDERFLAG_MONSTER=2, 
		RENDERFLAG_NPC=4, 
		RENDERFLAG_ALL=7, 
	};

}

#ifdef _DEBUG
extern BYTE Game_DebugAttack;
#define     _DEBUG_ATTACK_   0x8f
#endif

#endif // __GAME_CHARACTER_H