#ifndef __EFFECT_EXPLOSION_H
#define __EFFECT_EXPLOSION_H

//#include <sys/timeb.h>
//#include "../../XSystem.h"
//#include "../../Model.h"
//#include "../../GameData/GameUser.h"
//#include "../../GameData/GameUser.h"

#include "Shader_Explosion.h"

/////////////////////////////////////////////////////////
#define  EXPLOSION_MAX_COUNT	13
#define  EXPLOSION_ATTACK		1
#define  EXPLOSION_WETFOG		2
#define  EXPLOSION_BEHEAD		3
#define  EXPLOSION_FIRE			4

namespace CEffect_Explosion
{
	HRESULT InitDeviceObjects(LPDIRECT3DDEVICE9 pDevice);
	HRESULT RestoreDeviceObjects();
	HRESULT InvalidateDeviceObjects();
	HRESULT DeleteDeviceObjects();
	HRESULT FinalCleanup();
	HRESULT Render();
	HRESULT RenderWater();
	void	FrameMove(FLOAT m_fElapsedTime);
	CShaderExplosion *	AddExplosion(BYTE iEffectNo, D3DXMATRIX & vMatrix, DWORD TargetID, D3DXMATRIX * pMatEnd, float delay = 0);
	CShaderExplosion *	AddExplosionSub(BYTE iEffectNo, D3DXMATRIX & vMatrix, float delay = 0, DWORD TargetID=0, D3DXMATRIX * pTargetMatrix=0, LPCSTR pExplosionColor=0);
	//void	AddExplosionAttack(D3DXMATRIX &matWorld);
	//void	AddExplosionWetFog(D3DXMATRIX &matWorld);
	void	LoadExplosion();
	void	LoadExplosion(BYTE iEffectNo);
	void	DeleteExplosion();

	extern  bool	m_bSoftware;
	extern  LPDIRECT3DDEVICE9	m_pD3DDev;
	extern  CShaderExplosion 	m_ShaderExplosionA[EXPLOSION_MAX_COUNT];
	//extern  LPDIRECT3DVERTEXDECLARATION9 m_pVertexDecl;
	//extern  LPDIRECT3DVERTEXSHADER9		m_VSH_ParticleShader;
}

#endif					// __EFFECT_EXPLOSION_H