#ifndef __GAMEMONSTER_H__INCLUDED_
#define __GAMEMONSTER_H__INCLUDED_

#include "../XMacro.h"
#include "GameCharacter.h"

/**
 * 몬스터 클래스
 *
 * \date 2007-08-14
 * write 
 */
class CGameMonster : public CGameTarget {
public:
	CGameMonster();


	int				m_MotionNo[2];

	void			OnChangedBone();
	void			OnChangedPart();

	virtual void	ModelChange(int	mAcNo, int mAcSubNo=1, BYTE byType=0);
	
	/**
	 *	몬스터를 이동 시킨다.
	 * \param vPick 이동할 위치
	 * \param state 0 : 걷기 1 : 뛰기
	 * \return 성공 유무
	 */
	bool			SetMove(D3DXVECTOR3 & vPick, char state);
#ifndef _SOCKET_TEST
	void			ModelAttack(D3DXVECTOR3 & vPick);
#endif
	void			OnAnimationComplete();
	virtual void	RenderFlag(int flag);
	virtual void	RenderFlagShadow(int flag);
	
	int				GetRandAttack();



	void			ModelSkill(BYTE bySkill, int targetID, BYTE gubun, WORD wCurHP, WORD wCurHP_ADD, BYTE bSuccess);


	virtual int		ActionType(int nAcNo, BYTE byRest=0);

	virtual void	CollidePoint();

	virtual void	FrameMove(DWORD dwTime);

	virtual void	ProcessDirection(BYTE iDataNo);

	virtual void	OnChangeGState();




	bool			m_Gubun_bBeheaded;
	int				m_nCodeNo;
	BYTE			m_byRace;
	BOOL			m_bAdventMotion;	
	int				m_hSprite;
	
private:
	DWORD			m_subTargets[64];
	int				m_numSubTargets;

};

__inline CGameMonster::CGameMonster()
{
	m_MotionNo[0] = m_MotionNo[1] = 0;
	m_Gubun_bBeheaded = false;
	m_iDie = 0;
	m_byRace = 0;
	m_bAdventMotion = FALSE;
	m_numSubTargets = 0;
	m_hSprite = -1;
}

#endif // __GAMEMONSTER_H__INCLUDED_
