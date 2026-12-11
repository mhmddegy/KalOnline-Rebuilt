#ifndef __GAMENPC_H__INCLUDED_
#define __GAMENPC_H__INCLUDED_

#include "../XMacro.h"
#include "GameCharacter.h"
#include <vector>

class CGameNpc : public CGameTarget {
public:
	CGameNpc();
	~CGameNpc();

	void			OnChangedBone();
	void			OnChangedPart();

	virtual void	ModelChange(int	mAcNo, int mAcSubNo = 1, BYTE byType = 0);
	
	bool			SetMove(D3DXVECTOR3 &vPick, char state);
#ifndef _SOCKET_TEST
	void			ModelAttack(D3DXVECTOR3 &vPick);
#endif
	void			OnAnimationComplete();
	virtual void	OnChangeGState();

	virtual void	RenderFlag(int flag);
	virtual void	RenderFlagShadow(int flag);

    /**
     *  화면에 클릭 이동시 나타나는 데칼을 그려준다!!!
     * \param nFlags ?
     */
    virtual void	DrawDecal(int nFlags);

	int				GetRandAttack();


	virtual void	Render();	// sea 2006-01-18 점령전 2차 패치 
	virtual int		ActionType(int nAcNo, BYTE byRest = 0);

	int				m_nShape;
	int				m_MotionNo[2];
	bool			m_Gubun_bBeheaded;

	//깃발 관련	// sea 2006-01-18 점령전 2차 패치 (Render 함수에서 쓰임 깃발의 부 색깔 모양 결정 )
	CTexture *		m_pFlagMarkTexture;	
	D3DXCOLOR		m_flagInnerColor;	
	D3DXCOLOR		m_flagOuterColor;


    CModel *		m_modelEx;
private:
	int				m_hSprite;
	int				m_hFx;

};

__inline CGameNpc::CGameNpc()
{
	m_pFlagMarkTexture = NULL;
	m_MotionNo[0] = m_MotionNo[1] = 0;
	m_Gubun_bBeheaded = false;
	//m_iDie = 0;
	m_hSprite = -1;
	m_hFx = -1;

}

#endif // __GAMENPC_H__INCLUDED_
