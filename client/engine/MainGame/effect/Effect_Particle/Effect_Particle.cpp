#include "StdAfx.h"
#include "Effect_Particle.h"
#include "Effect_Particle_System.h"
#include "shader_ParticleSystem.h"
#include "../Shader.h"
#include "../../XSystem.h"
#include "../../GameData/GameUser.h"
#if	!defined( MODELVIEW)
#include "../../kgamesys.h"
#include "../../kgamesysex.h"
#endif

#include "../../D3DFramework/d3dfont.h"

#define		PARTICLE_SIZE	(VB_SIZE/4/sizeof(PSystemVertex))
#define		LN2				0.693147181f	// Ln 2
#define		POW2DELTA		1.001040261f	// 2 ^ 0.0015

const float   lifeTime          =  8.0f;    // life time of a particle.  A particle becomes invisible at the end of its life time
float const kRandMax = static_cast<float>(RAND_MAX);
float const kIAOver2 = 16807.0f/2.0f;
const float			decay = -1;

namespace CEffect_Particle
{
	IDirect3DDevice9		*m_pD3DDev;

	IDirect3DVertexBuffer9	*m_pParticleVB = 0;
	CTexture				*m_pParticleTexture[2] = {0,0};
	
	float					m_fElapsedTime = 0.f;

	HRESULT					ConfirmDevice();
	
	void					InitParticles();
	void					Lock();
	void					Unlock();
	
	bool					m_bConfirmDevice = false;	
	bool					m_bRestoreDevice = false;
	bool					m_bSoftware = true;

	CShaderPSystem			*Root = NULL;
	CShaderPSystem			*pTail = NULL;
	IDirect3DVertexShader9	*m_VSH_ParticleShader = 0;
	IDirect3DVertexDeclaration9 *m_pVertexDecl = 0;
	DWORD		g_nStartVertex;
	PSystemVertex	*g_pVertex;
	PSystemVertex	*g_pBeginVertex;
	PSystemVertex	*g_pEndVertex;
}

HRESULT CEffect_Particle::ConfirmDevice()
{

    // check vertex shading support
    if(XSystem::m_caps.VertexShaderVersion < (DWORD)D3DVS_VERSION(1, 1))
	{
		//m_strLastError = "Device does not support 1.1 vertex shaders!";
		//return E_FAIL;
		m_bSoftware = true;
	}
	else
	{
		m_bSoftware = false;
	}
/*
    // check simultaneous texture support
    if(XSystem::m_caps.MaxSimultaneousTextures < 1)
	{
		//m_strLastError = "Device does not support 4 simultaneous textures!";
		return E_FAIL;
	}

    // only need very few, simple register combiners...
	if(XSystem::m_caps.MaxTextureBlendStages < 2)
	{
		//m_strLastError = "Device does not support 2 register combiners!";
		return E_FAIL;
	}

    // need mipmapping 
	if ((XSystem::m_caps.TextureCaps & D3DPTEXTURECAPS_MIPMAP) == 0)
	{
		//m_strLastError = "Device does not support mip-mapping!";
		return E_FAIL;
	}
    // and trilinear filtering between mipmaps
	if ((XSystem::m_caps.TextureFilterCaps & D3DPTFILTERCAPS_MIPFLINEAR) == 0)
	{
		//m_strLastError = "Device does not support trilinear mip-mapping!";
		return E_FAIL;
	}
    // point primitives?!
	if (XSystem::m_caps.MaxPointSize == 1.0f)
	{
		//m_strLastError = "Device does not support point-sprites!";
		return E_FAIL;
	}
*/

	m_bConfirmDevice = true;

	return S_OK;
}


//////////////////////////////////////////
HRESULT CEffect_Particle::InitDeviceObjects(LPDIRECT3DDEVICE9 pDevice)
{
	ConfirmDevice();
	// get the device
	m_pD3DDev = pDevice;
	m_pD3DDev->AddRef();			// Released on Free()

	return S_OK;
}
HRESULT CEffect_Particle::RestoreDeviceObjects()
{
	if (!m_bConfirmDevice) 
		return S_OK;

	InitParticles();

	m_bRestoreDevice = true;
	return S_OK;
}

HRESULT CEffect_Particle::InvalidateDeviceObjects()
{
	if ( !m_bConfirmDevice )
		return S_OK;

	m_bRestoreDevice = false;

	// LoadRulesAndOtherMaps
	SAFE_RELEASE(m_pParticleTexture[0]);
	SAFE_RELEASE(m_pParticleTexture[1]);

	//CreateShader();
	SAFE_RELEASE(m_pVertexDecl);
	SAFE_RELEASE(m_VSH_ParticleShader);

	//CreateBuffer()
	SAFE_RELEASE(m_pParticleVB);

	return S_OK;
}

HRESULT CEffect_Particle::DeleteDeviceObjects()
{
	if (!m_bConfirmDevice)
		return S_OK;

	CShaderPSystem * pTemp,* pNext;
	pTemp = Root;
	while (pTemp)
	{
		pNext = pTemp->m_pNext;
		delete pTemp;
		pTemp = pNext;
	}
	Root=0;

	SAFE_RELEASE(m_pD3DDev);

	return S_OK;
}
HRESULT CEffect_Particle::FinalCleanup()
{
	return S_OK;
}

HRESULT CEffect_Particle::Render()
{    
	if (!m_bConfirmDevice) return E_FAIL;	
	if (!m_bRestoreDevice) return E_FAIL;

	if (!Root) return E_FAIL;


	PreRenderState();

	CShaderPSystem *pTemp = Root;
	while (pTemp)
	{
		pTemp->Render();

		pTemp = pTemp->m_pNext;
	}

	PostRenderState();

	m_pD3DDev->SetVertexShader(NULL);


	return S_OK;
}

void CEffect_Particle::FrameMove(FLOAT fElapsedTime)
{
	if (!m_bConfirmDevice) return;	
	if (!m_bRestoreDevice) return;

	if (!Root) return;

	HRESULT hr;
	CShaderPSystem * pTemp,* pPrev,* pNext;
	pTemp = Root;
	pPrev = 0;
	while (pTemp)
	{
		pNext = pTemp->m_pNext;
		hr = pTemp->FrameMove(fElapsedTime);
		if ( FAILED(hr) )
		{
			if (pPrev)
				pPrev->m_pNext = pNext;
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

inline DWORD FtoDW( FLOAT f ) { return *((DWORD*)&f); }

///////////////////
void	CEffect_Particle::Lock()
{
	if (g_nStartVertex + PARTICLE_SIZE > VB_SIZE / sizeof(PSystemVertex)) {
		g_nStartVertex = 0;
	}
	m_pParticleVB->Lock(g_nStartVertex * sizeof(PSystemVertex), PARTICLE_SIZE * sizeof(PSystemVertex), 
		(void **) &g_pVertex, g_nStartVertex ? D3DLOCK_NOOVERWRITE : D3DLOCK_DISCARD);
	g_pBeginVertex = g_pVertex;
	g_pEndVertex = g_pVertex + PARTICLE_SIZE;
}

void	CEffect_Particle::Unlock()
{
	m_pParticleVB->Unlock();
	int nTri = g_pVertex - g_pBeginVertex;
	if (!nTri) 
		return;
	XSystem::m_pDevice->DrawPrimitive(D3DPT_POINTLIST, g_nStartVertex, nTri);
	g_nStartVertex += nTri;
}

HRESULT CEffect_Particle::PreRenderState()
{
    //m_pD3DDev->SetTexture(0, NULL);
	m_pD3DDev->SetTextureStageState(0, D3DTSS_COLOROP,   D3DTOP_SELECTARG1);
	m_pD3DDev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
	m_pD3DDev->SetTextureStageState(0, D3DTSS_ALPHAOP,   D3DTOP_MODULATE);
	m_pD3DDev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
	m_pD3DDev->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
    m_pD3DDev->SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, 0);

	m_pD3DDev->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR	);
	m_pD3DDev->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR	);

    m_pD3DDev->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
	m_pD3DDev->SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);

	m_pD3DDev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    
	m_pD3DDev->SetRenderState( D3DRS_ALPHAREF, 0x08);
	m_pD3DDev->SetRenderState(D3DRS_ALPHATESTENABLE,  true);
    m_pD3DDev->SetRenderState(D3DRS_ALPHABLENDENABLE, true);

    // add alpha's straight to achieve a "burn-out" effect
    m_pD3DDev->SetRenderState(D3DRS_SRCBLEND,  D3DBLEND_SRCALPHA);
    //m_pD3DDev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE); 
	//m_pD3DDev->SetRenderState(D3DRS_SRCBLEND,  D3DBLEND_SRCALPHA);
	m_pD3DDev->SetRenderState(D3DRS_DESTBLEND,  D3DBLEND_INVSRCALPHA);
	//m_pD3DDev->SetRenderState(D3DRS_ALPHAREF,  0x00000088);
	//m_pD3DDev->SetRenderState(D3DRS_ALPHAREF,  0x00000040);
	//m_pD3DDev->SetRenderState(D3DRS_ALPHAFUNC, D3DCMP_GREATER);

    m_pD3DDev->SetRenderState(D3DRS_ZWRITEENABLE, false);

    // we actually override point-size in the vertex shader
    float const kMinPointSize =  0.1f * 100 ;
    float kMaxPointSize = 25.0f * 100;
//    float const kPointSize    = 4.0f * 100; // 4.0f;

	kMaxPointSize = min( XSystem::m_caps.MaxPointSize, kMaxPointSize);

    m_pD3DDev->SetRenderState(D3DRS_POINTSIZE_MIN, *reinterpret_cast<DWORD const *>(&kMinPointSize) ); 
    m_pD3DDev->SetRenderState(D3DRS_POINTSIZE_MAX, *reinterpret_cast<DWORD const *>(&kMaxPointSize) );
//    m_pD3DDev->SetRenderState(D3DRS_POINTSIZE,     *reinterpret_cast<DWORD const *>(&kPointSize) );

    m_pD3DDev->SetRenderState(D3DRS_POINTSPRITEENABLE, true);
	m_pD3DDev->SetRenderState(D3DRS_POINTSCALEENABLE,  false);

	m_pD3DDev->SetRenderState(D3DRS_LIGHTING,		false );

	// going to set real fog color in Tick()
	//m_pD3DDev->SetRenderState( D3DRS_FOGCOLOR,  D3DCOLOR_RGBA(0, 0, 0, 0));
	//m_pD3DDev->SetRenderState( D3DRS_FOGENABLE,      TRUE );
	//m_pD3DDev->SetRenderState( D3DRS_FOGTABLEMODE,   D3DFOG_NONE );
	//m_pD3DDev->SetRenderState( D3DRS_FOGVERTEXMODE,  D3DFOG_NONE );
	//m_pD3DDev->SetRenderState( D3DRS_RANGEFOGENABLE, FALSE );
/*
    m_pD3DDev->SetRenderState( D3DRS_POINTSIZE,     FtoDW(0.8f) );
    m_pD3DDev->SetRenderState( D3DRS_POINTSIZE_MIN, FtoDW(0.00f) );
    m_pD3DDev->SetRenderState( D3DRS_POINTSCALE_A,  FtoDW(0.00f) );
    m_pD3DDev->SetRenderState( D3DRS_POINTSCALE_B,  FtoDW(0.00f) );
    m_pD3DDev->SetRenderState( D3DRS_POINTSCALE_C,  FtoDW(1.00f) );
*/
	//DWORD   const kSmokeColor = D3DCOLOR_RGBA(125, 105, 95, 0);
    //m_pD3DDev->SetRenderState(D3DRS_FOGENABLE, true );
    //m_pD3DDev->SetRenderState(D3DRS_FOGCOLOR,  kSmokeColor);

	if (m_bSoftware)
		m_pD3DDev->SetSoftwareVertexProcessing(TRUE);

/*
	{
		D3DMATERIAL9 mtrl;
		D3DUtil_InitMaterial( mtrl, 1.0f, 0.0f, 0.0f );
		m_pD3DDev->SetMaterial( &mtrl );
		m_pD3DDev->SetRenderState(D3DRS_LIGHTING,		TRUE );
	}
*/

	return S_OK;
}
HRESULT CEffect_Particle::PostRenderState()
{
	if (m_bSoftware)
		m_pD3DDev->SetSoftwareVertexProcessing(FALSE);

//	m_pD3DDev->SetVertexDeclaration(NULL);
	m_pD3DDev->SetVertexShader(NULL);
	m_pD3DDev->SetFVF(0);

	m_pD3DDev->SetRenderState(D3DRS_CULLMODE, D3DCULL_CCW);
	m_pD3DDev->SetRenderState(D3DRS_ALPHABLENDENABLE,FALSE);
	m_pD3DDev->SetRenderState(D3DRS_ALPHATESTENABLE,FALSE);
	m_pD3DDev->SetRenderState(D3DRS_ZWRITEENABLE,true);
//	m_pD3DDev->SetRenderState(D3DRS_FOGENABLE,false);	
	m_pD3DDev->SetRenderState(D3DRS_LIGHTING,TRUE);
	
	return S_OK;
}

void CEffect_Particle::InitParticles()
{
	DWORD			dwUsage;
	D3DPOOL			pool;
	HRESULT			hr;

	D3DVERTEXELEMENT9 Decl[] = 
	{
		{ 0, 0,  D3DDECLTYPE_FLOAT4,  D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
		{ 0, 16, D3DDECLTYPE_FLOAT4,  D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 1 },
		{ 0, 32, D3DDECLTYPE_FLOAT3,  D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 2 },
		D3DDECL_END()
	};

	hr = m_pD3DDev->CreateVertexDeclaration( Decl, &m_pVertexDecl );
	ASSERT(hr == D3D_OK);

	hr = LoadAndCreateVertexShader("Effect_Particle_System", &m_VSH_ParticleShader);

	// Load "rules" texture which determines how the neighbor accumulation 
	//  maps to new pixels
	// Also reload output color map 
	// Also reload initial conditions map

	char filename[MAX_PATH];
	//HRESULT hr;
	//hr = D3DXCreateTextureFromFileEx(m_pD3DDev, filename, D3DX_DEFAULT,	D3DX_DEFAULT,
	//	0,	0,	D3DFMT_UNKNOWN,	D3DPOOL_MANAGED, D3DX_FILTER_LINEAR, D3DX_FILTER_LINEAR,
	//	0,	NULL, NULL,	&m_pParticleTexture);
	//ASSERT_IF_FAILED(hr);
	XSystem::SetPath(0, "");
	for (int i=0; i<2; ++i)
	{
		sprintf(filename, "Data\\Effect\\Particle\\Effect_Particle_flare%d.dds", i);
		m_pParticleTexture[i] = CTexture::Load(filename, 0);
		ASSERT(m_pParticleTexture[i]);
	}
	
	if (m_bSoftware)
	{
		pool = D3DPOOL_SYSTEMMEM;
		dwUsage = D3DUSAGE_POINTS | D3DUSAGE_WRITEONLY | D3DUSAGE_SOFTWAREPROCESSING;
 	}
	else
	{
		pool = D3DPOOL_DEFAULT;
		dwUsage = D3DUSAGE_POINTS | D3DUSAGE_WRITEONLY; 
	}
	
	hr = m_pD3DDev->CreateVertexBuffer( kNumParticles * sizeof(PSystemVertex), dwUsage, 0, pool, &m_pParticleVB, 0);
	ASSERT_IF_FAILED(hr);
	if (m_pParticleVB)
	{
		PSystemVertex      *pBuff;
		hr = m_pParticleVB->Lock(0, kNumParticles * sizeof(PSystemVertex),(void**)&pBuff, 0);
		ASSERT_IF_FAILED(hr);

		D3DXVECTOR4 timeSeeds;
		D3DXVECTOR4 physics;
		D3DXVECTOR3 color;

		float const     kRandMax  = static_cast<float>(RAND_MAX);
		float const     kIAOver2  = 16807.0f/2.0f;

		// all following times are in seconds
		float   creationTime      =  0.0f;    // used to figure out how far along a particle is in its lifetime
		float   lifeTime          =  8.0f;    // life time of a particle.  A particle becomes invisible at the end of its life time
		float   periodicityOffset =  0.3f;    // a particle is reborn (reused) every (lifeTime+periodicityOffset)
		float   decay             = -1.0f;    // 2^decay = Eps, w/ Eps < 1, but close to 1, ie, -1 < decay < 0;
		float   velocity          =  3.0f;    // initial velocity of particle (direction vector multiplier)
		float   random;


		struct _timeb   currentTime;
		_ftime(&currentTime);
		srand( (unsigned)currentTime.time );


		D3DXVECTOR3 color_start(0.2117647f, 0.0156862745f, 0.0f) ;
		D3DXVECTOR3 color_change(0.20392f, 0.007843f, 0.0f) ;

		float fAddlife = 0;

		// generate and copy particle values
		for (int ik = 0; ik<kNumParticles; ++ik)
		{
			timeSeeds.x   = creationTime;
			creationTime += 1.0f*lifeTime/static_cast<float>(kNumParticles);
			
			random = lifeTime + 2.0f * static_cast<float>(rand())/kRandMax;
			timeSeeds.y = 1.0f/random;
			timeSeeds.z = random + periodicityOffset * static_cast<float>(rand())/kRandMax;
			timeSeeds.w = 1.0f/(timeSeeds.z);
	    
			physics.x   = decay;              // could be a random variation 
			physics.y   = 1.0f/(physics.x*logf(2.0f));			
			physics.z   = velocity + 2.0f * static_cast<float>(rand())/kRandMax;
			physics.w   = kIAOver2 * static_cast<float>(rand())/kRandMax;   // per vertex random-seed (to be added to constant seed)

			random = static_cast<float>(rand()) / kRandMax;
			color.x = color_start.x + color_change.x * random;
			color.y = color_start.y + color_change.y * random;
			color.z = color_start.z + color_change.z * random;

			pBuff->timeSeeds = timeSeeds;
			pBuff->physics   = physics;
			pBuff->color     = color;
			++pBuff;
		}
		m_pParticleVB->Unlock();
    }
}
/*
particleEntity_t *CEffect_Particle::AddParticleEntity(particleType_t type,D3DXMATRIX &matWorld,float boundY)
{
	particleEntity_t	*ent;
	PARTICLE			*particle;
	int					i;

	if (!m_pD3DDev)
		return NULL;

	if (!m_bRestoreDevice)
		return NULL;

#ifndef	MODELVIEW
	if (KSetting::op.m_nEffect > 1)
		return NULL;
#endif

	if (m_numParticleEntities == MAX_PARTICLE_ENTITIES)
		return NULL;

	ent = new particleEntity_t;
	ent->particlePuff = m_particlePuffs[type];
	ent->numParticles = m_particlePuffs[type]->maxParticles;
	if (ent->numParticles <= 0)
		return NULL;

	ent->numVisibleParticles = 0;

	ent->worldMatrix = matWorld;
	ent->boundY = boundY;
	ent->spawnTime = ent->particlePuff->spawnDelay; // no delay for the first time
	ent->particles = new PARTICLE[m_particlePuffs[type]->maxParticles];	

	for (i=0; i < ent->numParticles; i++)
	{
		particle = &ent->particles[i];

		memset(particle,0,sizeof(*particle));

		particle->alive = false;
		particle->generated = false;
		particle->position = D3DXVECTOR3(0,0,0);
		particle->time = 0.f;
	}

	ent->prev = m_particleEntity.prev;
	ent->next = m_particleEntity.next;

	m_particleEntity.prev->next = m_particleEntity.next;
	if (m_particleEntity.next)
		m_particleEntity.next->prev = ent;
	m_particleEntity.next = ent;

	m_numParticleEntities++;

	return ent;
}

void CEffect_Particle::RemoveParticleEntity(particleEntity_t *ent)
{
	if (!m_pD3DDev)
		return;

	if (!m_bRestoreDevice)
		return;

#ifndef MODELVIEW
	if (KSetting::op.m_nEffect > 1)
		return;
#endif
	
	if (!ent)
		return;

	if (ent->next)
		ent->next->prev = ent->prev;
	ent->prev->next = ent->next;

	delete [] ent->particles;
	delete ent;

	m_numParticleEntities--;
}
*/
void CEffect_Particle::AddParticle(D3DXVECTOR3 &vWorld,D3DXVECTOR4 &rndVariance,D3DXVECTOR3 &direction,D3DXVECTOR4 &mHalfGravity,float fHeight, float mTime,int mNumParticles,float mSize,BYTE mGubun)
{
	if (!m_pD3DDev)
		return;

	if (!m_bRestoreDevice)
		return;

	if ( mNumParticles > kNumParticles )
		mNumParticles = kNumParticles;
	else if ( mNumParticles < 4 || mSize < 2 || !CGame_Character::m_Master)
		return ;
	if ( !m_pParticleTexture[mGubun] )
		return;
#if	!defined( MODELVIEW)
	if ( KSetting::op.m_nEffect > 1 )
		return;

	{
		float dx = fabs(CGame_Character::m_Master->m_vPosi.x - vWorld.x);
		float dz = fabs(CGame_Character::m_Master->m_vPosi.z - vWorld.z);
		if( sqrtf( dx*dx + dz*dz ) > 64 )	
			return;
	}
#endif

	float mWh = vWorld.y-fHeight+mSize/20;
	D3DXMATRIX	matWorld;
	D3DXMatrixTranslation(&matWorld, vWorld.x, mWh, vWorld.z);

	{
		D3DXVECTOR3 vEdge(10, fHeight, 10);
		int flag=0x3f;
		flag = XSystem::IsBoxIn(vWorld, vEdge, matWorld, flag);
		if (flag < 0)
			return;

	}
#if	!defined( MODELVIEW)
	if ( KSetting::op.m_nEffect == 1 )
		mNumParticles /= 2;
#endif


	CShaderPSystem * pTemp= new CShaderPSystem;
	if ( pTemp == NULL ) return;

	//FLOAT			mTime = 3.0f;
	//int				mNumParticles = 500; //kStartParticles;

	//D3DXVECTOR4     rndVariance(0.2f, 1.0f, 0.2f, 4.0f);
	//D3DXVECTOR4		startPosition(vWorld.x, vWorld.y+fHeight, vWorld.z, 1.0f);
	//D3DXVECTOR3     direction(0.0f, 1.0f, 0.0f);

	//D3DXVECTOR4 mHalfGravity = D3DXVECTOR4(0.0f, -0.9f, 0.0f, 0.0f);

	//float mSize = 8.0f;

	//D3DXMATRIX mScale;
	//D3DXMatrixScaling(&mScale, 20.0f, 20.0f, 20.0f);
	//D3DXMatrixMultiply(&matWorld, &matWorld, &mScale);

	if (mNumParticles > PARTICLE_SIZE)
		mNumParticles = PARTICLE_SIZE;

	HRESULT hr = pTemp->Initialize(matWorld, vWorld, fHeight, mTime, mNumParticles, rndVariance, direction, mHalfGravity, mSize, mGubun);
	if ( FAILED(hr) )
	{
		delete pTemp;
		return;
	}
/*
	if (!Root)
		Root = pTemp;
	else
		pTail->m_pNext = pTemp;

	pTemp->m_pNext = NULL;
	pTail = pTemp;*/

	pTemp->m_pNext = Root;
	Root = pTemp;
}

/*
void  CEffect_Particle::AddSpark(D3DXVECTOR3  &vWorld, D3DXVECTOR4 &rndVariance, D3DXVECTOR3  &direction, D3DXVECTOR4 &mHalfGravity, float fHeight, float mTime, int	mNumParticles, float mSize, BYTE mGubun)
{
	if (!m_pD3DDev) return;
	if (!m_bRestoreDevice) return;
	if ( mNumParticles > kNumParticles )
		mNumParticles = kNumParticles;
	else if ( mNumParticles < 4 )
		return ;
	if ( !m_pParticleTexture[mGubun] )
		return;
	CShaderPSystem * pTemp= new CShaderPSystem;
	if ( pTemp == NULL ) return;

	//FLOAT			mTime = 4.0f;

	//D3DXMATRIX mRote;
	//D3DXMatrixScaling(&mScale, 20.0f, 20.0f, 20.0f);
	//D3DXMatrixMultiply(&matWorld, &matWorld, &mScale);

	float mWh = vWorld.y-fHeight+mSize/20;
	D3DXMATRIX	matWorld;
	D3DXMatrixTranslation(&matWorld, vWorld.x, mWh, vWorld.z);

	HRESULT hr = pTemp->Initialize(matWorld, vWorld, fHeight, mTime, mNumParticles, rndVariance, direction, mHalfGravity, mSize, mGubun);
	if ( FAILED(hr) )
	{
		delete pTemp;
		return;
	}
	pTemp->Next = Root;
	Root = pTemp;
}
*/