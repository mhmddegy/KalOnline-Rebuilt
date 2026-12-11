#include "StdAfx.h"
#include "Effect_Explosion.h"
#include "../Shader.h"
#include <time.h>
#include "Shader_Explosion.h"
#include "../../XSystem.h"
#include "../../GameData/GameUser.h"

#if	!defined( MODELVIEW)
#include "../../kgamesys.h"
#include "../../kgamesysex.h"
#endif

namespace CEffect_Explosion
{
	LPDIRECT3DDEVICE9			m_pD3DDev;

	HRESULT ConfirmDevice();
	HRESULT PreRenderState();
	HRESULT PostRenderState();

	bool	bDevice=false;
	bool	m_bSoftware=true;
	bool	m_bRestoreDevice=false;
	CShaderExplosion *	Root=0;
	//PARTICLES*			m_explosionsEmitter=0;
	CShaderExplosion 	m_ShaderExplosionA[EXPLOSION_MAX_COUNT];

	LPDIRECT3DVERTEXDECLARATION9 m_pVertexDecl=0;

	#define  EXPLOSION_SHADER_NO	2
	//LPDIRECT3DVERTEXSHADER9		m_VSH_ParticleShader_0=0;
	LPDIRECT3DVERTEXSHADER9		m_VSH_ParticleShader[EXPLOSION_SHADER_NO]={0,0};
	D3DXVECTOR3					m_vEdge=D3DXVECTOR3(10, 10, 10);
	HRESULT CreateShader();
}


HRESULT CEffect_Explosion::ConfirmDevice()
{

    // check vertex shading support
    if(XSystem::m_caps.VertexShaderVersion < (DWORD)D3DVS_VERSION(1, 1))
	{
		//m_strLastError = "Device does not support 1.1 vertex shaders!";
		//return E_FAIL;
		m_bSoftware = true;
	}
	else
		m_bSoftware = false;

/*
    // check simultaneous texture support
    if(XSystem::m_caps.MaxSimultaneousTextures < 2)
	{
		//m_strLastError = "Device does not support 4 simultaneous textures!";
		return E_FAIL;
	}

    // need mipmapping 
	if ((XSystem::m_caps.TextureCaps & D3DPTEXTURECAPS_MIPMAP) == 0)
	{
		//m_strLastError = "Device does not support mip-mapping!";
		return E_FAIL;
	}
*/
	bDevice = true;

	return S_OK;
}


//////////////////////////////////////////
HRESULT CEffect_Explosion::InitDeviceObjects(LPDIRECT3DDEVICE9 pDevice)
{
	ConfirmDevice();
	if (!bDevice) return S_OK;
	ASSERT( pDevice != NULL );
	// get the device
	m_pD3DDev = pDevice;
	m_pD3DDev->AddRef();			// Released on Free()
	
	return S_OK;
}

void	CEffect_Explosion::LoadExplosion()
{
	DeleteExplosion();
	HRESULT hr = S_OK;
	for ( int i=0; i<EXPLOSION_MAX_COUNT; ++i)
	{
		hr = m_ShaderExplosionA[i].LoadExplosion(i, CV_PARTICLE_CONSTANTS, false);
		ASSERT_IF_FAILED(hr);
	}
}

void	CEffect_Explosion::LoadExplosion(BYTE iEffectNo)
{
	HRESULT hr = S_OK;
	m_ShaderExplosionA[iEffectNo].Destroy();
	hr = m_ShaderExplosionA[iEffectNo].LoadExplosion(iEffectNo, CV_PARTICLE_CONSTANTS, false);
	ASSERT_IF_FAILED(hr);
}

void	CEffect_Explosion::DeleteExplosion()
{
	CShaderExplosion* pTemp;
	CShaderExplosion* pNext;

	pTemp = Root;

	while (pTemp)
	{
		pNext = pTemp->Next;
		delete pTemp;
		pTemp = pNext;
	}

	Root = NULL;

	for ( int i=0; i<EXPLOSION_MAX_COUNT; ++i)
		m_ShaderExplosionA[i].Destroy();
}

HRESULT CEffect_Explosion::RestoreDeviceObjects()
{
	if (!bDevice) return S_OK;

	CreateShader();
	m_bRestoreDevice = true;
	LoadExplosion();

	return S_OK;
}

HRESULT CEffect_Explosion::InvalidateDeviceObjects()
{
	if (!bDevice)
		return S_OK;
	m_bRestoreDevice = false;

	DeleteExplosion();

	SAFE_RELEASE(m_pVertexDecl);
	for ( int iNo =0; iNo < EXPLOSION_SHADER_NO; ++iNo)
		SAFE_RELEASE(m_VSH_ParticleShader[iNo]);

	return S_OK;
}

HRESULT CEffect_Explosion::DeleteDeviceObjects()
{
	if (!bDevice)
		return S_OK;

/////////
	SAFE_RELEASE( m_pD3DDev );
	m_pD3DDev = NULL;

	return S_OK;
}
HRESULT CEffect_Explosion::FinalCleanup()
{
	return S_OK;
}

HRESULT CEffect_Explosion::Render()
{
	if (!bDevice) return E_FAIL;
	if (!Root) return E_FAIL;
	if (!m_bRestoreDevice) return E_FAIL;
	if (!m_pVertexDecl) return E_FAIL;


	HRESULT hr;

	hr = m_pD3DDev->SetVertexDeclaration( m_pVertexDecl );
	//hr = m_pD3DDev->SetVertexShader(m_VSH_ParticleShader_0);

	if (FAILED(hr))
		return hr;

	PreRenderState();

	CShaderExplosion * pTemp;
	pTemp = Root;
	while (pTemp)
	{
		int iShaderNo = (int)CEffect_Explosion::m_ShaderExplosionA[pTemp->m_iEffectNo].m_curParentParms.baseShaderNo;

#if	!defined( MODELVIEW)
		bool bRender = false;

		if ( iShaderNo >= EXPLOSION_SHADER_NO || !m_VSH_ParticleShader[iShaderNo] )
			bRender = false;
		else if ( pTemp->m_iEffectNo == EXPLOSION_WETFOG )
			bRender = true;
		else
		{
			D3DXVECTOR3 vPosi(pTemp->m_Mat_World._41, pTemp->m_Mat_World._42, pTemp->m_Mat_World._43);
			int flag=0x3f;
			flag = XSystem::IsBoxIn(vPosi, CEffect_Explosion::m_vEdge, flag);
			if (flag >= 0)
			{
				if ( CGame_Character::m_Master )
				{
					float dx = fabs(CGame_Character::m_Master->m_vPosi.x - vPosi.x);
					float dz = fabs(CGame_Character::m_Master->m_vPosi.z - vPosi.z);
					float length;
					if ( KSetting::op.m_nEffect == 0 )
						length = 256;
					else if ( KSetting::op.m_nEffect == 1 )
						length = 128;
					else if ( KSetting::op.m_nEffect == 2 )
						length = 64;
					if( sqrtf( dx*dx + dz*dz ) < length )
						bRender = true;
				}
			}
		}
		if ( bRender )
#endif
		{
			m_pD3DDev->SetVertexShader(m_VSH_ParticleShader[iShaderNo]);
			if ( CEffect_Explosion::m_ShaderExplosionA[pTemp->m_iEffectNo].m_curParentParms.baseDestBlend == 1)
				m_pD3DDev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
			else
				m_pD3DDev->SetRenderState(D3DRS_DESTBLEND,  D3DBLEND_ONE);
			pTemp->SetVertexShaderGlobalConstants();
			pTemp->DrawParticleEmitter();
		}
		pTemp = pTemp->Next;
	}

//	m_pD3DDev->SetVertexDeclaration(0);
	m_pD3DDev->SetVertexShader(0);

	PostRenderState();

	return( S_OK );
}

HRESULT CEffect_Explosion::RenderWater()
{
	if (!bDevice) return E_FAIL;
	if (!Root) return E_FAIL;
	if (!m_bRestoreDevice) return E_FAIL;

	PreRenderState();

	m_pD3DDev->SetVertexDeclaration( m_pVertexDecl );
	m_pD3DDev->SetVertexShader(m_VSH_ParticleShader[0]);
	m_pD3DDev->SetRenderState(D3DRS_DESTBLEND,  D3DBLEND_ONE);
	CShaderExplosion * pTemp;
	pTemp = Root;
	while (pTemp)
	{
		if ( pTemp->m_iEffectNo == EXPLOSION_WETFOG )
		{
			pTemp->SetVertexShaderGlobalConstants();
			pTemp->DrawParticleEmitter();
		}
		pTemp = pTemp->Next;
	}
//	m_pD3DDev->SetVertexDeclaration(0);
	m_pD3DDev->SetVertexShader(0);
	PostRenderState();

	return( S_OK );
}

void CEffect_Explosion::FrameMove(FLOAT m_fElapsedTime)
{
	if (!bDevice) return;
	if (!Root) return;
	if (!m_bRestoreDevice) return;

	HRESULT hr;
	CShaderExplosion * pTemp,* pPrev,* pNext;
	pTemp = Root;
	pPrev = 0;
	while (pTemp)
	{
		pNext = pTemp->Next;
		hr = pTemp->FrameMove(m_fElapsedTime);
		if ( FAILED(hr) )
		{
			if (pPrev)
				pPrev->Next = pNext;
			else
				Root = pNext;
			delete pTemp;
		}
		else
			pPrev = pTemp;
		pTemp = pNext;
	}

	return;
}


///////////////////
HRESULT CEffect_Explosion::PreRenderState()
{
	// These could be redundant, but we may set states differently outside of code
	// anyway, it's only once per particle system render call
	// setup to use textures
//	m_pD3DDev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
//	m_pD3DDev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TFACTOR );
//  m_pD3DDev->SetRenderState(D3DRS_TEXTUREFACTOR, 0xffffffff);   

	m_pD3DDev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
	m_pD3DDev->SetTextureStageState(0, D3DTSS_COLOROP,   D3DTOP_MODULATE);
	m_pD3DDev->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
	m_pD3DDev->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
    m_pD3DDev->SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, 0);

	m_pD3DDev->SetRenderState(D3DRS_CULLMODE, D3DCULL_CCW);

	m_pD3DDev->SetTextureStageState(0, D3DTSS_ALPHAOP,   D3DTOP_MODULATE); 	//D3DTOP_MODULATE);
	m_pD3DDev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
	m_pD3DDev->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
	//m_pD3DDev->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTEXF_LINEAR );
    //m_pD3DDev->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTEXF_LINEAR );
	m_pD3DDev->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR		);
	m_pD3DDev->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR		);

	m_pD3DDev->SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
	m_pD3DDev->SetRenderState(D3DRS_LIGHTING,	     FALSE );
    m_pD3DDev->SetRenderState(D3DRS_ZWRITEENABLE, FALSE); 
	
	m_pD3DDev->SetRenderState( D3DRS_FOGENABLE,      FALSE );
    m_pD3DDev->SetRenderState( D3DRS_FOGTABLEMODE,   D3DFOG_NONE );
    m_pD3DDev->SetRenderState( D3DRS_FOGVERTEXMODE,  D3DFOG_NONE );
    m_pD3DDev->SetRenderState( D3DRS_RANGEFOGENABLE, FALSE );

	//m_pD3DDev->SetRenderState( D3DRS_ALPHAREF, 0x08);
	//m_pD3DDev->SetRenderState(D3DRS_ALPHATESTENABLE,  true);
	m_pD3DDev->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    m_pD3DDev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    // add alpha's straight to achieve a "burn-out" effect
    m_pD3DDev->SetRenderState(D3DRS_SRCBLEND,  D3DBLEND_SRCALPHA);
	//m_pD3DDev->SetRenderState(D3DRS_DESTBLEND,  D3DBLEND_INVSRCALPHA);
	m_pD3DDev->SetRenderState(D3DRS_DESTBLEND,  D3DBLEND_ONE);

	if (m_bSoftware)
		m_pD3DDev->SetSoftwareVertexProcessing(TRUE);
	m_pD3DDev->SetFVF(0);

	return S_OK;
}

HRESULT CEffect_Explosion::PostRenderState()
{
	if (m_bSoftware)
		m_pD3DDev->SetSoftwareVertexProcessing(FALSE);

	m_pD3DDev->SetRenderState(D3DRS_ALPHABLENDENABLE,FALSE );
	m_pD3DDev->SetRenderState(D3DRS_ALPHATESTENABLE,	FALSE );
	m_pD3DDev->SetRenderState(D3DRS_LIGHTING,		TRUE );
	m_pD3DDev->SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
	
//	m_pD3DDev->SetRenderState(D3DRS_FOGENABLE, false );
	m_pD3DDev->SetVertexShader(NULL);
//	m_pD3DDev->SetVertexDeclaration(NULL);
	return S_OK;
}

HRESULT CEffect_Explosion::CreateShader()
{
	HRESULT hr;

	D3DVERTEXELEMENT9 Decl[] = 
	{
		{ 0, 0,  D3DDECLTYPE_FLOAT4,  D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION,    0 },
		{ 0, 16, D3DDECLTYPE_FLOAT4,  D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION,    1 },
		{ 0, 32, D3DDECLTYPE_FLOAT4,  D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION,    2 },
		{ 0, 48, D3DDECLTYPE_FLOAT4,  D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION,    3 },
		D3DDECL_END()
	};

	if( FAILED( hr = m_pD3DDev->CreateVertexDeclaration( Decl, &m_pVertexDecl ) ) )
	{
		ASSERT_IF_FAILED(hr);
		return hr;
	}

	//hr = LoadAndCreateVertexShader("Effect_Explosion_0", &m_VSH_ParticleShader_0);
	char szFName[64];
	for ( int iNo =0; iNo < EXPLOSION_SHADER_NO; ++iNo)
	{
		sprintf(szFName, "Effect_Explosion_%d", iNo);
		hr = LoadAndCreateVertexShader(szFName, &m_VSH_ParticleShader[iNo]);
		ASSERT_IF_FAILED(hr);
	}
	return hr;
}


//void  CEffect_Explosion::AddExplosion(CGameUser * mUser)
CShaderExplosion * CEffect_Explosion::AddExplosion(BYTE iEffectNo, D3DXMATRIX & vMatrix, DWORD TargetID, D3DXMATRIX * pMatEnd, float delay)
{
	if (!m_pD3DDev) return 0;
	if (!m_bRestoreDevice) return 0;
	if (iEffectNo >= EXPLOSION_MAX_COUNT ) return 0;
	if (!m_ShaderExplosionA[iEffectNo].m_bLoadExplosion) return 0;

#if	!defined( MODELVIEW)
	if ( KSetting::op.m_nEffect > 1 )	return 0;
	else if ( KSetting::op.m_nEffect == 1 && iEffectNo == 1 )	return 0;

	if (iEffectNo==EXPLOSION_ATTACK) 
	{
		D3DXVECTOR3 vLen = CGame_Character::m_Master->m_vPosi - D3DXVECTOR3(vMatrix._41, vMatrix._42, vMatrix._43);
		if ( fabs(D3DXVec3Length(&vLen)) > 64 )  return 0;
	}
	{
		D3DXVECTOR3 vCenter(vMatrix._41, vMatrix._42, vMatrix._43);
		D3DXVECTOR3 vEdge(10, 10, 10);
		int flag=0x3f;
		flag = XSystem::IsBoxIn(vCenter, vEdge, vMatrix, flag);
		if (flag < 0)
			return 0;
	}
#endif

	CShaderExplosion * pTemp= new CShaderExplosion;
	if ( pTemp == NULL ) return 0;

	pTemp->m_Mat_World = pTemp->m_Mat_Start = vMatrix;
	pTemp->m_pMat_End = pMatEnd;
	pTemp->m_TargetID = TargetID;

	pTemp->m_iEffectNo = iEffectNo;

	PARTICLES *destEmitter;
	destEmitter = pTemp->CloneParticleEmitter(m_ShaderExplosionA[iEffectNo].m_explosionsEmitter);
	if (!destEmitter)
	{
		ASSERT(0);
		return 0;
	}

	//pTemp->ResetParticleEmitter(destEmitter);

	//destEmitter->m_StartTime.time = INVALID_TIME;
	destEmitter->m_StepTime.time = 0;
	destEmitter->m_StepTime.millitm = 0;
	_ftime(&destEmitter->m_StartTime);

	if ( delay )
		pTemp->m_delay_time = delay;
	else if ( m_ShaderExplosionA[iEffectNo].m_curchildCount == 1 )
		pTemp->m_delay_time = m_ShaderExplosionA[iEffectNo].m_curChildParms[0].life;
	else
		pTemp->m_delay_time = m_ShaderExplosionA[iEffectNo].m_curParentParms.life;

	pTemp->Next = Root;
	Root = pTemp;
	return pTemp;
}


CShaderExplosion * CEffect_Explosion::AddExplosionSub(BYTE iEffectNo, D3DXMATRIX & vMatrix, float delay, DWORD TargetID, D3DXMATRIX * pTargetMatrix, LPCSTR pExplosionColor)
{
	if (!m_pD3DDev) return 0;
	if (!m_bRestoreDevice) return 0;
	if (iEffectNo >= EXPLOSION_MAX_COUNT ) return 0;
	if (!m_ShaderExplosionA[iEffectNo].m_bLoadExplosion) return 0;
#if	!defined( MODELVIEW)
	if ( KSetting::op.m_nEffect > 1 )	return 0;
#endif

	{
		D3DXVECTOR3 vCenter(vMatrix._41, vMatrix._42, vMatrix._43);
		D3DXVECTOR3 vEdge(10, 10, 10);
		int flag=0x3f;
		flag = XSystem::IsBoxIn(vCenter, vEdge, vMatrix, flag);
		if (flag < 0)
			return 0;
	}


	CShaderExplosion * pTemp= new CShaderExplosion;
	if ( pTemp == NULL ) return 0;

	pTemp->m_Mat_World = vMatrix;
	pTemp->m_TargetID = TargetID;
	pTemp->m_pTargetMatrix = pTargetMatrix;
	pTemp->m_iEffectNo = iEffectNo;

	if ( pTemp->m_pTargetMatrix )
	{
		pTemp->m_vCalcPosi.x = vMatrix._41 - pTemp->m_pTargetMatrix->_41;
		pTemp->m_vCalcPosi.y = vMatrix._42 - pTemp->m_pTargetMatrix->_42;
		pTemp->m_vCalcPosi.z = vMatrix._43 - pTemp->m_pTargetMatrix->_43;
	}

	if ( delay )
		pTemp->m_delay_time = delay;
	else
		pTemp->m_delay_time = m_ShaderExplosionA[iEffectNo].m_curParentParms.life;

	PARTICLES *destEmitter;

	destEmitter = pTemp->CreateParticleEmitter((DWORD)(m_ShaderExplosionA[iEffectNo].m_curchildCount * m_ShaderExplosionA[iEffectNo].m_curParentParms.maxParticles), &m_ShaderExplosionA[iEffectNo].m_curParentParms);
	if ( destEmitter == NULL )
	{
		delete pTemp;
		return 0;
	}

	HRESULT hr;
	int iTot=0;

	XSystem::SetPath(0, "");
	for (DWORD i=0; i<CEffect_Explosion::m_ShaderExplosionA[iEffectNo].m_curchildCount; ++i)
	{
		if ( CEffect_Explosion::m_ShaderExplosionA[iEffectNo].m_curEnable[i] )
		{
			CTexture * pTexture = CTexture::Load(m_ShaderExplosionA[iEffectNo].m_curTextureName[i].c_str(),0);
			if ( pTexture )
			{
				if ( pExplosionColor && strlen(pExplosionColor) )
				{
					//int   iGubun = CToken::tokenint(szFind, 0) ;
					ASSERT(5==KEYPOINTS);
					DWORD dwColor[KEYPOINTS]={0,0,0,0,0};
					sscanf(pExplosionColor, "%x %x %x %x %x", &dwColor[0], &dwColor[1], &dwColor[2], &dwColor[3], &dwColor[4]);

					for (int k=0; k< KEYPOINTS; k++)
					{
						D3DXVECTOR4	* pRGBA = &m_ShaderExplosionA[iEffectNo].m_curLifeVars[i].RGBA[k];
						pRGBA->x = (float)((dwColor[k] & 0xff000000) >> 24) / 255.0f;
						pRGBA->y = (float)((dwColor[k] & 0xff0000) >> 16) / 255.0f;
						pRGBA->z = (float)((dwColor[k] & 0xff00) >> 8) / 255.0f;
						pRGBA->w = (float)((dwColor[k] & 0xff) >> 0) / 255.0f;
					}
				}
				hr = pTemp->CreateParticleInstance(destEmitter, &m_ShaderExplosionA[iEffectNo].m_curChildParms[i], &m_ShaderExplosionA[iEffectNo].m_curVars[i],
												&m_ShaderExplosionA[iEffectNo].m_curLifeVars[i], 0, pTexture,
												m_ShaderExplosionA[iEffectNo].m_curEnable[i]);
				SAFE_RELEASE(pTexture);
			}
			else
			{
				char Buff[256];
				sprintf(Buff, "Error loading texture from file(%s)\n", m_ShaderExplosionA[iEffectNo].m_curTextureName[i].c_str());
				DMessageBox(NULL, Buff, "Load Error", MB_OK);
				hr = -1;
			}

			if (hr != S_OK)
			{
				delete pTemp;
				return 0;
			}
			iTot++;
		}
	}
	if ( iTot == 0 )
	{
		delete pTemp;
		return 0;
	}

	destEmitter->m_StartTime.time = INVALID_TIME;
	destEmitter->m_StepTime.time = 0;
	destEmitter->m_StepTime.millitm = 0;

	pTemp->Next = Root;
	Root = pTemp;
	return pTemp;
}
/*
void CEffect_Explosion::AddExplosionAttack(D3DXMATRIX &matWorld)
{
	AddExplosion(EXPLOSION_ATTACK, &matWorld);
}
void CEffect_Explosion::AddExplosionWetFog(D3DXMATRIX &matWorld)
{
	AddExplosion(EXPLOSION_WETFOG, &matWorld);
}
*/