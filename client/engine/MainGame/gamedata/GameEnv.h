#pragma once

class CTexture;
class CMesh;

//------------------------------------------------------------------------------------------------
//
// Sky Box
//
//------------------------------------------------------------------------------------------------
 
class CSkyBox {
public:
	CSkyBox();
	~CSkyBox();

	BOOL						InitDevice();
	void						DeleteDevice();

	void						SetTexture(const char *name);
	void						Draw(BOOL bWater);

private:
	PDIRECT3DVERTEXBUFFER9		m_pVB;
	PDIRECT3DVERTEXBUFFER9		m_pFogLayerVB;
	CTexture *					m_vTexture[6];
	std::string					m_texName;
	BOOL						m_initialized;
};

//------------------------------------------------------------------------------------------------
//
// Water
//
//------------------------------------------------------------------------------------------------

class CWater {
public:
	virtual ~CWater() {}

	virtual void				InitDevice() = 0;
	virtual void				DeleteDevice() = 0;
	virtual void				InvalidateDevice() = 0;
	virtual BOOL				RestoreDevice() = 0;

	virtual BOOL				BeginRenderTarget(int target) = 0;
	virtual void				EndRenderTarget() = 0;
	virtual void				Draw() = 0;
	virtual void				DrawMesh(const CMesh *mesh) = 0;
};

class CShaderWater : public CWater {
public:
	CShaderWater();
	virtual ~CShaderWater() {}

	virtual void				InitDevice() {};
	virtual void				DeleteDevice() {}
	virtual void				InvalidateDevice();
	virtual BOOL				RestoreDevice();

	virtual void				Draw();
	virtual void				DrawMesh(const CMesh *mesh);

	void						InitRenderTarget();
	BOOL						BeginRenderTarget(int target);
	void						EndRenderTarget();
	
private:
	void						Animation();
	void						SetSecondTSS();
	void						DrawPolygon(bool reflection);
	
	PDIRECT3DVERTEXDECLARATION9	m_pVertexDeclaration;
	PDIRECT3DVERTEXDECLARATION9	m_pVertexDeclarationMesh;
	PDIRECT3DVERTEXSHADER9		m_pVertexShader;
	PDIRECT3DVERTEXSHADER9		m_pVertexShaderMesh;
	PDIRECT3DVERTEXBUFFER9		m_pVB;
	PDIRECT3DINDEXBUFFER9		m_pIB;

	PDIRECT3DSURFACE9			m_pBackBuffer;
	PDIRECT3DSURFACE9			m_pBackBufferDSSurface;
	LPDIRECT3DSURFACE9			m_pTempDSSurface;
	PDIRECT3DSURFACE9			m_pRefractionRT;
	PDIRECT3DSURFACE9			m_pReflectionRT;
	PDIRECT3DTEXTURE9			m_pRefractionTexture;
	PDIRECT3DTEXTURE9			m_pReflectionTexture;
	CTexture *					m_pNoiseTexture;
	CTexture *					m_pWaterTexture;

	D3DXMATRIXA16				m_bumpMatrix;
	float						m_bumpAngleWaterMesh;

	BOOL						m_bProjectEnable;
	BOOL						m_bBumpEnable;
	BOOL						m_bFail;
	BOOL						m_bRendered;
	BOOL						m_bSoftware;

	float						m_time;
	float						m_bump_transform;	
};

class CSimpleWater : public CWater {
public:
	CSimpleWater();
	virtual ~CSimpleWater() {}

	virtual void				InitDevice();
	virtual void				DeleteDevice();
	virtual void				InvalidateDevice() {}
	virtual BOOL				RestoreDevice() { return TRUE; }

	virtual BOOL				BeginRenderTarget(int target) { return FALSE; }
	virtual void				EndRenderTarget() {}
	virtual void				Draw();
	virtual void				DrawMesh(const CMesh *mesh);

private:
	CTexture *					m_pTexture;
};

#define RT_REFRACTION			1
#define RT_REFLECTION			2

class CWaterSystem {
public:
	CWaterSystem() {}
	~CWaterSystem();

	void						Init(BOOL bEnableU8V8, D3DFORMAT renderTargetFormat);
	void						InvalidateDevice();
	void						DeleteDevice();
	BOOL						RestoreDevice();

	BOOL						BeginRenderTarget(int target);
	void						EndRenderTarget();
	void						Draw();
	void						DrawMesh(const CMesh *mesh);

	static void					Reset();
	static void					SetViewPort(int bgWidth, int bgHeight);

	static CWater *				m_pWater;	

	static BOOL					m_bEnableU8V8;
	static D3DFORMAT			m_rtfmt;
	static D3DVIEWPORT9			m_rtViewPort;
	static D3DVIEWPORT9			m_bbViewPort;
	static BOOL					m_bSoftware;
};

//------------------------------------------------------------------------------------------------

typedef enum {
	ENV_CLEAR	= -3,
	ENV_STOP	= -2,
	ENV_RESUME	= -1,
	ENV_RAIN,
	ENV_SNOW,
	ENV_SNOW_FLAKES,	// 함박눈
	ENV_SNOW_STORM,		// 눈보라	
	ENV_SNOW_FALL,		// 천하타설 이벤트 sea 20061120
} envEnum_t;

void ChangeEnv(envEnum_t envEnum);