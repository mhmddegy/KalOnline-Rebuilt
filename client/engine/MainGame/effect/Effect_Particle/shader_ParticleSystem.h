/******************************************************************************

  Copyright (C) 1999, 2000 NVIDIA Corporation
  This file is provided without support, instruction, or implied warranty of any
  kind.  NVIDIA makes no guarantee of its fitness for a particular purpose and is
  not liable under any circumstances for any damages or loss whatsoever arising
  from the use or inability to use this file or items derived from it.
        
        
******************************************************************************/

#ifndef __SHADER_PSYSTEM_H
#define __SHADER_PSYSTEM_H

//#include <sys/types.h>
#include <sys/timeb.h>

#include "Effect_Particle.h"
struct PARTICLE {
	bool					visible;
	bool					alive;
	float					speed;
	D3DXVECTOR4				color;
	float					random;
};

/**
 * 파티클 기본 클래스
 * 시스템이라기보단 하나의 개체가 맞을 것 같다.
 * 관리는 effect_particle 네임공간의 전역 함수및 변수가 담당한다.
 *
 * \date 2007-08-22
 * write oen
 */
class CShaderPSystem {
public:

	CShaderPSystem();
	~CShaderPSystem();

	HRESULT Initialize(D3DXMATRIX &matWorld, D3DXVECTOR3  &vWorld, float fHeight, FLOAT mTime, int mNumParticles, D3DXVECTOR4 &rndVariance, D3DXVECTOR3 &direction, D3DXVECTOR4 &mHalfGravity, float mSize, BYTE mGubun);
	void	Release();
	HRESULT	FrameMove(FLOAT m_fElapsedTime);

	HRESULT Render();
	void	WriteVertexShaderConstants() const;
	
	D3DXMATRIXA16			m_matWorld;
	FLOAT					m_delay_time;	// life time
	FLOAT					m_last_time;	// current time
	int						m_randomSeed;


	PARTICLE				*m_particles;
	int                     m_NumParticles;
	BYTE					m_bGubun;

	CShaderPSystem			*m_pNext;

//private:
	D3DXVECTOR4				m_rndVariance;
	D3DXVECTOR4				m_startPosition;
	D3DXVECTOR3				m_direction;
	D3DXVECTOR3				m_pointSize;

	LPDIRECT3DVERTEXBUFFER9	m_pLocalVB;
	HRESULT					CreateBuffer();

//protected:
	D3DXVECTOR3				m_dirPerp1;
	D3DXVECTOR3				m_dirPerp2;
	D3DXVECTOR4				m_halfGravity;
	//D3DXMATRIX				m_matMeshWorld;
	//ID3DXMesh			*	m_pD3DXMesh;
};

#endif