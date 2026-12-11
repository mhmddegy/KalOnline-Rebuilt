#pragma once

#include "XEngine.h"
#include "MapHeader.h"

#define GLOBAL_AMBIENT	0.2f

class LObject: public XNode
{
public:
	LPCSTR	m_szName;
	D3DLIGHTTYPE	m_nType;
	LIGHT_DECAY_TYPE	m_nDecayType;
	D3DXVECTOR4	m_vColor;
	float	m_fDecayRadius;
	float	m_fAttenStart;
	D3DXVECTOR3 m_vDirection;
	float	m_fTheta;
	float	m_fPhi;

	LObject();
	virtual void CollectLight();
};

namespace LEngine
{
	extern D3DXVECTOR4 m_vColor;
	extern D3DXVECTOR3 m_vDirection;

	void	Init();
	void	InsertObject(LObject *obj);
	void	RemoveObject(LObject *obj);
	void	CollectLight(const D3DXVECTOR3 &vPosition);
	void	SetLight(const D3DXVECTOR4 &vColor, const D3DXVECTOR3 &vDirection);
}
