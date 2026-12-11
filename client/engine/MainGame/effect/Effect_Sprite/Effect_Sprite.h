#ifndef _EFFECT_PARTICLE_H_INCLUDED_
#define _EFFECT_PARTICLE_H_INCLUDED_

#include "../../XSystem.h"

#define MAX_PARTICLE_ENTITIES		4096
#define MAX_PARTICLE_SHADERS		1024
#define MAX_PARTICLE_SHADER_STAGES	32          // 스테이지당 최대 파티클 수
#define MAX_PARTICLE_TRAILS			16          // 트레일 수 스테이지 당1 개씩 이므로 동일
#define MAX_PARTICLE_TRACE			32

#define PARTICLE_EDIT_PATH			"Effect\\Sprite\\"			// 에디터 실행용 데이터 경로
#define PARTICLE_GAME_PATH			"Data\\Effect\\Sprite\\"	// 게임 실행용 데이터 경로

// custom path
typedef enum {
	CUSTOM_PATH_STANDARD,
	CUSTOM_PATH_CONE,
	CUSTOM_PATH_SPHERICAL,
	CUSTOM_PATH_FILES,
	CUSTOM_PATH_HELIX
} prtCustomPath_t;

// distribution
typedef enum {
	DISTRIBUTION_BOX,
	DISTRIBUTION_SPHERE,
	DISTRIBUTION_CYLINDER
} prtDistribution_t;

// direction
typedef enum {
	DIRECTION_CONE,
	DIRECTION_OUTWARD
} prtDirection_t;

// orientation
typedef enum {
	ORIENTATION_VIEW,
	ORIENTATION_VIEW_Y,
	ORIENTATION_AIMED,
	ORIENTATION_AIMED_Y,
	ORIENTATION_X,
	ORIENTATION_Y,
	ORIENTATION_Z
} prtOrientation_t;

// alpha blend options
typedef enum {
	BLENDFUNC_NONE,
	BLENDFUNC_BLEND,
	BLENDFUNC_ADD,
	BLENDFUNC_ADDBLEND,
	BLENDFUNC_MODULATE,
	BLENDFUNC_MODULATE2X
} prtMapBlendFunc_t;

// alpha test options
typedef enum {
	ALPHAFUNC_NONE,
	ALPHAFUNC_GT0,
	ALPHAFUNC_GE128,
	ALPHAFUNC_LT128
} prtMapAlphaFunc_t;

// shader options
typedef enum {
	SHADERFUNC_NONE,
	SHADERFUNC_BUMPENVMAP,
	SHADERFUNC_HEATHAZE
} prtMapShaderFunc_t;

// envelope options
typedef enum {
	ENVELOPE_LINEAR,
	ENVELOPE_SIN,
	ENVELOPE_COS,
	ENVELOPE_INVSIN,
	ENVELOPE_INVCOS,
} envelope_t;

typedef struct envelopeFunc_s {
	float					start;
	float					end;
	float					scale;
	int						func;
} envelopeFunc_t;

// particle shader stage
typedef struct prtShaderStage_s {
	char					textureName[64];
	CTexture *				texture;
	int						shaderFunc;
	float					shaderFuncValue[4];
	int						numFrames;
	int						animFps;

	int						blendFunc;
	int						alphaFunc;	
	
	bool					timeIsInfinite;
	float					time;					// 시간
	float					deadTime;				// 죽어있는 시간
	float					timeOffset;				
	int						count;					// 살아있는 동안 사용할 파티클 개수
	float					bunching;
	int						cycles;					// (time + deadTime) * cycles (0 이면 무한 반복)
	
	int						trails;
	float					trailTime;
	bool					trailCut;
	
	int						distribution;			// box(0), sphere(1), cylinder(2)
	float					distributionValue[4];	// 0: extent(3f),
													// 1: center(3f) + radius(1f), 
													// 2: radius_x(1f) + height(1f) + radius_z(1f)

	int						direction;				// cone(0), outward(1)
	float					directionValue[4];		// 0: angle(1f) + dir(3f), 1: upward bias(1f)

	float					initialAngle;
	bool					hasInitialAngle;
	D3DXVECTOR3				offset;

	int						customPath;				// standard(0), spherical(1), files(2), helix(3)
	float					customPathValue[5];		// 1: radialSpeed(1f) + axialSpeed(1f) + randomSize(1f), 
													// 2: radialSpeed(1f) + axialSpeed(1f) + size(1f), 
													// 3: radialSpeed(1f) + axialSpeed(1f) + size(3f)

	int						orientation;			// 빌보드 타입: view, view_y, aimed, aiemd_y, x, y, z

	float					gravity;				// 중력	
	
	D3DXVECTOR4				color;
	D3DXVECTOR4				fadeColor;
	float					fade;

	envelopeFunc_t			speed;					// 속도 -800 ~ 800
	envelopeFunc_t			rotation;				// 회전 0 ~ 360
	envelopeFunc_t			size;					// 크기 0 ~ 128
	envelopeFunc_t			aspect;					// 비율 0 ~ 128


	bool					flare;
	bool					trace;
	bool					show;

	bool					attached;				// 이펙트 에미터 박스의 개별 매트릭스 설정을 위한 체크 값

	bool					timecheck;				// 타임 시간 변경 시

	float					fRotation_X;			// 이펙트 에미터 박스의 회전 값 ( 파이값 )
	float					fRotation_Y;
	float					fRotation_Z;

	int						nBoxBoneIndex;			// 이펙트 에미터 박스를 본과 연결 시키기 위한 본의 값

	float					fSpindle;				// 이펙트 X Y Z 축의 회전 값

} prtShaderStage_t;

// particle shader
typedef struct prtShader_s {
	int						handle;

	char					name[64];
	char					filename[64];	

	float					depthHack;
	bool					attached;
	float					cullDistance;
	D3DXVECTOR3				v_Viewvalue;
	
	int						numStages;
	prtShaderStage_t		stages[MAX_PARTICLE_SHADER_STAGES];

	struct prtShader_s *	nextHash;
} prtShader_t;

// trail particle
typedef struct prtTrail_s {
	D3DXMATRIX				worldMatrix;
	D3DXVECTOR3				position;
	float					size;
	float					aspect;
	D3DXVECTOR4				color;
	float					angle;
	int						visibleframe;
} prtTrail_t;

// particle
typedef struct particle_s {
	bool					generated;
	bool					alive;
	
	D3DXVECTOR3				direction;
	D3DXVECTOR3				initialPosition;
	D3DXMATRIX				traceMatrix[MAX_PARTICLE_TRACE];
	float					initialAngle;
	int						cycle;
	prtTrail_t				trails[1];
} particle_t;

//------------------------------------------------------------------------------------------------
//
// Particle Shader Manager
//
//------------------------------------------------------------------------------------------------

#define SCRIPTHASH_SIZE		256
#define SHADERHASH_SIZE		256

typedef struct prtScript_s {
	char					filename[64];
	char					name[64];
	char *					ptr;
	struct prtScript_s *	nextHash;
} prtScript_t;

class CParticleShaderManager {
public:
	friend class CParticleEntityManager;

	CParticleShaderManager();

	// 파티클 쉐이더 만들기 / 삭제하기
	prtShader_t *			NewParticleShader(const char *name, const char *filename);
	void					DeleteParticleShader(prtShader_t *shader);

	// 파티클 쉐이더 이름 변경
	void					RenameParticleShader(const char *name, const char *newname);

	// stage 추가/삭제
	void					AddStage(prtShader_t *shader);
	void					DeleteStage(prtShader_t *shader, int stage);
	void					ChangeStage(prtShader_t *shader, int stage, bool bstate);
	void					CopyStage(prtShader_t *shader, int stage);

	// 파티클 쉐이더를 찾아서 리턴한다, 로딩이 안되어 있다면 로딩한다
	prtShader_t *			FindParticleShader(const char *name);

	// 파티클 쉐이더 저장
	void					WriteParticleShader(const char *shaderfilename, const char *savefilename = NULL);
	void					WriteAllParticleShaders();

	// 파티클 스크립트 이름들을 넘겨준다
	int						GetParticleNameList(char *buffer, int bufferSize);

	// 같은 파티클 이름이 있는지 조사
	bool					IsExistParticleName(const char *name);	

	// 에디터용 변수
	prtShader_t *			m_testParticleShader;

	int						m_nSelectStage;

private:
	void					Init();
	void					Shutdown();

	int						NewParticleShaderHandle();
	prtShader_t	*			GenerateParticleShader();	

	int						ScriptHash_Key(const char *name);
	prtScript_t *			ScriptHash_Find(const char *name);
	void					ScriptHash_Add(const char *name, prtScript_t *script);
	void					ScriptHash_Remove(const char *name);

	int						ShaderHash_Key(const char *name);
	prtShader_t *			ShaderHash_Find(const char *name);
	void					ShaderHash_Add(prtShader_t *shader);
	void					ShaderHash_Remove(prtShader_t *shader);

	char *					m_scripts;
	prtScript_t *			m_scriptHash[SCRIPTHASH_SIZE];

	prtShader_t *			m_particleShaders[MAX_PARTICLE_SHADERS];
	prtShader_t *			m_particleShaderHash[SHADERHASH_SIZE];
};

extern CParticleShaderManager	g_particleShaderManager;

//------------------------------------------------------------------------------------------------
//
// Particle Entity Manager
//
//------------------------------------------------------------------------------------------------

// 파티클 개체 (내부적으로만 쓰이고 실제 사용은 integer 형 핸들로만 관리한다)
class CParticleEntity {
public:

    CParticleEntity() 
    { 
        m_bContinued = false;
    }

	// ParticleEntityManager::FrameMove 에서 호출
	void					Process(float elapsedTime);

	int						m_hEntity;
	prtShader_t	*			m_particleShader;
	particle_t *			m_particles[MAX_PARTICLE_SHADER_STAGES];
	bool					m_visible;
	bool					m_autoRemove;

	DWORD					m_targetID;			// GameTarget ID
	bool					m_hasTargetID;
	bool					m_cameraCenter;
	int						m_effectBoneIndex;
	bool					m_useEffectBoneRotation;
	D3DXVECTOR3				m_offset;
	D3DXMATRIXA16			m_matWorld;
	float					m_targetScale;

	int						m_remove;			// 0: alive, 1: removing, 2: removed

	float					m_time;             // 파티클 실행 타입부터 누적 시간
	float					m_removeTime;

	CParticleEntity *		m_prev;
	CParticleEntity	*		m_next;	


    // 파티클 개체가 타켓의 위치 정보와 타켓이 죽어도 이펙트를 재생할지 유무 정보
    bool                    m_bContinued;       // 재생 유무
    D3DXMATRIXA16			m_matContinued;		// 재생시 위치


    // m_time 누적 시간
};

// 파티클 개체를 다발로 관리하는 클래스
class CParticleBundle {
public:
	CParticleBundle() { m_numEntities = 0; }
	~CParticleBundle() { RemoveAll(); }

	void					AddParticle(XObject *object, const char *name, D3DXVECTOR3 &position);
	void					AddParticle(XObject *object, const char *name, D3DXVECTOR3 &position, D3DXMATRIX &rotation
                                        , bool bXModel = false
                                        );
	void					AddParticleToTargetBone(XObject *object, const char *name, DWORD targetID, int effectBoneIndex, 
													bool useEffectBoneRotation, D3DXVECTOR3 &offset
                                                    );


	void					RemoveAll(bool immediate = false);

	int						m_hEntities[16];	// 최대 16개
	int						m_ident[16];		// 같은 파티클 추가를 방지하기 위한 식별값
	int						m_numEntities;
	XObject	*				m_pObject;			// 파티클번들이 속해있는 XObject (속해있는 오브젝트가 보이는지 매프레임 체크한다)

	CParticleBundle *		m_prev;
	CParticleBundle *		m_next;

public:
	// 리스트로 관리, 매프레임 FrameMove 에서 보이지 않는 파티클번들(m_pObject 로 체크)의 파티클개체들은 삭제한다
	static CParticleBundle	m_prtList;

	static void				Init();
	static void				Free();
	static void				FrameMove();
};



class CParticleEntityManager {
public:
	friend class CParticleEntity;
	friend class CParticleBundle;

	CParticleEntityManager();

        
	int						AddParticleToTargetBone(const char *name, 
                                                    DWORD targetID, 
                                                    int effectBoneIndex, 
													bool useEffectBoneRotation, 
                                                    D3DXVECTOR3 &offset, 
                                                    bool autoRemove = true,
                                                    bool bNonstopPlay = false,
                                                    bool continued = false, 
                                                    D3DXMATRIX matContinued = D3DXMATRIX(0.0f, 0.0f, 0.0f, 0.0f,
                                                                                         0.0f, 0.0f, 0.0f, 0.0f,
                                                                                         0.0f, 0.0f, 0.0f, 0.0f,
                                                                                         0.0f, 0.0f, 0.0f, 0.0f)
                                                    );

	// 카메라 중앙에 파티클 개체 생성, 핸들값 리턴
	int						AddParticleToCameraCenter(const char *name, bool autoRemove = true);

	// 지정한 위치와 방향에 파티클 개체 생성, 핸들값 리턴
	int						AddParticle(const char *name, D3DXVECTOR3 &position, D3DXMATRIX &rotation, bool autoRemove = true);

	// 지정한 위치에 파티클 개체 생성, 핸들값 리턴
	int						AddParticle(const char *name, D3DXVECTOR3 &position, bool autoRemove = true);

	// 파티클 개체를 이동
	void					MoveParticle(int hEntity, D3DXVECTOR3 &position);

	// 파티클 개체를 이동과 회전
	void					MoveParticle(int hEntity, D3DXVECTOR3 &position, D3DXMATRIX &rotation);

	// 파티클 개체 삭제 (immediately 가 true 면 바로 삭제, false 면 현재생성된 파티클의 수명이 다할때까지 기다림)
	void					RemoveParticle(int hEntity, bool immediately);

	/**
	 *  파티클 개체 리셋
	 * \date 2008-04-23
	 * \author oen
	 * \param hEntity 리셋 엔티티 핸들
	 * \param *replace 파티클을 변경한다면 변경할 파티클 명
     * \param restart_ 리셋 후 파티클을 다시 플레이 시킬지 유무
	 */
	void					ResetParticle(int hEntity, const char *replace = NULL, bool restart_ = true);

    /**
     *  해당 핸들을 가진 개체의 비저블을 설정
     * \date 2008-04-23
     * \author oen
     * \param hEntity 핸들
     * \param visible_ true : 보임 false : 안보임
     */
    void                    SetVisible(int hEntity, bool visible_);

	// 모든 파티클 개체 리셋 (에디터에서 사용)
	void					ResetAllParticles();       

	// CMyD3DApplication::RenderView 에서 호출 (postRender 는 나중에 따로 렌더링처리가 필요한 경우때문에 (예를 들면 배경화면을 왜곡하는 효과)
	HRESULT					Render(bool postRender);

	// CMyD3DApplication::FrameMove 에서 호출
	void					FrameMove(float elapsedTime);

	// 귀찮은 DX 객체 복구 관리 함수들 :-(
	HRESULT					InitDeviceObjects(IDirect3DDevice9 *pDevice);
	HRESULT					RestoreDeviceObjects();
	HRESULT					InvalidateDeviceObjects();
	HRESULT					DeleteDeviceObjects();
	
#ifdef _TOOL
    // 이펙터들을 정리한다.
    void                    Clear();
#endif



	// 에디터에서 사용하는 변수들
	int						m_hTestParticle;
	D3DXVECTOR3				m_testParticleOffset;
	bool					m_showWireFrame;
	bool					m_freeze;
	bool					m_fixPosition;
	int						m_numDrawParticles;

	bool					m_bTabSelect;				// 첫번째 탭이 선택 되었는지 확인 하기 위한 변수


    // 파티클 객체 접근을 위해 접근영역 변경
    CParticleEntity	*		GetEntityByHandle(int handle);

private:	
	void					Init();

	int						GetNewHandle();	

	int						GetSortedDrawEntities(CParticleEntity **drawEntities);

	void					FlushVertexBuffer(prtShaderStage_t *shader, int vbWriteOffset, int vbWriteSize);



	CParticleEntity *		m_pEntities[MAX_PARTICLE_ENTITIES];
	CParticleEntity *		m_pEntityList;
	int						m_numEntities;
	float					m_fElapsedTime;

	bool					m_bConfirmDevice;
	bool					m_bRestoreDevice;
	bool					m_bSoftware;

	PDIRECT3DDEVICE9		m_pD3DDev;
	PDIRECT3DVERTEXBUFFER9	m_pVertexBuffer;
	PDIRECT3DINDEXBUFFER9	m_pIndexBuffer;	
	PDIRECT3DVERTEXSHADER9	m_pBumpEnvVertexShader;
	PDIRECT3DPIXELSHADER9	m_pBumpEnvPixelShader;
	PDIRECT3DVERTEXSHADER9	m_pHeatHazeMaskVertexShader;
	PDIRECT3DPIXELSHADER9	m_pHeatHazeMaskPixelShader;
	CTexture *				m_pHeatHazeTexture;
};

extern CParticleEntityManager	g_particleEntityManager;

#endif