#ifndef _EFFECT_FX_H_INCLUDED_
#define _EFFECT_FX_H_INCLUDED_

#define MAX_FX_ENTITIES			1024
#define MAX_FX_SHADERS			1024
#define MAX_FX_SHADER_STAGES	32

#define FX_EDIT_PATH			"Effect\\Fx\\"			// 에디터 실행용 데이터 경로
#define FX_GAME_PATH			"Data\\Effect\\Fx\\"	// 게임 실행용 데이터 경로

class CEffectAniModel;
class XSound;

// fx shader stage
typedef struct fxShaderStage_s {
	char					particleName[64];
	char					modelName[64];
	char					soundName[64];

	int						effectBoneIndex;	// -1 이면 최상위 행렬 (m_matrix) 을 적용
	bool					useEffectBoneRotation;


	D3DXVECTOR3				offset;
	float					delay;				// 시작 딜레이
	float					duration;			// 지속 시간
	float					rotate;
	int						restart;

	bool					show;
} fxShaderStage_t;

// fx shader
typedef struct fxShader_s {
	int						handle;

	char					name[64];
	char					filename[64];	

#ifndef _SOCKET_TEST
	char					description[1024];
#endif

	int						numStages;
	fxShaderStage_t			stages[MAX_FX_SHADER_STAGES];

#ifdef _TOOL
    // 쉐이더를 삭제 해버리고 갱신 시키므로 해서
    // 파이클이 삭제 되지 않아 누적되는 버그를 수정하기 위해 어쩔 수 없이
    // 삭제된 스테이지 넘버를 가지는 변수 선언!!!
    int                     nDeleteState;
#endif

	struct fxShader_s *		nextHash;
} fxShader_t;

// fx
typedef struct fx_s {
	int						particle;
	CEffectAniModel *		model;
	XSound *				sound;

	bool					generated;
	bool					alive;
	int						cycle;
} fx_t;

//------------------------------------------------------------------------------------------------
//
// Fx Shader Manager
//
//------------------------------------------------------------------------------------------------

#define SCRIPTHASH_SIZE		256
#define SHADERHASH_SIZE		256

typedef struct fxScript_s {
	char					filename[64];
	char					name[64];
	char *					ptr;
	struct fxScript_s *		nextHash;
} fxScript_t;

class CFxShaderManager {
public:
	friend class CFxEntityManager;

	CFxShaderManager();

	// FX 쉐이더 만들기 / 삭제하기
	fxShader_t *			NewFxShader(const char *name, const char *filename);
	void					DeleteFxShader(fxShader_t *shader);

	// stage 추가/삭제
	void					AddStage(fxShader_t *shader);
	void					DeleteStage(fxShader_t *shader, int stage);
	void					CopyStage(fxShader_t *shader, int stage);

	// FX 쉐이더를 찾아서 리턴한다, 로딩이 안되어 있다면 로딩한다
	fxShader_t *			FindFxShader(const char *name);

	// FX 쉐이더 저장
	void					WriteFxShader(const char *shaderfilename, const char *savefilename = NULL);
	void					WriteAllFxShaders();

	// FX 스크립트 이름들을 넘겨준다
	int						GetFxNameList(char *buffer, int bufferSize);

	// 같은 이름이 있는지 조사
	bool					IsExistFxName(const char *name);

	// 에디터용 번수
	fxShader_t *			m_testFxShader;

private:
	void					Init();
	void					Shutdown();

	int						NewFxShaderHandle();
	fxShader_t *			GenerateFxShader();

	int						ScriptHash_Key(const char *name);
	fxScript_t *			ScriptHash_Find(const char *name);
	void					ScriptHash_Add(const char *name, fxScript_t *script);
	void					ScriptHash_Remove(const char *name);

	int						ShaderHash_Key(const char *name);
	fxShader_t *			ShaderHash_Find(const char *name);
	void					ShaderHash_Add(fxShader_t *shader);
	void					ShaderHash_Remove(fxShader_t *shader);

	char *					m_scripts;
	fxScript_t *			m_scriptHash[SCRIPTHASH_SIZE];

	fxShader_t *			m_fxShaders[MAX_FX_SHADERS];
	fxShader_t *			m_fxShaderHash[SHADERHASH_SIZE];
};

extern CFxShaderManager		g_fxShaderManager;

//------------------------------------------------------------------------------------------------
//
// Fx Entity Manager
//
//------------------------------------------------------------------------------------------------

// FX 개체 (내부적으로만 쓰이고 실제 사용은 integer 형 핸들로만 한다)
class CFxEntity {
public:
    CFxEntity() { m_bContinued = false; }

	// FxEntityManager::FrameMove 에서 호출
	void					Process(float frametime);

	int						m_hEntity;
	bool					m_autoRemove;
	fxShader_t *			m_fxShader;
	float					m_time;
	int						m_remove;	// 0: alive, 1: removing, 2: removed

	D3DXMATRIX				m_matWorld;

	DWORD					m_targetID;
	bool					m_hasTargetID;
	bool					m_cameraCenter;	
	
	fx_t					m_fx[MAX_FX_SHADER_STAGES];	

	CFxEntity *				m_prev;
	CFxEntity *				m_next;	

    // #0003 2-2 이펙트 타켓이 사라져도 계속 이펙트를 사용할지 설정 변수    
    bool                    m_bContinued;           // 계속유무
    D3DXMATRIX				m_matTarget;            // 계속할 타켓 행렬(위치를 위해)

};

// FX 개체를 다발로 관리하는 클래스
class CFxBundle {
public:
	CFxBundle() { m_numEntities = 0; }
	~CFxBundle() { RemoveAll(); }

	void					AddFx(const char *name, D3DXVECTOR3 &position);

	/**
	 *  FX 파티클을 타켓에 붙인다. (자세한 설정은 내부적으로 다되어있다)
	 * \param *name FX 파티클 명
	 * \param targetID 타켓id
	 * \return FX 파티클 구분자
	 */
	int					    AddFxToTarget(const char *name, DWORD targetID);
	void					RemoveAll();

	int						m_hEntities[16];	// 최대 16개
	int						m_ident[16];		// 같은 FX 추가를 방지하기 위한 식별값
	int						m_numEntities;
};

class CFxEntityManager {
public:
	friend class CFxEntity;
	friend class CFxBundle;

	CFxEntityManager();

	void					Init();
	void					Shutdown();
	
	// CMyD3DApplication::FrameMove 에서 호출
	void					FrameMove(float time);

	// CMyD3DApplication::RenderView() 에서 호출
	void					Render();
	
    /**
    *  몹이나 캐릭터에 FXEntity를 추가하는 함수
    * \param *name 캐릭터 명
    * \param targetID 타켓ID
    * \param autoRemove 삭제를 자동으로 실행 유무
    * \param continued 이펙트의 타켓몹이 사라져도 계속 이펙트를 재생할지 유무
    * \param nForced 강제성(forced) 
    *                0 이하 : 강제로 루프(1번 루프 속성을 강제로 연속 하도록 할 때 사용)
    *                0      : 기본값
    *                0이상  : 해당 시간 동안만 제생되도록 강제
    * \return 
    */
	int						AddFxToTarget(const char *name, DWORD targetID, bool autoRemove = true, bool continued = false);

	// 카메라 중심에 FX 개체 생성
	int						AddFxToCameraCenter(const char *name, bool autoRemove = true);

	// 지정한 위치에 FX 개체 생성
	int						AddFx(const char *name, const D3DXVECTOR3 &position, bool autoRemove = true
                                 );

    // FX 개체 삭제
    void					RemoveFx(int hEntity);


	// FX 개체 리셋 (에디터에서 사용)
	void					ResetFx(int hEntity, const char *replace = NULL);	

    // 해당 엔티티가 유효한지 검사
    bool                    IsFx(int handle_);

	// 에디터에서 사용하는 변수
	int						m_hTestFx;


#ifdef _TOOL
    // 이펙터들을 정리한다.
    void                    Clear();
#endif

private:
	int						GetNewHandle();
	CFxEntity *				GetEntityByHandle(int handle);

	CFxEntity *				m_pEntities[MAX_FX_ENTITIES];
	CFxEntity *				m_pEntityList;
	int						m_numEntities;

	float					m_fElapsedTime;	
};

extern CFxEntityManager		g_fxEntityManager;

#endif