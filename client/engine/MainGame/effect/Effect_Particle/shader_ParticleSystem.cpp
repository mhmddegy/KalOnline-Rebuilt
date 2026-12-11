/******************************************************************************

  Copyright (C) 1999, 2000 NVIDIA Corporation
  This file is provided without support, instruction, or implied warranty of any
  kind.  NVIDIA makes no guarantee of its fitness for a particular purpose and is
  not liable under any circumstances for any damages or loss whatsoever arising
  from the use or inability to use this file or items derived from it.
        
        
******************************************************************************/
#include "StdAfx.h"
#include "../../KGameSys.h"
#include "../../kgamesysex.h"
#include "shader_ParticleSystem.h"
#include "Effect_Particle_System.h"
#include "Effect_Particle.h"
#include "../../XSystem.h"

const float   lifeTime          =  8.0f;    // life time of a particle.  A particle becomes invisible at the end of its life time
const float   periodicityOffset =  0.3f;    // a particle is reborn (reused) every (lifeTime+periodicityOffset)
const float   velocity          =  3.0f;    // initial velocity of particle (direction vector multiplier)

CShaderPSystem::CShaderPSystem()
{
	m_pNext = 0;
	m_NumParticles = CEffect_Particle::kStartParticles;
	D3DXMatrixIdentity(&m_matWorld);
	m_last_time = 0;
	m_delay_time = 0;
	m_pLocalVB = 0;
	m_bGubun = 0;

	//D3DXMatrixIdentity(&m_matMeshWorld);
	//m_pD3DXMesh=0;
}

CShaderPSystem::~CShaderPSystem()
{
	SAFE_RELEASE(m_pLocalVB);
	Release();
}

HRESULT CShaderPSystem::Initialize(D3DXMATRIX &matWorld, D3DXVECTOR3  &vWorld, float fHeight, FLOAT mTime, int mNumParticles, D3DXVECTOR4 &rndVariance, D3DXVECTOR3 &direction, D3DXVECTOR4 &mHalfGravity, float mSize, BYTE mGubun )
{
	_timeb	time;
	int i;
	
	float const kRandMax = static_cast<float>(RAND_MAX);
	float const kIAOver2 = 16807.0f/2.0f;


	_ftime(&time);
	m_randomSeed = (time.time + time.millitm) * 119;
	srand(m_randomSeed);


	m_last_time = 0;
	m_startPosition = D3DXVECTOR4(0.0f, fHeight, 0.0f, 1.0f);
	m_matWorld = matWorld;

	m_delay_time = mTime;

	m_particles = new PARTICLE[mNumParticles];
	m_NumParticles = mNumParticles;

	D3DXVECTOR3 color_start(0.2117647f, 0.0156862745f, 0.0f);
	D3DXVECTOR3 color_change(0.20392f, 0.007843f, 0.0f);


	m_bGubun = mGubun;

	//CreateBuffer();

	m_rndVariance = rndVariance;

	m_direction	= direction;
    D3DXVec3Normalize(&m_direction, &m_direction);

	m_dirPerp1 = D3DXVECTOR3(0.0f, 0.0f, 1.0f);
	D3DXVec3Cross(    &m_dirPerp1, &m_dirPerp1, &m_direction);
	D3DXVec3Normalize(&m_dirPerp1, &m_dirPerp1);

	D3DXVec3Cross(    &m_dirPerp2, &m_dirPerp1, &m_direction);
	D3DXVec3Normalize(&m_dirPerp2, &m_dirPerp2);

	m_halfGravity = mHalfGravity;

	float mpointSize = 1.0f / mSize;
	m_pointSize = D3DXVECTOR3(mpointSize, 1.0f, 1.0f);

	PARTICLE *particle = m_particles;
	for (i=0; i < mNumParticles; i++, particle++)
	{
		float random = static_cast<float>(rand()) / kRandMax;
		
		particle->color.x = color_start.x + color_change.x * random;
		particle->color.y = color_start.y + color_change.y * random;
		particle->color.z = color_start.z + color_change.z * random;
		particle->color.w = 1.f;

		if (g_bOverBright)
			D3DXVec4Scale(&particle->color,&particle->color,0.5f);

	}
	
	//HRESULT hr;
    //if( FAILED( hr = D3DXCreateSphere( CEffect_Particle::m_pD3DDev, mSize/32, 10, 10, &m_pD3DXMesh, NULL ) ) )
    //    return DXTRACE_ERR( "D3DXCreateSphere", hr );
	//D3DXMatrixTranslation(&m_matMeshWorld, vWorld.x, mWh+fHeight, vWorld.z);

	return S_OK;
}

void	CShaderPSystem::Release()
{
	delete [] m_particles;
	//SAFE_RELEASE( m_pD3DXMesh );
}

HRESULT	CShaderPSystem::FrameMove(FLOAT m_fElapsedTime)
{
	m_last_time += m_fElapsedTime;
	if ( m_last_time < m_delay_time )
		return S_OK;
	return E_FAIL;
}

HRESULT CShaderPSystem::Render()
{
	HRESULT hr = E_FAIL;

	WriteVertexShaderConstants();

	// write the matrix to the vertex shader constants
	{
		D3DXMATRIX matWorldViewProj;


		D3DXMatrixMultiply( &matWorldViewProj, &m_matWorld, &XSystem::m_mView);
		D3DXMatrixMultiply( &matWorldViewProj, &matWorldViewProj, &XSystem::m_mProj);	
		D3DXMatrixTranspose(&matWorldViewProj, &matWorldViewProj);
		CEffect_Particle::m_pD3DDev->SetVertexShaderConstantF(VSC_WORLDVIEW_PROJ_0, (float *)&matWorldViewProj(0, 0), 4);

		D3DXMATRIX	matWorld;
		D3DXMatrixIdentity(&matWorld);
		CEffect_Particle::m_pD3DDev->SetTransform( D3DTS_WORLD, &matWorld );
	}

	// update current time
	//struct _timeb   now;
	//_ftime(&now);
	//float kDifference(static_cast<float>(now.time - mStartTime.time));
	//kDifference += static_cast<float>(0.001f * (now.millitm - mStartTime.millitm));
	//kDifference += 10000.0f;    // fudge it to randoomize particles more
	//D3DXVECTOR4 currentTime(kDifference, kDifference, kDifference, kDifference);

	float kDifference = m_last_time;
	//kDifference += 10000.0f;

	D3DXVECTOR4 currentTime(kDifference, kDifference, kDifference, kDifference);

	CEffect_Particle::m_pD3DDev->SetVertexShaderConstantF(VSC_CURRENT_TIME,   (float *)&currentTime, 1);

    // now the particles 
    // all color comes from diffuse of vertex
	//DWORD   const kSmokeColor = D3DCOLOR_RGBA(125, 105, 95, 0);
    //CEffect_Particle::m_pD3DDev->SetRenderState(D3DRS_FOGENABLE, true );
    //CEffect_Particle::m_pD3DDev->SetRenderState(D3DRS_FOGCOLOR,  kSmokeColor);
    //CEffect_Particle::m_pD3DDev->SetRenderState(D3DRS_ALPHABLENDENABLE, true);
	//CEffect_Particle::m_pD3DDev->SetTextureStageState(0, D3DTSS_COLOROP,   D3DTOP_SELECTARG2);
    // particles have alpha, but are not (cannot be) depth-sorted.  Thus, disable z-writing 
    // to avoid funny alpha-occlusion
    //CEffect_Particle::m_pD3DDev->SetRenderState(D3DRS_ZWRITEENABLE, false);   

	if ( m_pLocalVB )
		hr = CEffect_Particle::m_pD3DDev->SetStreamSource(0, m_pLocalVB, 0, sizeof(CEffect_Particle::PSystemVertex));
	else
		hr = CEffect_Particle::m_pD3DDev->SetStreamSource(0, CEffect_Particle::m_pParticleVB, 0, sizeof(CEffect_Particle::PSystemVertex));

	hr = CEffect_Particle::m_pD3DDev->SetVertexShader(CEffect_Particle::m_VSH_ParticleShader);
	CEffect_Particle::m_pD3DDev->SetVertexDeclaration( CEffect_Particle::m_pVertexDecl );

	hr = CEffect_Particle::m_pD3DDev->SetTexture(0, CEffect_Particle::m_pParticleTexture[m_bGubun]->m_pTexture);
    
    hr = CEffect_Particle::m_pD3DDev->DrawPrimitive(D3DPT_POINTLIST, 0, m_NumParticles);

/*
	if ( m_last_time * 600 < m_NumParticles )
	{
		CEffect_Particle::m_pD3DDev->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE );
		CEffect_Particle::m_pD3DDev->SetTransform( D3DTS_WORLD, &m_matMeshWorld );
		CEffect_Particle::m_pD3DDev->SetVertexShader(NULL);
		//CEffect_Particle::m_pD3DDev->SetTexture(0, NULL);
		m_pD3DXMesh->DrawSubset(0);
		CEffect_Particle::m_pD3DDev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE );
	}
*/

	return( hr );
}

void CShaderPSystem::WriteVertexShaderConstants() const
{
	// All of the following are write-once!

	D3DXVECTOR4     constants(0.0f, 2.0f, D3DX_PI, 1.0f/3.0f);
	CEffect_Particle::m_pD3DDev->SetVertexShaderConstantF(VSC_CONSTANTS,      (float *)&constants, 1);

	D3DXVECTOR4     constants2(1.0f/2.0f, 0.25f, 80.0f, 1.0f / (2.0f * D3DX_PI));
	CEffect_Particle::m_pD3DDev->SetVertexShaderConstantF(VSC_CONSTANTS2,     (float *)&constants2, 1);

	D3DXVECTOR4     cosine(1.0f, -1.0f / 2.0f, 1.0f / 24.0f, -1.0f / 720.0f);
	CEffect_Particle::m_pD3DDev->SetVertexShaderConstantF(VSC_COSINE,         (float *)&cosine, 1);

	D3DXVECTOR4     sine(1.0f, -1.0f / 6.0f, 1.0f / 120.0f, -1.0f / 5040.0f);
	CEffect_Particle::m_pD3DDev->SetVertexShaderConstantF(VSC_SINE,           (float *)&sine, 1);


	//D3DXVECTOR4     rndVariance(1.0f, 1.0f, 2.0f, 0.3f);
	CEffect_Particle::m_pD3DDev->SetVertexShaderConstantF(VSC_RND_VARIANCE, (float *)&m_rndVariance, 1);

	float const     kNumRnds = static_cast<float>(CEffect_Particle::kNumRndVectors);
	D3DXVECTOR4     rndNumVectors(kNumRnds, 1.0f/kNumRnds, 0.0f, 0.0f);
	CEffect_Particle::m_pD3DDev->SetVertexShaderConstantF(VSC_RND_NUM_VECTORS, (float *)&rndNumVectors, 1);

	// particle start, direction, and perpendicular direction
	//D3DXVECTOR4 startPosition(-0.0f, 0.0f, 0.0f, 1.0f);
	CEffect_Particle::m_pD3DDev->SetVertexShaderConstantF(VSC_START_POSITION, (float *)&m_startPosition, 1);

	//D3DXVECTOR3        direction(-0.2f, 1.0f, 0.0f);
	//D3DXVec3Normalize(&direction, &direction);
	CEffect_Particle::m_pD3DDev->SetVertexShaderConstantF(VSC_DIRECTION,      (float *)&m_direction, 1);

	//D3DXVECTOR3        dirPerp1(0.0f, 0.0f, 1.0f);
	//D3DXVec3Cross(    &dirPerp1, &dirPerp1, &direction);
	//D3DXVec3Normalize(&dirPerp1, &dirPerp1);
	CEffect_Particle::m_pD3DDev->SetVertexShaderConstantF(VSC_DIR_PERPENDICULAR1, (float *)&m_dirPerp1, 1);

	//D3DXVECTOR3        dirPerp2(0.0f, 0.0f, 0.0f);
	//D3DXVec3Cross(    &dirPerp2, &dirPerp1, &direction);
	//D3DXVec3Normalize(&dirPerp2, &dirPerp2);
	CEffect_Particle::m_pD3DDev->SetVertexShaderConstantF(VSC_DIR_PERPENDICULAR2, (float *)&m_dirPerp2, 1);

	//D3DXVECTOR4 halfGravity(0.0f, -0.9f, 0.0f, 0.0f);
	CEffect_Particle::m_pD3DDev->SetVertexShaderConstantF(VSC_HALF_GRAVITY,   (float *)&m_halfGravity, 1);

	CEffect_Particle::m_pD3DDev->SetVertexShaderConstantF(VSC_POINT_SIZE,   (float *)&m_pointSize, 1);


	float       x, y, z, w;
	float const kRandMax = static_cast<float>(RAND_MAX);
	float const kIAOver2 = 16807.0f/2.0f;

	//struct _timeb   currentTime;
	//_ftime(&currentTime);
	//srand( (unsigned)currentTime.time );

	int savedSeed = rand();

	srand( (unsigned)m_randomSeed );
	for (int i = 0; i < CEffect_Particle::kNumRndVectors; ++i)
	{
		x = kIAOver2 * static_cast<float>(rand())/kRandMax;
		y = kIAOver2 * static_cast<float>(rand())/kRandMax;
		z = kIAOver2 * static_cast<float>(rand())/kRandMax;
		w = kIAOver2 * static_cast<float>(rand())/kRandMax;
		D3DXVECTOR4 rndVector(x, y, z, w);
		CEffect_Particle::m_pD3DDev->SetVertexShaderConstantF(VSC_RND_START + i, (float *)&rndVector, 1);
	}

	srand(savedSeed);
}


HRESULT CShaderPSystem::CreateBuffer()
{/*
	if ( m_bGubun == 0 )
		return S_OK;

	HRESULT hr;
	UINT    Length;
	Length = m_NumParticles * sizeof(CEffect_Particle::PSystemVertex);
// Create m_pQuadVertex
	DWORD	dwUsage;
	D3DPOOL	pool;
	if ( CEffect_Particle::m_bSoftware ) {
		pool = D3DPOOL_SYSTEMMEM;
		dwUsage = D3DUSAGE_POINTS | D3DUSAGE_WRITEONLY | D3DUSAGE_SOFTWAREPROCESSING;
 	}
	else {
		pool = D3DPOOL_DEFAULT;
		dwUsage = D3DUSAGE_POINTS | D3DUSAGE_WRITEONLY; 
	}

	hr = CEffect_Particle::m_pD3DDev->CreateVertexBuffer( Length, dwUsage, 0, pool, &m_pLocalVB, 0);
	ASSERT_IF_FAILED(hr);
	if (m_pLocalVB)
	{
		CEffect_Particle::PSystemVertex      *pBuff;
		hr = m_pLocalVB->Lock(0, Length,(void**)&pBuff, 0);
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

		D3DXVECTOR3 color_start(1.0f, 1.0f, 0.5f) ;
		D3DXVECTOR3 color_change(0.0f, 0.0f, 0.3f);
		float fAddlife = 0;
		lifeTime = m_delay_time;

		// generate and copy particle values
		//for (int i = kNumParticles; --i >= 0; )
		for (int ik = 0; ik<m_NumParticles; ++ik)
		{
			timeSeeds.x   = creationTime;
			creationTime += lifeTime/static_cast<float>(CEffect_Particle::kNumParticles);
			//fAddlife += lifeTime/static_cast<float>(kNumParticles);
			//int iDiv = ik / 800 ;
			//creationTime = fAddlife + iDiv * 0.8f;

			//random = lifeTime + 4.0f * static_cast<float>(rand())/kRandMax;
			random = lifeTime + 2.0f * static_cast<float>(rand())/kRandMax;
			timeSeeds.y = 1.0f/random;         
			timeSeeds.z = random + periodicityOffset * static_cast<float>(rand())/kRandMax;
			timeSeeds.w = 1.0f/(timeSeeds.z);
	    
			physics.x   = decay;              // could be a random variation 
			physics.y   = 1.0f/(physics.x*logf(2.0f));
			random      = velocity + 2.0f * static_cast<float>(rand())/kRandMax;
			physics.z   = random;           
			physics.w   = kIAOver2 * static_cast<float>(rand())/kRandMax;   // per vertex random-seed (to be added to constant seed)


			// Blood  54 , 4 , 0  -> 106 , 6 , 0 
			random = static_cast<float>(rand())/kRandMax;
			//color.x = 0.9f + 0.1f * random;
			color.x = color_start.x + color_change.x * random;
			//color.x = 0.647f;

			random = static_cast<float>(rand())/kRandMax;
			//color.y = 0.6f + 0.4f * random;
			color.y = color_start.y + color_change.y * random;

			//random = static_cast<float>(rand())/kRandMax;
			color.z = color_start.z + color_change.z * random;

			pBuff->timeSeeds = timeSeeds;
			pBuff->physics   = physics;
			pBuff->color     = color;
			++pBuff;
		}
		m_pLocalVB->Unlock();
    }*/
	return S_OK;
}

