#ifndef __GAMEOBJECT_H__INCLUDED_
#define __GAMEOBJECT_H__INCLUDED_

#   define		GO_JOB			3

#define		GO_SPECIES		4
#define		GO_PART			6
#define		GO_MOTION_COUNT 9
#define		GO_ATTACK		8
#define		GO_SKILL		7
#define		GO_ANIMATION	10

#include "../XSystem.h"
#include "GameNpc.h"
#include "../xmodel.h"

namespace GameObject {
	void					InitDevice();
	void					DeleteDevice();
	void					RestoreDevice();
	void					InvalidateDevice();

	void					LoadFile(LPCSTR szPath);
	void					SaveFile(LPCSTR szPath);

	extern std::string		m_strViewFile;
	extern std::string		m_strBone;
	extern std::string		m_strClothes[10];
	extern std::string		m_strMotion;
	extern std::string		m_strWeapon;
	extern std::string		m_strShield;
	extern std::string		m_strFlag;
	extern int				m_iBone_Gubun[3];

	extern	char			m_GO_sJob[GO_JOB+1];
	extern	char			m_GO_sSpecies[GO_SPECIES+1];
	extern	char			m_GO_sClothes_Gubun[GO_PART+1];
	extern 	int				m_iBoneCount[GO_JOB];
	extern	LPD3DXEFFECT	m_pEffectMotionBlur;
	extern	CTexture *		m_pTraceTexture[5];	
}

class CGameObjectT
    :   public CGameNpc, public XBaseModel
{
public:

    D3DXVECTOR3			m_vLightDirection;
    D3DXVECTOR4			m_vLightColor;

    ~CGameObjectT();
    virtual void    FreeModel();

    virtual void	OnEnter();
    virtual void	OnLeave();
    virtual void	OnWait();

    /**
     * 그림자를 그리지 않는다.
     * \param flag ?
     */
    //virtual void	RenderFlagShadow(int flag) {}
    //virtual void	RenderFlagDecal(int flag) {}
    
    /**
    *  화면에 클릭 이동시 나타나는 데칼을 그려준다!!!
    * \param nFlags ?
    */
    virtual void	DrawDecal(int nFlags);

    void	        OnLoadModel();

protected:
private:
};

#endif // __GAMEOBJECT_H__INCLUDED_
