#ifndef __GAMEEFFECT_H__INCLUDED_
#define __GAMEEFFECT_H__INCLUDED_

#include "../Model.h"

class CGameEffect : public CModel {
public:
	CGameEffect();

	void				OnAnimationOption(CKeyFrame *pKeyFrame);
	virtual void		OnAnimationComplete();
	virtual void		ProcessTransform();

	BOOL				Add(const char *filename, DWORD targetId, BYTE bGubun);

	bool				m_bComplete;
	D3DXVECTOR3			m_vPosi;
	DWORD				m_TargetId;
	D3DXMATRIX *		m_pTargetMatrix;
	bool				m_bRender;
	bool				m_bCalcPos;
	D3DXVECTOR3			m_vCalcPosi;

	bool				m_bScale;
	D3DXMATRIX			m_matScale;

	CGameEffect *		m_pNext;	
};

__inline CGameEffect::CGameEffect()
{
	m_pNext = 0;
	m_bComplete = false;
	m_TargetId = 0;
	m_pTargetMatrix = 0;
	m_bRender = true;
	m_bCalcPos = false;
	m_bScale = false;
	m_vCalcPosi.x = m_vCalcPosi.y = m_vCalcPosi.z = 0;
}

class CGameEffectGroup {
public:
	CGameEffect *		m_pRoot;

	CGameEffectGroup()
	{
		m_pRoot = 0;
	}
	~CGameEffectGroup()
	{
		DestroyAll();
	}

	void				DestroyAll();
	void				DestroyEffect(CGameEffect * pModel);
	CGameEffect	*		AddTarget(const char *fname, DWORD TargetID, D3DXMATRIX * matWorld, BYTE bGubun=0, D3DXMATRIX * pTargetMatrix=0);
	void				GroupFrameMove(DWORD dwTime);
	void				GroupRender();
};

extern CGameEffectGroup pG_EffectGroup;

class CEffectStaticModel : public CStaticModel {
public:
	virtual void		Render();
};

class CEffectAniModel : public CModel {
public:
	CEffectAniModel() { m_animationComplelte = false; }

	bool				m_animationComplelte;

	void				FrameMove(DWORD frametime);
	virtual void		OnAnimationComplete();
	virtual void		Render();
};

//------------------------------------------------------------------------------------------------

// 오버레이 이미지 상징 상수
#define	SO_ENCHANT_SUCCESS		0           // 인첸 성공시
#define SO_ENCHANT_FAILED		1           // 인첸 실패시
#define PVP_WINNER				2           // pvp 승리시
#define PVP_LOSER				3 
#define PVP_DRAWN				4
#define PK_DETECTION_ONPK		5
#define LUCKY_A					6
#define LUCKY_B					7
#define LUCKY_C					8
#define LUCKY_D					9
#define ITEM_MIXING_SUCCESS		10
#define ITEM_MIXING_FAILED		11
#define	MONSTER_CREATE_EVENT	12

#define SPD_BLUE_01		13
#define SPD_BLUE_02		14
#define SPD_BLUE_03		15
#define SPD_BLUE_04		16
#define SPD_BLUE_05		17
#define SPD_BLUE_06		18
#define SPD_BLUE_07		19
#define SPD_BLUE_08		20
#define SPD_BLUE_09		21
#define SPD_BLUE_10		22
#define SPD_BLUE_11		23

#define SPD_RED_01		24 
#define SPD_RED_02		25 
#define SPD_RED_03		26 
#define SPD_RED_04		27 
#define SPD_RED_05		28 
#define SPD_RED_06		29 
#define SPD_RED_07		30 
#define SPD_RED_08		31 
#define SPD_RED_09		32 
#define SPD_RED_10		33 
#define SPD_RED_11		34 

#define SPD_BLACK_DRAWNMATCH			35
#define SPD_BLACK_TAEGUKTOPUNSEAL		36

#define SP_BLACK_DRAW				37
#define SP_BLACK_ENDDRAW			38

#define SP_BLUE_100					39
#define SP_BLUE_101					40
#define SP_BLUE_102					41
#define SP_BLUE_104					43
#define SP_BLUE_105					44

#define SP_RED_100					45
#define SP_RED_101					46
#define SP_RED_102					47
#define SP_RED_103					49
#define SP_RED_104					50

#define NUM_SCREEN_OVERLAYS         60

//오버레이 타입 상수
#define TYPE_ENCHANT			0
#define TYPE_PVP				1
#define TYPE_PK					2
#define TYPE_NONE				3

typedef struct screenOverlay_s 
{
	float		x;
	float		y;
	float		width;
	float		height;
	CTexture	*pTexture;
} screenOverlay_t;

//! 오버레이 정보를 담는 컨테이너 구조체
typedef struct
{
    screenOverlay_t	*	pCurOverlay;
    float				lifeTime;
    float				curLifeTime;
    DWORD				color;
    BYTE				byType;

} OVERLAY_CONTAINER;



class CGameScreenOverlay {
public:
	void				Init();
	void				Free();

	void				Set(int soverlay, float time, DWORD color, BYTE byType=0);
	void				FrameMove(float fElapsedTime);
	void				Render();

private:

	screenOverlay_t		m_overlays[NUM_SCREEN_OVERLAYS];

	screenOverlay_t	*	m_pCurOverlay;

	float				m_lifeTime;
	float				m_curLifeTime;
	DWORD				m_color;

	bool				m_bConfirmDevice;
	bool				m_bRestoreDevice;
	BYTE				m_byType;
};


extern CGameScreenOverlay g_screenOverlay;

#endif // __GAMEEFFECT_H__INCLUDED_
