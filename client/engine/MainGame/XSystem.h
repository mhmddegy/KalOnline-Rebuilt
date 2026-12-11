#ifndef __TEXTURE_H__INCLUDED_
#define __TEXTURE_H__INCLUDED_

#pragma once
#define VB_SIZE (8192*12)

#define DEF_CANNONFLOORTEXTURE_KENSHIN_2006_02_09	//대포상태에서의 택스쳐


#include "Link.h"
#include "Utility.h"
#include "XFile.h"
#include "ModelHeader.h"
#include "KGameSys.h"

class CD3DFont;
class CResource;
class CTexture;
class XObject;

//@ callee 피호출 함수
//@ caller   호출 함수

class XCallee
{
public:
    
    virtual ~XCallee() {}

	typedef	void (XCallee::*FUNCTION)();

	virtual	char *GetType();
};

class XMessage : public XCallee
{
public:
	enum { INVALID = 0xffffffff, OK = 0, FAIL = 1, MASK = 0xfffffffe };
	typedef	void (XMessage::*FUNCTION)();
	FUNCTION m_pFunction;

	XMessage() { m_pFunction = 0; }
	void	FgPostMessage(FUNCTION function, DWORD dwPriority = 0);
	void	BgPostMessage(FUNCTION function, DWORD dwPriority = 0);
	void	FgAddTimer(FUNCTION function, DWORD dwTime);
	void	BgAddTimer(FUNCTION function, DWORD dwTime);
	BOOL	FgCancelTimer();
	BOOL	BgCancelTimer();
	void	SetStatus(DWORD dwStatus);
	DWORD	GetStatus() { return *(DWORD *)&m_pFunction; }
	void	WaitMessage();
	virtual void	RaisePriority(DWORD dwPriority);

};

class XPriorityMessage : public XMessage
{
public:
	DWORD	m_dwPriority;

	XPriorityMessage() { m_dwPriority = 0; }
	DWORD	GetPriority() { return m_dwPriority; }
	void	SetPriority(DWORD dwPriority) { m_dwPriority = dwPriority; }
	void	FgPostMessage(FUNCTION function);
	void	BgPostMessage(FUNCTION function);
	void	SetStatus(DWORD dwStatus);
	virtual void	RaisePriority(DWORD dwPriority);
};

class XCaller
{
public:
	XCaller() { Clear(); }
	void	Clear() { m_pOwner = 0; }
	void	Call() { if (m_pOwner) (m_pOwner ->* m_pFunction)(); }
	void	Set(XCallee *pOwner, XCallee::FUNCTION pFunction) { m_pOwner = pOwner; m_pFunction = pFunction; }

	XCallee	*m_pOwner;
	XCallee::FUNCTION m_pFunction;
};

class XEventList
{
public:
	XEventList() { m_link.Initialize(); }
	void	FireEvent();
	BOOL	Empty() { return m_link.Empty(); }

	CLink	m_link;
};

class	XEvent
{
public:
	XEvent() { m_link.Initialize(); }
	~XEvent() { RemoveEvent(); }
	void	Initialize() { m_link.Initialize(); }
	void	Clear() { RemoveEvent(); }
	void	AddEvent(XCallee *pOwner, XCallee::FUNCTION pFunction, XEventList *pEventList);
	void	RemoveEvent();
	BOOL	Empty() { return m_link.Empty(); }

	CLink	m_link;
	XCallee*	m_pOwner;
	XCallee::FUNCTION	m_pFunction;
};

class XSystem : public XMessage
{
public:
	enum { CACHE_SIZE = 64 };
	enum { SHADOW_SIZE = 128 };
	enum { PATH_COUNT = 3 };
	enum { CHAR_HEIGHT = 12 };
#if defined( MODELVIEW)
	enum { NAME_SIZE=MAX_PATH };
#else
	enum { NAME_SIZE=63 };
#endif
	enum { P_FAR, P_NEAR, P_LEFT, P_RIGHT, P_UP, P_DOWN, P_SHADOW_L, P_SHADOW_R, P_SHADOW_B, P_SHADOW_T};
	enum { 
		RESET_RENDER = 1,
		SET_CAMERA = 2,
		SET_CENTER = 4,
		SET_TERRAIN = 8,
		USE_GLOBAL_LIGHT = 0x10,
		USE_PARENT_LIGHT = 0x20,
		EDIT_MODE	= 0x40,
		LM_HIDE = 0x80,
		TEXTURE_HIDE = 0x100,
		EDITMAP_MODE = 0x200,
		EDITEFFECT_MODE = 0x400,
		CORRUPT = 0x800,
	};


	static D3DXPLANE	m_vPlaneView[6];
	static D3DXPLANE	m_vPlaneWorld[10];
	static D3DXPLANE	m_vPlaneIndoor[6]; // 인던 오브젝트용;;;
	static D3DXMATRIXA16	m_mView;
	static D3DXMATRIXA16	m_mViewInv;
	static D3DXMATRIXA16	m_mViewProj;
	static D3DXMATRIXA16	m_mViewProjTrans;
	static D3DXMATRIXA16	m_mViewProjInvTrans;
	static D3DXMATRIXA16	m_mProj;
	static D3DXMATRIXA16	m_mProjTrans;
	static D3DXVECTOR3	m_vCamera;
	static D3DXVECTOR3	m_vCenter;
#ifndef	_SOCKET_TEST
	static D3DXVECTOR3  m_vExtent;
#endif
	static D3DXVECTOR3	m_vNear;
	static D3DXVECTOR3	m_vFar;
	static D3DXVECTOR3	m_vLightWorld;
	static D3DXVECTOR3	m_vLightView;
	static D3DXMATRIXA16 m_mLightView;
	static D3DXVECTOR3 m_vWorldNLT;
	static D3DXVECTOR3 m_vWorldNRT;
	static D3DXVECTOR3 m_vWorldNLB;
	static D3DXVECTOR3 m_vWorldNRB;
	static D3DMATERIAL9	m_material;
	static float m_fFovy;
	static float m_fAspect;
	static DWORD m_dwFlags;
	static int	m_nWireFrame;
	static DWORD	m_dwTimeDiff;
	static void AdvanceFrameTime(float elapsedSeconds);
	static float	m_fShadowDistance;
	//init
	static BOOL	m_bInit;
	//angles
	static float m_fYaw;
	static float m_fPitch;
	static float m_fZoom;


	static int		m_originPatchX;
	static int		m_originPatchY;

	static int		m_nResource;
	static int		m_nCache;
	static	CLink	m_linkCache;
	static int		m_nFrameNumber;
	static int		m_nRenderNumber;
	static D3DXMATRIXA16 m_mIdentity;
	static D3DXVECTOR3	*m_pVertex;
	static D3DXVECTOR3	*m_pVertexBegin;
	static D3DXVECTOR3	*m_pVertexEnd;
	static	int VertexSize[VT_END];
	static	D3DVERTEXBLENDFLAGS	VertexBlendFlags[VT_END];
	static	LPDIRECT3DVERTEXSHADER9	VertexShader[VT_END];
	static	LPDIRECT3DVERTEXSHADER9	VertexShaderSpecular[VT_END];
	static	IDirect3DVertexDeclaration9 *VertexDeclFixed[VT_END];
	static	IDirect3DVertexDeclaration9 *VertexDeclVS[VT_END];
	static LPDIRECT3DTEXTURE9	m_pShadow;
	static LPDIRECT3DVERTEXSHADER9 m_pShadowVShader[VT_END];
	
	static float				m_fogMaxEnd;
	static float				m_fogEnd;
	static float				m_fogDensity;
	static DWORD				m_fogColor;
	
	static CTexture *			m_pTexture_Decal;
	static CTexture *			m_pTexture_Decal_SkillEX;
	static CTexture *			m_pTexture_SimpleShadow;

#ifdef DEF_CANNONFLOORTEXTURE_KENSHIN_2006_02_09	//대포상태에서의 택스쳐
	static CTexture *			m_pTexture_Decal_Cannon;
#endif


	static IDirect3DTexture9 *	m_decalTexture;
	static D3DXVECTOR3			m_decalOrigin;
	static D3DXVECTOR3			m_decalExtent;
	static bool					m_decalAdd;
	static bool					m_pointSample;

	//is this point in the view frusturm
	static bool IsVectorIn(const D3DXVECTOR3 &vec);

	//is this sphere intersects the frusturm :?
	//returns 0 if completely out 1 if intersects and 2 if fully in..
	static BYTE IsSphereIn(const D3DXVECTOR3 &center,float radius);

	//same as sphere in but compute sqared distance and accepst a squared radius
	static BYTE IsSphereInSQ(const D3DXVECTOR3 &center,float sqradius);

	//comptes intersection of cylinder to the view frusturm for up oriented cylinder
	static int IsCapsuleUpIn(const D3DXVECTOR3 &center, float height, float radius, int flag);
	static int IsCapsuleUpInShadow(const D3DXVECTOR3 &center, float height, float radius, int flag);
	static BOOL IsBoxIn(const D3DXVECTOR3 &center, const D3DXVECTOR3 &extent);
	static int IsBoxIn(const D3DXVECTOR3 &center, const D3DXVECTOR3 &extent, int flag);
	static int IsBoxIn(const D3DXVECTOR3 &center, const D3DXVECTOR3 &extent, const D3DXMATRIX &matrix, int flag);
	static int IsBoxInShadow(const D3DXVECTOR3 &center, const D3DXVECTOR3 &extent, int flag);
	static int IsBoxInShadow(const D3DXVECTOR3 &center, const D3DXVECTOR3 &extent, const D3DXMATRIX &matrix, int flag);
	static int IsCapsuleUpIn(const D3DXVECTOR3 &center, float radius, int flag);
	static int	IsCircleUpIn(float x, float z, float radius, int flag);

	static void SetProjection(const D3DXMATRIX &mProjection, FLOAT fovy, FLOAT Aspect, FLOAT zn, FLOAT zf); 
	static void SetViewTransform(D3DXMATRIX &mtx);
	static void SetCenter(const D3DXVECTOR3 &vCenter);
	static void	SetShadowDistance(float fShadowDistance);
	static void	SetLightDirection(const D3DXVECTOR3 &vDirection);
	static void SetMaterial(const D3DMATERIAL9 &material) 
	{ 
		m_material = material; 
	} 
	static void	SetGlobalLight();

	static void		ComputeFogValue(const D3DXVECTOR3 &v);
	static void		SetFog();


	static void		AddRef() { ++m_nResource; }
	static void		Release() { if (--m_nResource == 0) Destroy(); }
	static void		Destroy();
	static void		WaitLoading();
	static void		LockVertex();
	static void		UnlockVertex();
	static	HRESULT LoadAndCreateVertexShader( LPCSTR strFileName, LPDIRECT3DVERTEXSHADER9 *pHandleVS);
	static void		OnCreateShadow();
	static void		OnResetShadow();
	static void		OnLostShadow();
	static void		OnDestroyShadow();
	static void		ResetShadow();
	static void		RenderShadow();
	static void		DrawShadow(XObject *obj);
	static void		DrawDecal(const D3DXVECTOR3 &org, float size, LPDIRECT3DTEXTURE9 texture, bool add = false, bool pointSample = false);
	static void		DrawDecal();
	static void		RenderDecal(const D3DXVECTOR3 &org, float size, LPDIRECT3DTEXTURE9 texture, bool add = false, bool pointSample = false);


	static void		RenderDecal(XObject *obj);
	static IDirect3DDevice9* m_pDevice;
	static IDirect3DBaseTexture9 *m_pDecal;
	static D3DCAPS9	m_caps;	
	static DWORD	m_dwOSVersion;
	static HFONT	m_hFont;
	static	float	m_fFPS;
	static	CD3DFont*   m_pFont;          // Font for drawing text
	static	ID3DXFont* m_pFontUI; // UI에서 쓸 급하게..

	static D3DZBUFFERTYPE	m_nZBuffer;
	static BOOL	m_bLowest;
	static LPDIRECT3DVERTEXBUFFER9 m_pVB;
	static LPDIRECT3DVERTEXBUFFER9 m_pSW_VB;
	static unsigned m_nBgThreadId;
	static char  m_szPaths[ PATH_COUNT][ NAME_SIZE + 1];
	static CResource *Find(LPCSTR szName, DWORD dwFlags, int nHash);
	static void InitDevice(IDirect3DDevice9* pDevice);
	static void	DeleteDevice();
	static BOOL	RestoreDevice();
	static void	InvalidateDevice();
	static unsigned __stdcall ThreadProc(void *);
	static int GetHash(LPCSTR szName);
	static void SetState();
	static void ResetAllTextureLOD();
//#ifdef DEF_CANNON_ANGLE_KENSHIN_2006_01_24  //대포 시스템
	static void DrawColorLine(KGameSys::P3CVERTEX SData0, KGameSys::P3CVERTEX SData1);
//#endif

	static IDirect3DSurface9 *m_pBackBufferRTSurface;
	static IDirect3DSurface9 *m_pBackBufferDSSurface;

	static const char* GetPath( int order) { 
		ASSERT( 0 <= order && order < PATH_COUNT);
		return m_szPaths[ order];
	}
	static void SetPath( int order, const char* _path) {
		ASSERT( 0 <= order && order < PATH_COUNT);
		ASSERT( strlen( _path) <= NAME_SIZE);
		strcpy( m_szPaths[ order], _path);
	}
	static void	ProcessMessage();
	inline static BOOL IsBackground() { return (GetCurrentThreadId() == m_nBgThreadId); }
	inline static BOOL CanVolumeMap() { return (m_caps.TextureCaps & D3DPTEXTURECAPS_VOLUMEMAP); }

    /**
     *  인코더 된 bmp 파일을 디코더 하여 읽어 들인다.
     * \param pd3dDevice d3d 디바이스
     * \param filename 파일 이름
     * \param ppTexture d3d 텍스처 
     * \param bUseTransparency bmp 기본 알파 사용 유무
     * \param TransparencyColor bmp 알파 사용시 알파 값
     * \return 
     */
    static bool LoadTexture(LPDIRECT3DDEVICE9 pd3dDevice, 
                            char* filename, 
                            LPDIRECT3DTEXTURE9* ppTexture,
                            bool bUseTransparency, 
                            D3DCOLOR TransparencyColor);

    static HRESULT D3DUtil_CreateTexture2( LPDIRECT3DDEVICE9 pd3dDevice, CHAR* strTexture,
                                           LPDIRECT3DTEXTURE9* ppTexture, D3DFORMAT d3dFormat, D3DCOLOR colorKey,
                                           int width_ = D3DX_DEFAULT,
                                           int height_ = D3DX_DEFAULT,
                                           int mipLevels_ = D3DX_DEFAULT);
#ifdef _DEBUG
	static LPD3DXMESH m_pBox;
	static void DrawAxis( D3DXVECTOR3* pWorld);
	static CTexture*	m_pSample;
#endif
	static CTexture*	m_pWhite;

	void	OnTimeout();
};

class CResource : public XPriorityMessage
{
public:

	enum {
		NO_CACHE = 0x10000,
	};

	CLink m_link;
	CLink	m_linkCache;
	int	m_nHash;
	int	m_nRef;
	DWORD	m_dwFlags;
	char	m_szName[XSystem::NAME_SIZE+1];

	void	AddRef() { m_nRef++; }
	void	Release() { if (--m_nRef == 0) OnFinalRelease(); }
	void	Create(LPCSTR szName, DWORD dwFlags, int nHash);
	CResource*	Wait();
	void	Clear();
	void	OnFinalRelease();
	virtual void Destroy() = 0;
	virtual void ResetLOD(){}

};

class CResourceFile : public CResource
{
public:
	XFileEx					m_file;
	XEventList				m_xEventList;

	BOOL	Create(LPCSTR szPath, DWORD dwFlags, DWORD nHash, DWORD dwPriority);
	virtual		BOOL	OnCreate() = 0;

	void	OnRead();
	void	OnLoad();
	void	OnFail();
};

class CTexture : public CResourceFile
{
public:
	enum { 
		NO_MIPMAP = 1, 
		VOLUME = 2,
		NOISEBUMP = 4,
		NO_CACHE = 0x10000,	// CResource::NO_CACHE
		DECODE = 0x20000,
		HW_VOLUME = 0x40000,
		SW_VOLUME = 0x80000,
	};

	CTexture() : m_pTexture(0) {}
    static CTexture* Load(LPCSTR szName, DWORD dwFlags, DWORD dwPriority = 0);

	static CTexture* LoadFullPath( LPCSTR szPath, DWORD dwFlags );

	virtual void Destroy();

	IDirect3DTexture9		*m_pTexture;
	int						m_nDepth;


	void ResetLOD();

	void	SetWCoord(float fWCoord);
	void	ResetWCoord();

    BOOL	CreateTexture(LPCVOID pSrcData, UINT nSrcDataSize);

	virtual BOOL	OnCreate();
};

class CEffectFile : public CResourceFile
{
public:
	CEffectFile() : m_pEffect(0) {};
	static CEffectFile* Load(LPCSTR szName, DWORD dwFlags, DWORD dwPriority = 0);
	virtual BOOL	OnCreate();
	virtual void	Destroy();

	ID3DXEffect	*m_pEffect;
};

extern bool g_bOverBright;

#endif // __TEXTURE_H__INCLUDED_
