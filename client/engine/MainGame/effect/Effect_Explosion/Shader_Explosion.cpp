/*****************************************************************************
Path:  E:\devrel\NV_SDK_4\DX8\NVEffectsBrowser\Effects\Particles.cpp
File:  Particles.cpp

Copyright (C) 1999, 2000 NVIDIA Corporation
This file is provided without support, instruction, or implied warranty of any
kind.  NVIDIA makes no guarantee of its fitness for a particular purpose and is
not liable under any circumstances for any damages or loss whatsoever arising
from the use or inability to use this file or items derived from it.

Comments:
	Kenneth Hurley - Started on 4/07/2001.
	These particle effects use the software called Illusion 2.0.  You can
	find the software at http://www.coolfun.com

******************************************************************************/
#include "stdafx.h"

//#include "eb_effect.h"
//#include "nvinc.h"
//#include "explosions.h"
#include "Shader_Explosion.h"
#include "Effect_Explosion.h"
#include "../../XSystem.h"
#include "../../utility.h"

#include <time.h>
//#include <mmreg.h>
//#include <dsound.h>
//#include "DSUtil.h"
#include "../../GameData/GameCharacter.h"


//#define DEBUGCREATEONEPARTICLE 1
// constant memory definitions for the vertex/pixel shader


extern bool gSyncToFrameRate;


bool gSyncToFrameRate = FALSE;


PARSETABLE gParentKeyTable[] = {
	{ "PARAMETERS", PARENTPARMS }
};

#define NUM_PARENT_KEYS (sizeof(gParentKeyTable) / sizeof(PARSETABLE))

PARSETABLE gChildKeyTable[] = {
	{ "PARAMETERS", CHILDPARMS },
	{ "VARIATIONS", CHILDVARS },
	{ "LIFEPARAMETERS", CHILDLIFEPARMS }
};

#define NUM_CHILD_KEYS (sizeof(gChildKeyTable) / sizeof(PARSETABLE))

float	piTable[3][4] = {	D3DX_PI, 1.0f/2.0f, 2.0f*D3DX_PI, 1.0f/(2.0f*D3DX_PI),
							1.0f, -1.0f/2.0f, 1.0f/24.0f, -1.0f/720.0f,
							1.0f, -1.0f/6.0f, 1.0f/120.0f, -1.0f/5040.0f };

#define SIZEPITABLE (sizeof(piTable) / sizeof(float))

/*
bool				CShaderExplosion::m_bLoadExplosion=false;
PARENTPARTICLEPARMS	CShaderExplosion::m_curParentParms;
DWORD				CShaderExplosion::m_curchildCount;

CHILDPARTICLEPARMS	CShaderExplosion::m_curChildParms[MAX_EXPLOSION_CHILD_COUNT];
CHILDPARTICLEPARMS	CShaderExplosion::m_curVars[MAX_EXPLOSION_CHILD_COUNT];
PARTICLELIFEVARS	CShaderExplosion::m_curLifeVars[MAX_EXPLOSION_CHILD_COUNT];
bool				CShaderExplosion::m_curEnable[MAX_EXPLOSION_CHILD_COUNT]={FALSE,FALSE,FALSE,FALSE,FALSE,FALSE};
//CTexture *			CShaderExplosion::m_curTexture[MAX_EXPLOSION_CHILD_COUNT];
std::string			CShaderExplosion::m_curTextureName[MAX_EXPLOSION_CHILD_COUNT];
*/

//=====================================================================
// Function:	CShaderExplosion
// Description:	CShaderExplosion Constructor
// Parameters:	maxParticles = number of particles that can be allocated
//				 for vertex buffer.  No more than this can be created
//				 by instancing.
// Returns:		.
//=====================================================================
CShaderExplosion::CShaderExplosion()
{
	Next = 0;
	m_last_time = 0;
	m_delay_time = 3.0f;
//	m_StepMode = false;

	m_explosionsEmitter = 0;
	m_bLoadExplosion = false;
//#if defined(MODELVIEW)
	memset(m_curEnable, 1, sizeof(m_curEnable));
//#else
//	memset(m_curEnable, 0, sizeof(m_curEnable));
//#endif
	m_pMat_End = 0;
	m_TargetID = 0;
	m_iEffectNo = 0;
	m_pTargetMatrix = 0;
}

//=====================================================================
// Function:	~CShaderExplosion
// Description:	CShaderExplosion Destructor
// Parameters:	.
// Returns:		.
//=====================================================================
CShaderExplosion::~CShaderExplosion()
{
	PARTICLESLIST::iterator itParticles;

	for (itParticles = m_ParticleList.begin(); itParticles != m_ParticleList.end(); itParticles++)
	{
		// tell routine not to remove it from the list, because we are iterating it.
		DeleteParticleEmitter(*itParticles, false);
	}
	m_ParticleList.clear();
}

void	CShaderExplosion::Destroy()
{
	if (m_explosionsEmitter)
	{
		DeleteParticleEmitter(m_explosionsEmitter, false);
		m_explosionsEmitter = NULL;
	}
	m_bLoadExplosion = false;
}

HRESULT CShaderExplosion::SetVertexShaderGlobalConstants()
{
	HRESULT hr;
	D3DXMATRIX matWorld;
	D3DXMATRIX matWorldViewProj;
	D3DXMATRIX matWorldTrans;
	D3DXMATRIX matWorldViewProjTrans;
	D3DXVECTOR4 vecEye;
	D3DXVECTOR4 vecConvenience(0.0f, 0.5f, 1.0f, 2.0f);

	matWorld = m_Mat_World;
	D3DXMatrixMultiply(&matWorldViewProj, &matWorld, &XSystem::m_mViewProj);
	D3DXMatrixTranspose(&matWorldTrans, &matWorld);
	D3DXMatrixTranspose(&matWorldViewProjTrans, &matWorldViewProj);

	vecEye.x = XSystem::m_mViewInv._41;
	vecEye.y = XSystem::m_mViewInv._42;
	vecEye.z = XSystem::m_mViewInv._43;
	vecEye.w = 1.0f;

	hr = CEffect_Explosion::m_pD3DDev->SetVertexShaderConstantF(CV_WORLDVIEWPROJ_0, (float *)&matWorldViewProjTrans, 4);
	if (FAILED(hr))
		return hr;

	hr = CEffect_Explosion::m_pD3DDev->SetVertexShaderConstantF(CV_WORLD_0, (float *)&matWorldTrans, 4);
	if (FAILED(hr))
		return hr;

	hr = CEffect_Explosion::m_pD3DDev->SetVertexShaderConstantF(CV_EYE_POSITION, (float *)&vecEye, 1);
	if (FAILED(hr))
		return hr;

	return CEffect_Explosion::m_pD3DDev->SetVertexShaderConstantF(CV_CONVENIENCE, (float *)&vecConvenience, 1);
}

HRESULT CShaderExplosion::FrameMove(FLOAT m_fElapsedTime)
{
	m_last_time += m_fElapsedTime;
	if (m_last_time > m_delay_time)
		return E_FAIL;

	if (m_pTargetMatrix)
	{
		m_Mat_World = *m_pTargetMatrix;
		m_Mat_World._41 += m_vCalcPosi.x;
		m_Mat_World._42 += m_vCalcPosi.y;
		m_Mat_World._43 += m_vCalcPosi.z;
	}

	return S_OK;
}

//=====================================================================
// Function:	CreateParticleEmitter
// Description:	Creates the particle emitter (parent object)
// Parameters:	life = time slices this emitter stays alive
//				maxParticles = maximum particles for all of children
//					particles
//				particleParms = creation time base parameters.
// Returns:		PARTICLELIST & reference to created particle
//=====================================================================
PARTICLES *CShaderExplosion::CreateParticleEmitter(DWORD maxParticles, 
												  PARENTPARTICLEPARMS *particleParms,
												  bool pushFromList)
{
	HRESULT hr;
	PARTICLES *curParticles;

	curParticles = new PARTICLES;
	if (curParticles == NULL)
	{
		return NULL;
	}

	if ( pushFromList )
		m_ParticleList.push_back(curParticles);

	curParticles->m_pVertexBuffer = NULL;
	curParticles->m_pIndexBuffer = NULL;

	if ( pushFromList )
	{
		DWORD	dwUsage;
		D3DPOOL	pool;
		if ( CEffect_Explosion::m_bSoftware ) {
			pool = D3DPOOL_SYSTEMMEM;
			dwUsage = D3DUSAGE_WRITEONLY | D3DUSAGE_DYNAMIC | D3DUSAGE_SOFTWAREPROCESSING;
			//dwUsage = D3DUSAGE_WRITEONLY | D3DUSAGE_SOFTWAREPROCESSING;
 		}
		else {
			pool = D3DPOOL_DEFAULT;
			dwUsage = D3DUSAGE_WRITEONLY | D3DUSAGE_DYNAMIC; 
			//dwUsage = D3DUSAGE_WRITEONLY; 
		}
		// D3DUSAGE_WRITEONLY | D3DUSAGE_DYNAMIC, D3DPOOL_DEFAULT
		// create static vertex buffer at load time
		hr = CEffect_Explosion::m_pD3DDev->CreateVertexBuffer((NUMQUADVERTS*sizeof(PVERTEX))*maxParticles, 
													dwUsage , 0, 
													pool, &curParticles->m_pVertexBuffer, 0);
		if (FAILED(hr))
		{
			DMessageBox(NULL, "Failed to create particle vertex buffer!", "ERROR", MB_OK);
			return NULL;
		}

		// create static vertex buffer at load time
		hr = CEffect_Explosion::m_pD3DDev->CreateIndexBuffer((NUMQUADINDICES*sizeof(WORD))*maxParticles, dwUsage,
													D3DFMT_INDEX16, pool, &curParticles->m_pIndexBuffer, 0);
		if (FAILED(hr))
		{
			DMessageBox(NULL, "Failed to create particle vertex buffer!", "ERROR", MB_OK);
			return NULL;
		}
	}

	curParticles->m_ParticleParms = *particleParms;
	curParticles->m_MaxParticles = maxParticles;
	curParticles->m_CurrentIndex = 0;

    curParticles->m_StartTime.time = INVALID_TIME;

	return curParticles;
}

//=====================================================================
// Function:	DeleteParticleEmitter
// Description:	Deletes the Particle emitter from the list
// Parameters:	PARTICLES *emitter
// Returns:		S_OK if it was found and deleted
//=====================================================================
HRESULT CShaderExplosion::DeleteParticleEmitter(PARTICLES *emitter, bool removeFromList)
{
	if ( !emitter )
		return S_OK;

	SUBPARTICLELIST::iterator itSubParticles;

	if (emitter->m_pIndexBuffer != NULL)
	{
		emitter->m_pIndexBuffer->Release();
		emitter->m_pIndexBuffer = NULL;
	}

	if (emitter->m_pVertexBuffer != NULL)
	{
		emitter->m_pVertexBuffer->Release();
		emitter->m_pVertexBuffer = NULL;
	}

	for (itSubParticles = emitter->m_Children.begin(); 
			itSubParticles != emitter->m_Children.end(); itSubParticles++)
	{
		if ((*itSubParticles)->m_pTexture != NULL)
		{
			(*itSubParticles)->m_pTexture->Release();
			(*itSubParticles)->m_pTexture = NULL;
		}
		delete *itSubParticles;
	}

	emitter->m_Children.clear();

	if (removeFromList)
	{
		m_ParticleList.remove(emitter);
	}

	//for ( int i=0; i<MAX_EXPLOSION_CHILD_COUNT; ++i)
	//{
	//	SAFE_RELEASE( m_curTexture[i] );
	//}
	delete emitter;
	m_bLoadExplosion = false;
	return S_OK;
}

//=====================================================================
// Function:	CreateParticleInstance
// Description:	Create a child object of parent particle object
// Parameters:	emitter = parent particle container
//				particleParms = creation time parameters
//				particleVars = creation time variation parameters
//				particleLifeVars = life time variable parameters
// Returns:		S_OK if it was created and no errors
//=====================================================================
HRESULT CShaderExplosion::CreateParticleInstance(PARTICLES *emitter, CHILDPARTICLEPARMS *particleParms, 
								CHILDPARTICLEPARMS *particleVars, PARTICLELIFEVARS *particleLifeVars,
								DWORD constantIndex, CTexture *pTexture, bool bEnable)
{
	float createNumber;
	DWORD dwNum;
	DWORD currentAvail;
	SUBPARTICLES *curSubParticles;
	DWORD i;
	float j;
	float frameCount;
	float sAmt, eAmt;				// starting and ending amounts
	float amtLerp;
	CONSTANTLIFEDATA *tempData;
	float lastVSolution;			// last velocity solution
	float lastWSolution;			// last weight solution
	float lastSSolution;			// last spin solution
	float v0;
	float a;
	float tv0;						// temporary velocity start time
	float tw0;						// temporary weight start time
	float ts0;						// temporary spin start time
	float keySeconds;
	float emitterScale;

	// create new particles structure
	curSubParticles = new SUBPARTICLES;
	if (curSubParticles == NULL)
	{
		return ERROR_NOT_ENOUGH_MEMORY;
	}

	// save off new particle in parent's children list
	emitter->m_Children.push_back(curSubParticles);

	// save off texture pointer
	curSubParticles->m_pTexture = pTexture;
	if ( curSubParticles->m_pTexture ) curSubParticles->m_pTexture->AddRef();
	curSubParticles->m_ParticleParms = *particleParms;
	curSubParticles->m_ParticleVars = *particleVars;
	curSubParticles->m_ConstantIndex = constantIndex;
	curSubParticles->m_ParticleLifeVars = *particleLifeVars;

	tempData = &curSubParticles->m_ParticleLifeData;


	emitterScale = min(particleParms->life / emitter->m_ParticleParms.life, 1.0f); 
	for (i=0; i <KEYPOINTS-1; i++)
	{
		// calculate keypoints in terms of emitters life
		if (particleLifeVars->DirectionTime[i] <= 1.0f)
		{
			tempData->DirectionTime[i] = particleLifeVars->DirectionTime[i] * emitterScale;
		}
		else
		{
			tempData->DirectionTime[i] = 2.0f;
		}

		if (particleLifeVars->SpinTime[i] <= 1.0f)
		{
			tempData->SpinTime[i] = particleLifeVars->SpinTime[i] * emitterScale;
		}
		else
		{
			tempData->SpinTime[i] = 2.0f;
		}

		if (particleLifeVars->VelocityTime[i] <= 1.0f)
		{
			tempData->VelocityTime[i] = particleLifeVars->VelocityTime[i] * emitterScale;
		}
		else
		{
			tempData->VelocityTime[i] = 2.0f;
		}
		if (particleLifeVars->WeightTime[i] <= 1.0f)
		{
			tempData->WeightTime[i] = particleLifeVars->WeightTime[i] * emitterScale;
		}
		else
		{
			tempData->WeightTime[i] = 2.0f;
		}

		if (particleLifeVars->ColorXParentTime[i] <= 1.0f)
		{
			tempData->ColorXParentTime[i] = particleLifeVars->ColorXParentTime[i] * emitterScale;
		}
		else
		{
			tempData->ColorXParentTime[i] = 2.0f;
		}

	}

	// copy Spin as non-formula data
	for (i=0; i< KEYPOINTS; i++)
	{
		tempData->DirectionKey[i] = particleLifeVars->DirectionKey[i];
		tempData->RGBA[i] = particleLifeVars->RGBA[i];
	}

	// V = Velocity, W = Weight, S = Spin
	lastVSolution = 0.0f;
	lastWSolution = 0.0f;
	lastSSolution = 0.0f;
	tv0 = 0.0f;
	tw0 = 0.0f;
	ts0 = 0.0f;
	// Now calculate starting velocity/acceleration for formula
	// X1 = new position
	// X0 = start position
	// v0 = initial velocity/gravity
	// a = acceleration
	// t = time 0..1.0
	// X1 = X0 + (v0 * t) + 1/2(a * t^2)
	// this allows us to solve for velocity + acceleration/(weight + gravity)
	
	for (i=0; i < KEYPOINTS-1; i++)
	{
		// calculate float of seconds that this key will last
		// = life in seconds * delta percentage specified for this time slice
		keySeconds = (emitter->m_ParticleParms.life * (tempData->VelocityTime[i] - tv0));

		// get initial velocity
		v0 = particleLifeVars->SpinVelocityWeight[i].z;
		// calculate acceleration over time period
		a = ((particleLifeVars->SpinVelocityWeight[i+1].z - v0) * emitter->m_ParticleParms.frameRate);
	
		// scale initial velocity by frameRate.
		v0 *= emitter->m_ParticleParms.frameRate;

		// save value adjusted for frameRate playback
		tempData->SpinABVelocityAB[i].z = v0;
		tempData->SpinABVelocityAB[i].w = a / keySeconds;
		tempData->VelocityCWeightABC[i].x = lastVSolution;
		// put back into 0..1 scale of emitters life
		keySeconds /= emitter->m_ParticleParms.life;
		lastVSolution = lastVSolution + ((v0 * keySeconds) + (.5f * (a * (keySeconds*keySeconds))));

		// get next start time
		tv0 = tempData->VelocityTime[i];

		// calculate float of seconds that this key will last
		// = life in seconds * delta percentage specified for this time slice
		keySeconds = (emitter->m_ParticleParms.life * (tempData->WeightTime[i] - tw0));

		// get initial weight
		v0 = particleLifeVars->SpinVelocityWeight[i].w;
		a = ((particleLifeVars->SpinVelocityWeight[i+1].w - v0) * emitter->m_ParticleParms.frameRate);
		// scale initial weight by frameRate.
		v0 *= emitter->m_ParticleParms.frameRate;

		// save value adjusted for frameRate playback
		tempData->VelocityCWeightABC[i].y = v0;
		tempData->VelocityCWeightABC[i].z = a / keySeconds;
		tempData->VelocityCWeightABC[i].w = lastWSolution;
		keySeconds /= emitter->m_ParticleParms.life;
		lastWSolution = lastWSolution + ((v0 * keySeconds) + (.5f * (a * (keySeconds*keySeconds))));

		// get next start time
		tw0 = tempData->WeightTime[i];

		// calculate float of rotations in 1 second that this key will last
		// = life in seconds * delta percentage specified for this time slice
		keySeconds = (emitter->m_ParticleParms.life * (tempData->SpinTime[i] - ts0));

		// get initial spin
		v0 = particleLifeVars->SpinVelocityWeight[i].x;
		a = ((particleLifeVars->SpinVelocityWeight[i+1].x - v0) * emitter->m_ParticleParms.frameRate);
	
		// scale initial velocity by frameRate.
		v0 *= emitter->m_ParticleParms.frameRate;

		// save value adjusted for frameRate playback
		tempData->SpinABVelocityAB[i].x = v0;
		tempData->SpinABVelocityAB[i].y = a / keySeconds;
		tempData->SpinC[i].x = lastSSolution;
		tempData->SpinC[i].y = particleParms->alignment;
		tempData->SpinC[i].z = 1.0f - particleParms->alignment;
		// put back into 0..1 scale of emitters life
		keySeconds /= emitter->m_ParticleParms.life;
		lastSSolution = lastSSolution + ((v0 * keySeconds) + (.5f * (a * (keySeconds*keySeconds))));

		// get next start time
		ts0 = tempData->SpinTime[i];

	}

	// calculate # particles available in buffer
	currentAvail = (emitter->m_MaxParticles - emitter->m_CurrentIndex);
	createNumber = 0.0f;

	// Calculate creation #
	for (i=0; i< KEYPOINTS-1; i++)
	{
		frameCount = emitter->m_ParticleParms.frameKey[i+1] - emitter->m_ParticleParms.frameKey[i];
		if ( frameCount <= 0 )		continue;
		sAmt = (emitter->m_ParticleParms.numberPerSecond[i] * particleParms->number) / 
					emitter->m_ParticleParms.frameRate;
		eAmt = (emitter->m_ParticleParms.numberPerSecond[i+1] * particleParms->number) /
					emitter->m_ParticleParms.frameRate;
		amtLerp = (eAmt - sAmt) / frameCount;
		for (j=0.0f; j<frameCount; j += 1.0f)
		{
			createNumber += sAmt;
			sAmt += amtLerp;
		}
	}

	dwNum = (DWORD)(createNumber);
	//if ( (float)dwNum < createNumber )	dwNum++;

#ifdef DEBUGCREATEONEPARTICLE
	dwNum = 1;
#endif
	
	// check to see if enough room in vertex buffer
	if (dwNum > currentAvail)
	{
		ASSERT(0);
		if (currentAvail < 1 )
		{
			return ERROR_NOT_ENOUGH_MEMORY;
		}

		// nope, this is maximum that can be added
		dwNum = currentAvail;
	}

	if (dwNum == 0)
		return S_OK;

	// save off our index into the vertex buffer
	curSubParticles->m_Index = emitter->m_CurrentIndex;
	curSubParticles->m_Count = dwNum;
	curSubParticles->m_ConstantIndex = constantIndex;
	curSubParticles->m_Enabled = bEnable;

	// bump parents current index
	emitter->m_CurrentIndex += dwNum;

	return (ResetParticle(emitter, curSubParticles));


}

//=====================================================================
// Function:	ResetParticleEmitter
// Description:	Reset each child of a particle emitter
// Parameters:	.
// Returns:		D3D_OK if success
//=====================================================================
HRESULT CShaderExplosion::ResetParticleEmitter(PARTICLES *emitter)
{
	HRESULT hr=S_OK;
	SUBPARTICLELIST::iterator itSubParticles;
	for (itSubParticles = emitter->m_Children.begin(); 
			itSubParticles != emitter->m_Children.end(); itSubParticles++)
	{
		hr = ResetParticle(emitter, (*itSubParticles));
		if (FAILED(hr))
			return hr;
	}

	emitter->m_StartTime.time = INVALID_TIME;
	emitter->m_StepTime.time = 0;
	emitter->m_StepTime.millitm = 0;

	return hr;
}

//=====================================================================
// Function:	ResetParticle
// Description:	Reset the vertex buffer with new data
// Parameters:	.
// Returns:		S_OK if draw succeded
//=====================================================================
HRESULT CShaderExplosion::ResetParticle(PARTICLES *emitter, SUBPARTICLES *curSubParticles)
{
	WORD curQuadIndex;
	DWORD i;
	float j;
	DWORD k;
	//char errStr[1024];
	DWORD count;
	PVERTEX tempVertex;
	PVERTEX *curParticleVB=0;
	WORD *curParticleIB=0;
	HRESULT hr;
	CHILDPARTICLEPARMS *particleParms;
	CHILDPARTICLEPARMS *particleVars;
	CONSTANTLIFEDATA *particleLifeData;
	float frameCount;
	float sAmt, eAmt;				// starting and ending amounts
	float amtLerp;
	float createNumber;
	float curTime;
	DWORD lockFlags;
	DWORD prevNum;

	if ( !emitter || !curSubParticles )
	{
		ASSERT(0);
		return -1;
	}

	if ( emitter->m_pVertexBuffer == 0 )
		return S_OK;

	particleLifeData = &curSubParticles->m_ParticleLifeData;
	particleParms = &curSubParticles->m_ParticleParms;
	particleVars = &curSubParticles->m_ParticleVars;

	count = curSubParticles->m_Count;

	if ( !particleLifeData || !particleParms || !particleVars || count < 1 )
	{
		ASSERT(0);
		return -1;
	}

	// start at beginning of Index Buffer
	curQuadIndex = (WORD)curSubParticles->m_Index * NUMQUADVERTS;

	lockFlags = (curSubParticles->m_Index == 0) ? D3DLOCK_DISCARD : D3DLOCK_NOOVERWRITE;
	// lock vertex buffer,* 4 for # vertices in a quad
	hr = emitter->m_pVertexBuffer->Lock(curSubParticles->m_Index * NUMQUADVERTS * sizeof(PVERTEX), 
					(count * NUMQUADVERTS * sizeof(PVERTEX)), 
							(void **)&curParticleVB, lockFlags );
	if (FAILED(hr) || !curParticleVB )
	{
		ASSERT(0);
		TRACE("*Error CShaderExplosion::ResetParticle() Unable to lock vertex buffer to fill it.(%d)\n", hr);
		//DMessageBox(NULL, errStr, "ERROR", MB_OK);
		return -1;
	}

	// lock vertex buffer
	hr = emitter->m_pIndexBuffer->Lock((curSubParticles->m_Index * NUMQUADINDICES) * sizeof(WORD), 
							(count * NUMQUADINDICES * sizeof(WORD)), 
							(void **)&curParticleIB, lockFlags );
	if (FAILED(hr) || !curParticleIB)
	{
		ASSERT(0);
		TRACE("*Error CShaderExplosion::ResetParticle() Unable to lock index buffer to fill it.(%d)\n", hr);
		hr = emitter->m_pVertexBuffer->Unlock();
		return -1;
	}

	createNumber = 0.0f;
	prevNum = 0;
	// Now fill in vertex data
	for (i=0; i< KEYPOINTS-1; i++)
	{
		// get delta frame count
		frameCount = emitter->m_ParticleParms.frameKey[i+1] - emitter->m_ParticleParms.frameKey[i];
		if ( frameCount <= 0 )
			continue;
		// get starting amount per second / framerate = amount per frame
		sAmt =  (emitter->m_ParticleParms.numberPerSecond[i] * particleParms->number) / 
					emitter->m_ParticleParms.frameRate ;
		// and ending amount per second / framerate = Amount per frame
		eAmt =  (emitter->m_ParticleParms.numberPerSecond[i+1] * particleParms->number) /
					emitter->m_ParticleParms.frameRate ;
		// now calculate linear interpolant value to go from start # to end # per frame
		amtLerp = (eAmt - sAmt) / frameCount;
		// calculate current time as starting frame / frame Rate
		curTime = emitter->m_ParticleParms.frameKey[i] / emitter->m_ParticleParms.frameRate;

		// now do for each time slice
		for (j=0.0f; j<frameCount; j += 1.0f)
		{
			if ( createNumber+sAmt > count )
				break;
			createNumber += sAmt;
			/*
			if ( createNumber > count )
			{
				ASSERT(0);
				hr = emitter->m_pIndexBuffer->Unlock();
				hr = emitter->m_pVertexBuffer->Unlock();
				return -1;
			}
			*/
			// for amount released per time slice, create a quads
			for (k=0; k<(DWORD)(createNumber)-prevNum; k++)
			{
				// save start position in vertex buffer
				tempVertex.StartPosition = emitter->m_ParticleParms.basePosition;
				//tempVertex.StartPosition.z += particleParms->childPosition.z;
				tempVertex.StartPosition = particleVars->childPosition;

				// now do velocity same way
				tempVertex.Velocity = emitter->m_ParticleParms.baseVelocity * particleParms->baseVelocity;
				if (emitter->m_ParticleParms.baseVelocity != 0.0f)
				{
					tempVertex.Velocity -= ((fmodf((float)rand() / (float) RAND_MAX, emitter->m_ParticleParms.baseVelocity)) 
												* particleVars->baseVelocity);
				}

				// Now do direction
				// now make a random variation based on 0.0 = no variation and 1.0 =
				// maximum variation, which is stored in particleVars->direction.xyz
				tempVertex.varDirection.x = (2.0f * ((((float)rand()) / (float) RAND_MAX) * particleVars->childDirection.x) - particleVars->childDirection.x);
				tempVertex.varDirection.y = (2.0f * ((((float)rand()) / (float) RAND_MAX) * particleVars->childDirection.y) - particleVars->childDirection.y);
				tempVertex.varDirection.z = (2.0f * ((((float)rand()) / (float) RAND_MAX) * particleVars->childDirection.z) - particleVars->childDirection.z);
				tempVertex.varDirection += emitter->m_ParticleParms.baseDirection;
				tempVertex.varDirection += particleParms->childDirection;

				//D3DXVec3Normalize(&tempVertex.varDirection, &tempVertex.varDirection);

				// now do weight same way
				tempVertex.Weight = emitter->m_ParticleParms.baseWeight * particleParms->baseWeight;
				if (emitter->m_ParticleParms.baseWeight != 0.0f)
				{
					tempVertex.Weight -= (fmodf((float)rand() / (float) RAND_MAX, emitter->m_ParticleParms.baseWeight) *
												particleVars->baseWeight);
				}

				// now do weight same way
				tempVertex.Spin = emitter->m_ParticleParms.baseSpin * particleParms->baseSpin;
				if (emitter->m_ParticleParms.baseSpin != 0.0f)
				{
					tempVertex.Spin -= (fmodf((float)rand() / (float) RAND_MAX, emitter->m_ParticleParms.baseSpin) * 
										particleVars->baseSpin);
				}

				// align texture to direction, if alignment flag is set
				if (particleParms->alignment == FLOAT_TRUE)
				{
					// original texture is aligned pointing right, which
					// is normalized 2d vector 1,0.  Dot Product gives
					// cosine of angle between direction and this vector.  Since
					// 1, 0 is constant just take arc cosine of direction in x
					tempVertex.InitAlign = acosf(tempVertex.varDirection.x);
					// if direction is pointing up then make negative angle
					if (tempVertex.varDirection.y > 0)
					{
						tempVertex.InitAlign = -tempVertex.InitAlign;
					}
				}


				if ( emitter->m_ParticleParms.baseStartTime > 0.0f )
				{
					tempVertex.StartTime = emitter->m_ParticleParms.baseStartTime / emitter->m_ParticleParms.frameRate;
				}
				else if ( curTime > 0.0f)
				{
					// set time to start this particle
					tempVertex.StartTime = -(curTime / emitter->m_ParticleParms.life);
				}
				else
				{
					tempVertex.StartTime = 0.0f;
				}

				// setup index buffer for this quad
				*curParticleIB++ = curQuadIndex;
				*curParticleIB++ = curQuadIndex+1;
				*curParticleIB++ = curQuadIndex+2;
				*curParticleIB++ = curQuadIndex+2;
				*curParticleIB++ = curQuadIndex+1;
				*curParticleIB++ = curQuadIndex+3;
				// bump index to number of vertices in a quad
				curQuadIndex += NUMQUADVERTS;

				tempVertex.Texture0.x = 0.0f;
				tempVertex.Texture0.y = 0.0f;
				tempVertex.xOffset = -(particleParms->childPosition.x/2)*TEXTURESCALE;
				tempVertex.yOffset = (particleParms->childPosition.y/2)*TEXTURESCALE;
				*curParticleVB++ = tempVertex;

				tempVertex.Texture0.x = 1.0f;
				tempVertex.Texture0.y = 0.0f;
				tempVertex.xOffset = (particleParms->childPosition.x/2)*TEXTURESCALE;
				tempVertex.yOffset = (particleParms->childPosition.y/2)*TEXTURESCALE;
				*curParticleVB++ = tempVertex;

				tempVertex.Texture0.x = 0.0f;
				tempVertex.Texture0.y = 1.0f;
				tempVertex.xOffset = -(particleParms->childPosition.x/2)*TEXTURESCALE;
				tempVertex.yOffset = -(particleParms->childPosition.y/2)*TEXTURESCALE;
				*curParticleVB++ = tempVertex;

				tempVertex.Texture0.x = 1.0f;
				tempVertex.Texture0.y = 1.0f;
				tempVertex.xOffset = (particleParms->childPosition.x/2)*TEXTURESCALE;
				tempVertex.yOffset = -(particleParms->childPosition.y/2)*TEXTURESCALE;
				*curParticleVB++ = tempVertex;
			}

			curTime += 1.0f/emitter->m_ParticleParms.frameRate;
			prevNum = (DWORD)createNumber;
			sAmt += amtLerp;
		}
	}

	hr = emitter->m_pIndexBuffer->Unlock();
	if (FAILED(hr))
	{
		DMessageBox(NULL, "Unable to unlock index buffer???.\n", "ERROR", MB_OK);
		return hr;
	}

	hr = emitter->m_pVertexBuffer->Unlock();
	if (FAILED(hr))
	{
		DMessageBox(NULL, "Unable to unlock vertex buffer???.\n", "ERROR", MB_OK);
		return hr;
	}

	return hr;
}

//=====================================================================
// Function:	DrawParticleEmitter
// Description:	Draw particle emitter in the system
// Parameters:	particleEmitter = pointer to PARTICLES * for emitter
// Returns:		S_OK if draw succeded
//=====================================================================
HRESULT CShaderExplosion::DrawParticleEmitter()
{
	PARTICLESLIST::iterator itParticles;
	SUBPARTICLELIST::iterator itSubParticles;
	SUBPARTICLES *curSubParticles;
	HRESULT hr;
	D3DXVECTOR4 tempVec;
	struct _timeb now;
	float periodocity;
	DWORD i;
	PARTICLES *particleEmitter;

	hr = CEffect_Explosion::m_pD3DDev->SetVertexShaderConstantF(CV_PI_DATA, (float *)piTable, SIZEPITABLE);
	if (FAILED(hr))
		goto Error_Rtn;

	if ( m_pMat_End && CGame_Character::FindCharacter(m_TargetID) == 0 )
		goto Error_Rtn;

	// not initialized
	curSubParticles = NULL;
	for (itParticles = m_ParticleList.begin(); itParticles != m_ParticleList.end(); itParticles++)
	{
		particleEmitter = *itParticles;
		if (particleEmitter->m_StartTime.time == INVALID_TIME)
		{
			_ftime(&particleEmitter->m_StartTime);
		}

		if (!gSyncToFrameRate)
		{
			_ftime(&now);
		}
		else
		{
			if (gSyncToFrameRate)
			{
				particleEmitter->m_StepTime.millitm += (DWORD)((1.0f/30.0f) * MILLISPERSECOND);
				if (particleEmitter->m_StepTime.millitm > MILLISPERSECOND)
				{
					particleEmitter->m_StepTime.time += (particleEmitter->m_StepTime.millitm / MILLISPERSECOND);
					particleEmitter->m_StepTime.millitm %= MILLISPERSECOND;
				}
			}

			now = particleEmitter->m_StartTime;
			now.millitm += particleEmitter->m_StepTime.millitm;
			if (now.millitm >= MILLISPERSECOND)
			{
				now.time += now.millitm / MILLISPERSECOND; 
				now.millitm %= MILLISPERSECOND;
			}
			now.time += particleEmitter->m_StepTime.time;
		}

		if ( m_iEffectNo == EXPLOSION_BEHEAD && m_pMat_End )
		{
			int ftime;
			ftime = (now.time - particleEmitter->m_StartTime.time) * MILLISPERSECOND ;
			ftime += (now.millitm - particleEmitter->m_StartTime.millitm) ;

			int delay = 1600; //(int)(m_delay_time/2*1000) ;
			if ( ftime > delay )
			{
				D3DXMATRIX matTemp;
				*m_pMat_End = m_Mat_Start;
				matTemp = *m_pMat_End - m_Mat_Start;
				matTemp *= ((ftime-delay)/(m_delay_time*1000-delay));
				m_Mat_World = m_Mat_Start + matTemp;
				//m_Mat_Start._43 -= ftime;
/*
				ftime = delay*2 - ftime;
				if ( ftime > 0 )
				{
					now.time = particleEmitter->m_StartTime.time;
					now.millitm = particleEmitter->m_StartTime.millitm + ftime;
					if (now.millitm >= MILLISPERSECOND)
					{
						now.time += now.millitm / MILLISPERSECOND; 
						now.millitm %= MILLISPERSECOND;
					}
				}
				else
				{
					now.time = particleEmitter->m_StartTime.time+4;
					now.millitm = particleEmitter->m_StartTime.millitm;
				}
*/
			}
		}

		float kDifference(static_cast<float>(now.time - particleEmitter->m_StartTime.time));
		kDifference += static_cast<float>(0.001f * (now.millitm - particleEmitter->m_StartTime.millitm));

		// use this vertex buffer as our source for vertices
		hr = CEffect_Explosion::m_pD3DDev->SetStreamSource(0, particleEmitter->m_pVertexBuffer, 0, sizeof(PVERTEX));
		if (FAILED(hr))
			goto Error_Rtn;
		//set index buffer
		hr = CEffect_Explosion::m_pD3DDev->SetIndices(particleEmitter->m_pIndexBuffer);
		if (FAILED(hr))
			goto Error_Rtn;

		for (itSubParticles = particleEmitter->m_Children.begin(); 
				itSubParticles != particleEmitter->m_Children.end(); itSubParticles++)
		{
			// see if texture is going to be switched
			if ((curSubParticles == NULL) || (curSubParticles->m_pTexture != (*itSubParticles)->m_pTexture))
			{
				CEffect_Explosion::m_pD3DDev->SetTexture(0, (*itSubParticles)->m_pTexture->m_pTexture);
			}

			// grab pointer.
			curSubParticles = *itSubParticles;

			if (!curSubParticles->m_Enabled)
			{
				continue;
			}

			// slow system down...
			// make time 0..1.0 for periodocity
			periodocity = min(kDifference / particleEmitter->m_ParticleParms.life, 1.0f); // periodocity

			tempVec.x = periodocity;
			tempVec.y = 1.0f / particleEmitter->m_ParticleParms.life;
			//tempVec.y = 0.0f;
			//tempVec.x = kDifference;
			//tempVec.x = tempVec.y = tempVec.z = tempVec.w = 0.0f;

			hr = CEffect_Explosion::m_pD3DDev->SetVertexShaderConstantF(CV_PERIODOCITY, (float *)&tempVec, 1);
			if (FAILED(hr))
				goto Error_Rtn;

			// send in interpolants to vertex shader
			hr = CEffect_Explosion::m_pD3DDev->SetVertexShaderConstantF(CV_PARTICLE_CONSTANTS, (float *)&curSubParticles->m_ParticleLifeData, 
														NUM_PARTICLELIFEDATA);
			if (FAILED(hr))
				goto Error_Rtn;

			// build delta times for vertex shader

			// starting lerp value is assumed to be 0.0f for time start
			tempVec.x = 0.0f;
			tempVec.y = 0.0f;
			// get initial start value, which is delta in first case
			tempVec.z = curSubParticles->m_ParticleLifeData.DirectionTime[0];
			tempVec.w = curSubParticles->m_ParticleLifeData.ColorXParentTime[0];
			//tempVec.x = tempVec.y = tempVec.z = tempVec.w = 0.0f;

			i = 0;
			do 
			{
				if (tempVec.z != 0.0f)
				{
					tempVec.z = 1.0f / tempVec.z;
				}

				if (tempVec.w != 0.0f)
				{
					tempVec.w = 1.0f / tempVec.w;
				}

				// send in start times/ 1.0f/delta values for vertex shader
				hr = CEffect_Explosion::m_pD3DDev->SetVertexShaderConstantF(CV_PARVAR_STIMES+i, (float *)tempVec, 1);
				if (FAILED(hr))
					goto Error_Rtn;

				tempVec.x = curSubParticles->m_ParticleLifeData.DirectionTime[i];
				tempVec.y = curSubParticles->m_ParticleLifeData.ColorXParentTime[i];

				tempVec.z = curSubParticles->m_ParticleLifeData.DirectionTime[i+1] -
					tempVec.x;
				tempVec.w = curSubParticles->m_ParticleLifeData.ColorXParentTime[i+1] -
					tempVec.y;
				//tempVec.x = tempVec.y = tempVec.z = tempVec.w = 0.0f;

				i++;

			}
			while (i < KEYPOINTS-1);

			hr = CEffect_Explosion::m_pD3DDev->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, curSubParticles->m_Index * NUMQUADVERTS, 
				curSubParticles->m_Count * NUMQUADVERTS, curSubParticles->m_Index * NUMQUADINDICES, 
				curSubParticles->m_Count * NUMQUADTRIANGLES);

			if (FAILED(hr))
				goto Error_Rtn;

		}

	}
	return D3D_OK;
Error_Rtn:
	m_last_time = m_delay_time + 1;
	return E_FAIL;
}

//=====================================================================
// Function:	ParseFloatArray
// Description:	parse a series of floats from a string
// Parameters:	parsePos = char *to parse from
//				dest = float * to store values into
//				curParmCount = pointer to dword that gets updated with
//				number of parmeters found in string
//				maxParms = maxiumum number of parameters in Array
// Returns:		S_OK if succeded, else error
//=====================================================================
HRESULT CShaderExplosion::ParseFloatArray(char *parsePos, float *dest, 
										 DWORD *curParmCount, DWORD maxParms)
{
	DWORD sLen;
	char *endPos;
	HRESULT hr;
	float temp;
	DWORD color;

	sLen = strlen(parsePos);
	endPos = parsePos + sLen;

	while ((*curParmCount < maxParms) && (parsePos < endPos))
	{
		// first strip off whitespace if any
		parsePos += strspn(parsePos, " \t");

		// if comment OR EOL skip rest of line
		if (((*parsePos == '/') && (*(parsePos+1) == '/')) || (*parsePos == '\n'))
		{
			return S_OK;
		}

		// check if encoded value in DWORD
		if ((*parsePos == '0') && ((*(parsePos+1) == 'x') || (*(parsePos+1) == 'X')))
		{
			// scan hexidecimal numbers
			hr = sscanf(parsePos, "%x", &color);
			if (!hr)
			{
				return ERROR_BAD_FORMAT;
			}

			// make sure there is room in the output buffer
			if ((*curParmCount + 4) > maxParms)
			{
				return ERROR_INSUFFICIENT_BUFFER;
			}


			// store individual components as floats 0.0<->1.0
			*dest++ = (float)((color & 0xff000000) >> 24) / 255.0f;
			*dest++ = (float)((color & 0xff0000) >> 16) / 255.0f;
			*dest++ = (float)((color & 0xff00) >> 8) / 255.0f;
			*dest++ = (float)((color & 0xff) >> 0) / 255.0f;
			(*curParmCount) += 4;
		}
		else
		{
			// scan a floating point value.
			hr = sscanf(parsePos, "%f", &temp);
			if (!hr)
			{
				return ERROR_BAD_FORMAT;
			}

			*dest++ = temp;
			(*curParmCount)++;
		}

		parsePos += strcspn(parsePos, ",\n/");
		if (*parsePos == ',')
		{
			parsePos++;
		}
	}

	return S_OK;
}

//=====================================================================
// Function:	LoadExplosion
// Description:	Load particle from text file
// Parameters:	filename = name of particle file to load
//				outEmitter pointer to receive pointer to PARTICLES structure
// Returns:		S_OK if draw succeded
//=====================================================================
HRESULT CShaderExplosion::LoadExplosion(BYTE iEffectNo, DWORD constantIndex, bool pushFromList)
{
	FILE *tFile;
	char line[MAX_INPUT_LINE];
	char errStr[256];
	char *parsePos;
	DWORD sLen;
	PARSESTATES curState;
	PARSESTATES nextState;
	char curName[MAX_NAME];
	DWORD curLine;
	DWORD curParmCount=0;
	DWORD childCount;
	DWORD curChildIndex;
	PARENTPARTICLEPARMS tempParentParms;
	CHILDPARTICLEPARMS tempChildParms;
	PARTICLELIFEVARS tempLifeVars;
	CHILDPARTICLEPARMS tempVars;
	char textureName[_MAX_PATH];
	HRESULT hr;
	DWORD childSections=0;
	DWORD numEntries;
	DWORD i;
	PARSETABLE *validKeyTable;
	PARTICLES *emitter;
	CTexture *pTexture;
	char *buffer;

	if ( m_bLoadExplosion )
	{
		ASSERT(!m_bLoadExplosion);
		DeleteParticleEmitter(m_explosionsEmitter, false);
	}
	m_curchildCount = 0;

	char szFileName[64];
	sprintf(szFileName, "Data\\Effect\\Explosion\\explosion.%d", iEffectNo);

#if defined(MODELVIEW) && defined(_DEBUG)
	char szSourceName[64];
	sprintf(szSourceName, "Effect\\Effect_Explosion\\explosion.%d.txt", iEffectNo);
	FILE *fp = fopen(szSourceName, "rb");
	if(fp)
	{
		fclose( fp);
		EncodeFile( szSourceName, szFileName);
	}
#endif

	tFile = fopen(szFileName, "rb");

	if (tFile == NULL)
	{
		return ERROR_FILE_NOT_FOUND;
	}

	char* m_pBegin=0;
	char* m_pEnd=0;
	// Decode
	{
		fseek(tFile, 0, SEEK_END);
		int size = ftell(tFile);
		buffer = (char *) _alloca(size);

		rewind(tFile);
		fread(buffer, 1, size, tFile);
		fclose(tFile);
		tFile = 0;
		Decode( 4, ( BYTE*)buffer, size);
		m_pBegin = buffer;
		m_pEnd = buffer + size;
	}

	{
		XSystem::SetPath(0, "");
	}

	curState = NONE;
	nextState = NONE;
	curLine = 0;

//	// go until end of file
//	while (!feof(tFile))
//	{
//		if (fgets(line, MAX_INPUT_LINE, tFile) == NULL)
//		{
//			if (feof(tFile))
//				break;
//			return ferror(tFile);
//		}

	while(m_pBegin < m_pEnd)
	{
		char * szFind = strchr(m_pBegin, '\n');
		int size;
		if ( szFind == NULL )
			szFind = m_pEnd-1;

		if ( szFind-m_pBegin < MAX_INPUT_LINE-1 )
			size = szFind-m_pBegin+1;
		else
			size = MAX_INPUT_LINE-1;

		strncpy(line, m_pBegin, size);
		*(line+size) = '\0';
		m_pBegin += size;

		curLine++;
		sLen = strlen(line);

		// strip off leading spaces.
		parsePos = line + strspn(line, " \t");

		// check if comment/ blank line
		if (((*parsePos == '/') && (*(parsePos+1) == '/')) || (*parsePos == '\n') || (*parsePos == '\r'))
			continue;

		// now make a keyword out of this
		switch (curState)
		{
		case DONE:
			break;

		case NONE:
		case CHILDNAME:
			childSections = 0;
			sLen = strcspn(parsePos, " \t\n\r");
			// after open brace, we should be getting parents parameters
			if (curState == NONE)
			{
				nextState = PARENTKEYWORD;
			}
			else
			{
				nextState = CHILDKEYWORD;
			}
			
			curState = OPENBRACE;
			if (sLen > MAX_NAME-1)
			{
				sLen = MAX_NAME-1;
			}
			strncpy(curName, parsePos, sLen);
			curName[sLen] = '\0';
			break;

		case PARENTKEYWORD:
		case CHILDKEYWORD:
			if (curState == PARENTKEYWORD)
			{
				validKeyTable = gParentKeyTable;
				numEntries = NUM_PARENT_KEYS;
			}
			else
			{
				validKeyTable = gChildKeyTable;
				numEntries = NUM_CHILD_KEYS;
			}

			nextState = curState;
			for (i=0; i< numEntries; i++)
			{
				sLen = strlen(validKeyTable->name);
				// check for keyword match
				if (!strnicmp(parsePos, validKeyTable->name, sLen))
				{
					nextState = validKeyTable->nextState;
					break;
				}
				validKeyTable++;
			}

			if (nextState == curState)
			{
				sprintf(errStr, "%s was not expected inside this block at line %d.\n", parsePos, curLine);
				DMessageBox(NULL, errStr, "Parse Error", MB_OK);
				//fclose(tFile);
				return ERROR_INVALID_BLOCK;
			}
			else if (curState == CHILDKEYWORD)
			{
				if (childSections & nextState)
				{
					sprintf(errStr, "More than one %s keyword section was found at line %d.\n", 
								validKeyTable->name, curLine);
					DMessageBox(NULL, errStr, "Parse Error", MB_OK);
					//fclose(tFile);
					return ERROR_INVALID_BLOCK;

				}

				childSections |= nextState;
			}


			curState = OPENBRACE;
			curParmCount = 0;
			break;

		case PARENTPARMS:
			sLen = 1;

			if (curParmCount == 0)
			{
				if (!sscanf(parsePos, "%d", &childCount) || (childCount == 0))
				{
					sprintf(errStr, "Child count cannot be zero or there was a parse error at line %d.\n", curLine);
					DMessageBox(NULL, errStr, "Parse Error", MB_OK);
					//fclose(tFile);
					return ERROR_BAD_FORMAT;
				}
				curChildIndex = 0;
				curParmCount++;

				parsePos += strcspn(parsePos, ",\n/");
				if (*parsePos != ',')
				{
					sLen = 0;
				}
				else
				{
					parsePos++;
				}
			}

			if (sLen != 0)
			{
				// parse floats into array
				hr = ParseFloatArray(parsePos, ((float *)&tempParentParms)+(curParmCount-1), 
								&curParmCount, NUM_PARENTPARTICLEPARMS+1);
				if (FAILED(hr))
				{
					sprintf(errStr, "Parse error at line %d, not enough parameters?.\n", curLine);
					DMessageBox(NULL, errStr, "Parse Error", MB_OK);
					//fclose(tFile);
					return hr;
				}
			}

			if (curParmCount == NUM_PARENTPARTICLEPARMS+1)
			{
				if ( pushFromList == false )
				{
					ASSERT(MAX_EXPLOSION_CHILD_COUNT>=childCount);
					m_curchildCount = childCount;
					m_curParentParms = tempParentParms;
				}
				emitter = CreateParticleEmitter((DWORD)(childCount * tempParentParms.maxParticles), &tempParentParms, pushFromList);
				if (emitter == NULL)
				{
					//fclose(tFile);
					return ERROR_NOT_ENOUGH_MEMORY;
				}
				curState = CHILDNAME;
			}


			break;
	
		case CHILDPARMS:
			sLen = 1;
			if (curParmCount == 0)
			{
				if (*parsePos == '"' || *parsePos == '\'')
				{
					parsePos++;
				}
				else
				{
					sprintf(errStr, "Didn't find texture name or \" at line %d.\n", curLine);
					DMessageBox(NULL, errStr, "Parse Error", MB_OK);
					//fclose(tFile);
					return ERROR_BAD_FORMAT;
				}

				sLen = strcspn(parsePos, "\"\' \t,\n/");
				if (sLen > 0)
				{
					strncpy(textureName, parsePos, sLen);
					textureName[sLen] = '\0';
				}

				curParmCount++;

				parsePos += strcspn(parsePos, ",\n/");
				if (*parsePos != ',')
				{
					sLen = 0;
				}
				else
				{
					parsePos++;
				}
			}

			if (sLen != 0)
			{
				// parse floats into array
				hr = ParseFloatArray(parsePos, ((float *)&tempChildParms)+(curParmCount-1), 
								&curParmCount, NUM_CHILDPARTICLEPARMS+1);
				if (FAILED(hr))
				{
					sprintf(errStr, "Parse error at line %d, not enough parameters?.\n", curLine);
					DMessageBox(NULL, errStr, "Parse Error", MB_OK);
					//fclose(tFile);
					return hr;
				}
			}

			if (curParmCount == NUM_CHILDPARTICLEPARMS+1)
			{
				if ((childSections & CHILD_KEY_MASK) == CHILD_KEY_MASK)
				{
					nextState = EXITCHILD;
				}
				else
				{
					nextState = CHILDKEYWORD;

				}
				curState = CLOSEDBRACE;
			}

			break;

		case CHILDVARS:
			// parse floats into array
			hr = ParseFloatArray(parsePos, ((float *)&tempVars)+curParmCount, 
								&curParmCount, NUM_CHILDPARTICLEPARMS);
			if (FAILED(hr))
			{
				sprintf(errStr, "Parse error at or near %s at line %d.\n", parsePos, curLine);
				DMessageBox(NULL, errStr, "Parse Error", MB_OK);
				//fclose(tFile);
				return hr;
			}

			if (curParmCount == NUM_CHILDPARTICLEPARMS)
			{
				if ((childSections & CHILD_KEY_MASK) == CHILD_KEY_MASK)
				{
					nextState = EXITCHILD;
				}
				else
				{
					nextState = CHILDKEYWORD;

				}
				curState = CLOSEDBRACE;
			}

			break;

		case CHILDLIFEPARMS:
			// parse floats into array
			hr = ParseFloatArray(parsePos, ((float *)&tempLifeVars)+curParmCount, 
									&curParmCount, NUM_PARTICLELIFEVARS);
			if (FAILED(hr))
			{
				sprintf(errStr, "Parse error at or near %s at line %d.\n", parsePos, curLine);
				DMessageBox(NULL, errStr, "Parse Error", MB_OK);
				//fclose(tFile);
				return hr;
			}

			if (curParmCount == NUM_PARTICLELIFEVARS)
			{
				if ((childSections & CHILD_KEY_MASK) == CHILD_KEY_MASK)
				{
					nextState = EXITCHILD;
				}
				else
				{
					nextState = CHILDKEYWORD;

				}
				curState = CLOSEDBRACE;
			}
			break;

		case OPENBRACE:
			if (*parsePos != '{')
			{
				sprintf(errStr, "{ was expected at line %d.\n", curLine);
				DMessageBox(NULL, errStr, "Parse Error", MB_OK);
				//fclose(tFile);
				return ERROR_INVALID_BLOCK;
			}
			curState = nextState;
			nextState = NONE;
			break;

		case EXITCHILD:
			if (*parsePos != '}')
			{
				sprintf(errStr, "} was expected at line %d.\n", curLine);
				DMessageBox(NULL, errStr, "Parse Error", MB_OK);
				//fclose(tFile);
				return ERROR_INVALID_BLOCK;
			}
			childCount--;
			//load texture
			pTexture = NULL;
			if (textureName != NULL)
			{
				m_curTextureName[curChildIndex] = textureName;
				pTexture = CTexture::Load(textureName, 0);
				//hr = D3DXCreateTextureFromFile(CEffect_Explosion::m_pD3DDev, textureName, &pTexture );
				//if (FAILED(hr))
				//{
					//char Buff[256];
					//D3DXGetErrorString(hr, &Buff[0], 255);
					//sprintf(errStr, "Error loading texture from file\nD3DError: %d\n%s", hr, Buff);
					//MessageBox(NULL, errStr, "Load Error", MB_OK);
				//}
			}
			else
				m_curTextureName[curChildIndex]="";

#ifdef DEBUGCREATEONEPARTICLE
			if (curChildIndex == 2)
			{
				hr = CreateParticleInstance(emitter, &tempChildParms, &tempVars, &tempLifeVars,
													constantIndex, pTexture);
			}
#else
			hr = CreateParticleInstance(emitter, &tempChildParms, &tempVars, &tempLifeVars,
												constantIndex, pTexture);
#endif

			if ( pushFromList == false )
			{
				m_curChildParms[curChildIndex] = tempChildParms;
				m_curVars[curChildIndex] = tempVars;
				m_curLifeVars[curChildIndex] = tempLifeVars;
				//m_curTexture[curChildIndex] = pTexture;
				//if ( m_curTexture[curChildIndex] )
				//	m_curTexture[curChildIndex]->AddRef();
			}

			//pTexture->Release(); 
			SAFE_RELEASE(pTexture);
			if (FAILED(hr))
			{
				DeleteParticleEmitter(emitter);
				//fclose(tFile);
				return hr;
			}

			// next child index
			curChildIndex++;

			if (childCount != 0)
			{
				curState = CHILDNAME;
			}
			else
			{
				curState = EXITPARENT;
			}
			break;

		case EXITPARENT:
			if (*parsePos != '}')
			{
				sprintf(errStr, "} was expected at line %d.\n", curLine);
				DMessageBox(NULL, errStr, "Parse Error", MB_OK);
				//fclose(tFile);
				return ERROR_INVALID_BLOCK;
			}
			curState = CLOSEDBRACE;
			nextState = DONE;
			break;

		case CLOSEDBRACE:
			if (*parsePos != '}')
			{
				sprintf(errStr, "} was expected at line %d.\n", curLine);
				DMessageBox(NULL, errStr, "Parse Error", MB_OK);
				//fclose(tFile);
				return ERROR_INVALID_BLOCK;
			}
			curState = nextState;
			nextState = NONE;
			break;
		}

	}

	if ( m_curchildCount < 1 )
	{
		DeleteParticleEmitter(emitter);
		return -1;
	}
	// return emitter particle created.
	m_explosionsEmitter = emitter;

	m_bLoadExplosion = true;
	//fclose(tFile);
	return S_OK;

}

/*
//=====================================================================
// Function:	SetStepMode
// Description:	Sets step mode
// Parameters:	stepMode = true = on, false = off
// Returns:		.
//=====================================================================
void CShaderExplosion::SetStepMode(bool stepMode)
{
	m_StepMode = stepMode;
}
//=====================================================================
// Function:	Step
// Description:	Sets next step time
// Parameters:	emitter = pointer to emitter
//				forward = true, !true = backward
// Returns:		.
//=====================================================================
void CShaderExplosion::Step(PARTICLES *emitter, bool forward)
{
	float time;
	
	time = 1.0f / emitter->m_ParticleParms.frameRate;

	// if enabled, keep adding to step time
	if (m_StepMode)
	{
		if (forward)
		{
			emitter->m_StepTime.millitm += (unsigned short)(fmodf(time, 1.0f) * MILLISPERSECOND);
			if (emitter->m_StepTime.millitm >= MILLISPERSECOND)
			{
 				emitter->m_StepTime.time += emitter->m_StepTime.millitm / MILLISPERSECOND; 
				emitter->m_StepTime.millitm %= MILLISPERSECOND;
			}
			emitter->m_StepTime.time += (DWORD)time;
		}
		else
		{
			if ((emitter->m_StepTime.time > 0) || (emitter->m_StepTime.millitm > 0))
			{
				emitter->m_StepTime.millitm -= (unsigned short)(fmodf(time, 1.0f) * MILLISPERSECOND);
				if (emitter->m_StepTime.millitm < 0)
				{
					emitter->m_StepTime.millitm = -emitter->m_StepTime.millitm;
 					emitter->m_StepTime.time -= (emitter->m_StepTime.millitm / MILLISPERSECOND) + 1; 
					emitter->m_StepTime.millitm = MILLISPERSECOND-(emitter->m_StepTime.millitm % MILLISPERSECOND);
				}
				emitter->m_StepTime.time -= (DWORD)time;
				if (emitter->m_StepTime.time < 0)
				{
					emitter->m_StepTime.time = 0;
					emitter->m_StepTime.time = 0;
				}
			}
		}
	}
}
*/
//=====================================================================
// Function:	Toggle
// Description:	toggle one of the sub particles/off/on
// Parameters:	emitter = pointer to emitter
//				index = subparticle # to toggle
// Returns:		.
//=====================================================================

void CShaderExplosion::Toggle(PARTICLES *emitter, DWORD index, bool bEnable)
{
	DWORD i;
	SUBPARTICLELIST::iterator itSubParticles;
	i = 0;
	for (itSubParticles = emitter->m_Children.begin(); 
			itSubParticles != emitter->m_Children.end(); itSubParticles++)
	{
		if (i == index)
			break;
		i++;
	}

	// not found?
	if (i != index)
	{
		return;
	}

	(*itSubParticles)->m_Enabled = bEnable; //!(*itSubParticles)->m_Enabled;
}


//=====================================================================
// Function:	CloneParticleEmitter
// Description:	clones the particle emitter, but with new variables
// Parameters:	srcEmitter = pointer to emitter source
// Returns:		pointer to new emitter class
//=====================================================================
PARTICLES *CShaderExplosion::CloneParticleEmitter(PARTICLES *srcEmitter)
{
	PARTICLES *destEmitter = new PARTICLES(*srcEmitter);
	SUBPARTICLELIST::iterator itSubParticles;
	return destEmitter;
}
