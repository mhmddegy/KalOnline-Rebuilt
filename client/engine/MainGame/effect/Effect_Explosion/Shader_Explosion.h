/*************************************************************************
Path:  E:\devrel\NV_SDK_4\DX8\NVEffectsBrowser\Effects\Particles
File:  Particles.h

Copyright (C) 1999, 2000 NVIDIA Corporation
This file is provided without support, instruction, or implied warranty of any
kind.  NVIDIA makes no guarantee of its fitness for a particular purpose and is
not liable under any circumstances for any damages or loss whatsoever arising
from the use or inability to use this file or items derived from it.

Comments:


******************************************************************************/

#ifndef SHADEREXPLOSION_H
#define SHADEREXPLOSION_H

using namespace std;

#ifdef	_DEBUG
#undef new
#endif

#include <list>


#include <sys/timeb.h>

#include "Constants.h"
#include "../../XSystem.h"

#define MAXPARTICLES 2000
#define NUMQUADVERTS 4
#define NUMQUADINDICES 6
#define NUMQUADTRIANGLES 2
#define MAX_INPUT_LINE 1024
#define MAX_NAME 256
#define KEYPOINTS 5
#define NUM_PARENTPARTICLEPARMS (sizeof(PARENTPARTICLEPARMS) / sizeof(float))
#define NUM_CHILDPARTICLEPARMS (sizeof(CHILDPARTICLEPARMS) / sizeof(float))
#define NUM_PARTICLELIFEVARS (sizeof(PARTICLELIFEVARS) / sizeof(float))
#define NUM_PARTICLELIFEDATA (sizeof(CONSTANTLIFEDATA) / sizeof(D3DXVECTOR4))
#define FLOAT_TRUE	(1.0f)
#define MILLISPERSECOND (1000)
#define TEXTURESCALE (1.0f/8.0f)

#define INVALID_TIME 0

// this is defined for the maximum value that the XY portion of
// the floating point number will fit in.  i.e. the float will contain
//	6 bits of offset, 12 bits of y, 12 bits of x
//#define MAX_SIZE_VALUE ((float)(4096.0f))

#define MAX_EXPLOSION_CHILD_COUNT 5

typedef	enum 
{
	NONE = 0,
	PARENTKEYWORD = 1,
	PARENTPARMS = 2,
	CHILDNAME = 4,
	CHILDKEYWORD = 8,
	CHILDPARMS = 16,
	CHILDVARS = 32,
	CHILDLIFEPARMS = 64,
	OPENBRACE = 128,
	CLOSEDBRACE = 256,
	EXITPARENT = 512,
	EXITCHILD = 1024,
	DONE = 2048
} PARSESTATES;

#define CHILD_KEY_MASK (CHILDPARMS | CHILDVARS | CHILDLIFEPARMS)

typedef struct tagPARSETABLE
{
	char *name;
	PARSESTATES nextState;
} PARSETABLE;

//  particle vertex data
typedef struct tagPVERTEX
{
	D3DXVECTOR3 StartPosition;		// starting position for particle
	float		Velocity;			// velocity of particle
	D3DXVECTOR3 varDirection;			// direction of particle
	float		Weight;				// weight +. - of particle
	float		Spin;				// spin around camera plane
	float		xOffset;			// x offset from center
	float		yOffset;			// y offset from center
	float		StartTime;			// which time slice to start at
	float		InitAlign;			// Initial texture direction alignment
	float		dummy;				// pad
	D3DXVECTOR2 Texture0;			// texcoord for stage 0
} PVERTEX;

typedef struct tagPARTICLELIFEVARS
{
	float		DirectionTime[KEYPOINTS-1];		// time for lerp keypoints
	float		SpinTime[KEYPOINTS-1];			// spin keys
	float		VelocityTime[KEYPOINTS-1];		// velocity keys (time stamps)
	float		WeightTime[KEYPOINTS-1];		// weight key points
	float		ColorXParentTime[KEYPOINTS-1];	// ARGB, where alpha = transparency value, keys
	D3DXVECTOR4 DirectionKey[KEYPOINTS];			// Direction vector
	D3DXVECTOR4	SpinVelocityWeight[KEYPOINTS];	// spin/velocity/Weight packed values
	D3DXVECTOR4	RGBA[KEYPOINTS];				// ARGB colors
} PARTICLELIFEVARS;

typedef struct tagCONSTANTLIFEDATA
{
	float		DirectionTime[KEYPOINTS-1];		// time for lerp keypoints
	float		SpinTime[KEYPOINTS-1];			// spin keys
	float		VelocityTime[KEYPOINTS-1];		// velocity keys (time stamps)
	float		WeightTime[KEYPOINTS-1];		// weight key points
	float		ColorXParentTime[KEYPOINTS-1];	// ARGB, where alpha = transparency value, keys
	D3DXVECTOR4 DirectionKey[KEYPOINTS];			// Direction vector
	D3DXVECTOR4	SpinABVelocityAB[KEYPOINTS-1];	// Spin in xy v0,acceleration portion of velocity function 
												// in zw. zw in last component in not used.
	D3DXVECTOR4	VelocityCWeightABC[KEYPOINTS-1]; // previous calculation of velocity function in x
												//  Initial weight, gravity and previous weight in yzw
	D3DXVECTOR4	SpinC[KEYPOINTS-1];				// Spin's acceleration, YZW are unused right now
	D3DXVECTOR4	RGBA[KEYPOINTS];
} CONSTANTLIFEDATA;

typedef struct tagPARENTPARTICLEPARMS
{
	float maxParticles;				// maximum particles to create
	float frameRate;				// what frame rate to emit particles at
	float life;						// how many seconds this particle lasts
	float frameKey[KEYPOINTS];	// key points to spread particles per second over
	float numberPerSecond[KEYPOINTS];	// particles per second
	D3DXVECTOR3 basePosition;		// starting position in 3-space
	D3DXVECTOR3 baseDirection;		// initial direction
	float baseVelocity;				// overall velocity
	float baseWeight;
	float baseSpin;
	float baseVisibility;
	float baseStartTime;
	float baseDestBlend;
	float baseShaderNo;


} PARENTPARTICLEPARMS;

typedef struct tagCHILDPARTICLEPARMS
{
	float life;						// how many time slices this particle lasts
	float number;
	D3DXVECTOR3 childPosition;
	D3DXVECTOR3 childDirection;
	float baseVelocity;
	float baseWeight;
	float baseSpin;
	float baseVisibility;
	float alignment;				// whether to align texture map with initial direction
} CHILDPARTICLEPARMS;

typedef struct tagSUBPARTICLES
{
	DWORD m_Index;					// particle index to do draw primitives at.
	DWORD m_Count;					// count of particles to render
	DWORD m_ConstantIndex;			// where to put the constants at DrawPrimitive time
	bool m_Enabled;					// particle is enabled???
	PARTICLELIFEVARS m_ParticleLifeVars; // original variable data in file format
	CONSTANTLIFEDATA m_ParticleLifeData; // particles life integral variables
	CHILDPARTICLEPARMS m_ParticleParms;	// Creation time paramters
	CHILDPARTICLEPARMS m_ParticleVars;	// Variations passed in constant memory
	//LPDIRECT3DTEXTURE9 m_Texture;	// texture pointer
	CTexture * m_pTexture;

} SUBPARTICLES;

// STL class for linked list (child<->child<->child)
typedef list<SUBPARTICLES *> SUBPARTICLELIST;

// now really define the structure that contains the reference to the
// PARTICLELIST pointer.
typedef struct tagPARTICLES
{
	LPDIRECT3DVERTEXBUFFER9	m_pVertexBuffer; // particle system's vertex buffer.
	LPDIRECT3DINDEXBUFFER9	m_pIndexBuffer;	// particle system's index buffer.
	SUBPARTICLELIST m_Children;				// possible children if parent particle
	DWORD m_CurrentIndex;					// number of particle entries available
	DWORD m_MaxParticles;					// total of all children particles that is maximum
	PARENTPARTICLEPARMS m_ParticleParms;	// Creation time paramters
	struct _timeb m_StartTime;				// last time value for particles
	struct _timeb m_StepTime;				// how much to step if in step mode
} PARTICLES;

// STL class for a linked list (PARENT (emitter) <-> PARENT) list
typedef list<PARTICLES *> PARTICLESLIST;

class CShaderExplosion
{
private:
	PARTICLESLIST m_ParticleList;			// linked list of particles

	//bool	m_StepMode;						// wether in step mode or not
public:
	CShaderExplosion();
	~CShaderExplosion();
	CShaderExplosion *  Next;
	D3DXMATRIX			m_Mat_Start;
	D3DXMATRIX*			m_pMat_End;
	D3DXMATRIX			m_Mat_World;
	FLOAT				m_delay_time;
	DWORD				m_TargetID;

	HRESULT LoadExplosion(BYTE iEffectNo, DWORD constantIndex, bool pushFromList = true);
	HRESULT DeleteParticleEmitter(PARTICLES *emitter, bool removeFromList = true);
	HRESULT	SetVertexShaderGlobalConstants();
	HRESULT DrawParticleEmitter();


	PARTICLES *CreateParticleEmitter(DWORD maxParticles, PARENTPARTICLEPARMS *particleParms, bool pushFromList = true);

	//void UpdateParticleTime(float time);
	HRESULT CreateParticleInstance(PARTICLES *emitter, CHILDPARTICLEPARMS *particleParms, 
								CHILDPARTICLEPARMS *particleVars, PARTICLELIFEVARS *particleLifeVars,
								DWORD constantIndex, CTexture *pTexture, bool bEnable = true);

	HRESULT ParseFloatArray(char *parsePos, float *dest, DWORD *curParmCount, DWORD maxParms);
	HRESULT CShaderExplosion::ResetParticle(PARTICLES *emitter, SUBPARTICLES * curSubParticles);

	HRESULT CShaderExplosion::ResetParticleEmitter(PARTICLES *emitter);
	//void SetStepMode(bool stepMode = true);
	//void Step(PARTICLES *emitter, bool forward = true);
	void Toggle(PARTICLES *emitStepter, DWORD index, bool bEnable);
	PARTICLES *CloneParticleEmitter(PARTICLES *srcEmitter);

	HRESULT	FrameMove(FLOAT m_fElapsedTime);
	void	Destroy();
protected:
	FLOAT					m_last_time;

public:
	bool					m_bLoadExplosion;
	PARENTPARTICLEPARMS		m_curParentParms;
	DWORD					m_curchildCount;
	CHILDPARTICLEPARMS		m_curChildParms[MAX_EXPLOSION_CHILD_COUNT];
	CHILDPARTICLEPARMS		m_curVars[MAX_EXPLOSION_CHILD_COUNT];
	PARTICLELIFEVARS		m_curLifeVars[MAX_EXPLOSION_CHILD_COUNT];
	bool					m_curEnable[MAX_EXPLOSION_CHILD_COUNT];
	std::string				m_curTextureName[MAX_EXPLOSION_CHILD_COUNT];

	PARTICLES*				m_explosionsEmitter;

	BYTE					m_iEffectNo;
	D3DXMATRIX *			m_pTargetMatrix;
	D3DXVECTOR3				m_vCalcPosi;

};



#endif