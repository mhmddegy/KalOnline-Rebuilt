#ifndef __EFFECT_PARTICLE_H
#define __EFFECT_PARTICLE_H

//#include <sys/timeb.h>
#include "../../XSystem.h"

//#ifdef	_DEBUG
//#endif

//
// CEffect_Particle 이란
// 파티클시스템을 관리하는 공간!!!
// 이펙트파티클시스템 이라는 클래스를 관리하기 위한 공간!!!
// 여러가지 관리 함수들이 존재!!!
// d3d와 연결되어 다이렉트로 관리된다. (즉 d3d에서 초기화 렌더 삭제 시킨다)
//

namespace CEffect_Particle
{
	HRESULT					InitDeviceObjects(LPDIRECT3DDEVICE9 pDevice);
	HRESULT					RestoreDeviceObjects();
	HRESULT					InvalidateDeviceObjects();
	HRESULT					DeleteDeviceObjects();
	HRESULT					FinalCleanup();
	HRESULT					PreRenderState();
	HRESULT					PostRenderState();
	HRESULT					Render();

	void					FrameMove(FLOAT m_fElapsedTime);

	void					AddParticle(D3DXVECTOR3  &vWorld, 
                                        D3DXVECTOR4 &rndVariance, 
                                        D3DXVECTOR3  &direction,
		                                D3DXVECTOR4 &mHalfGravity, 
                                        float fHeight, 
                                        float mTime, 
                                        int mNumParticles, 
                                        float mSize, 
                                        BYTE mGubun);    

	
	extern bool							m_bSoftware;
	extern LPDIRECT3DDEVICE9			m_pD3DDev;

	extern CTexture *					m_pParticleTexture[2];
	extern LPDIRECT3DVERTEXBUFFER9		m_pParticleVB;

	extern LPDIRECT3DVERTEXDECLARATION9 m_pVertexDecl;
	extern LPDIRECT3DVERTEXSHADER9		m_VSH_ParticleShader;

	enum {
        kStartParticles =  1000,
        kNumParticles   = 10000,
        kNumRndVectors  =    40,
    };

	typedef struct tagPSystemVertex {
		D3DXVECTOR4 timeSeeds;
		D3DXVECTOR4 physics;
		D3DXVECTOR3 color;
	} PSystemVertex;
}

#endif					// __EFFECT_PARTICLE_H