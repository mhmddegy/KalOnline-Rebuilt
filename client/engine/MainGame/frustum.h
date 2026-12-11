#ifndef __FRUSTUM_H__INCLUDED_
#define __FRUSTUM_H__INCLUDED_

//******************************************************************
//
// ViewFrustum class
//
class Frustum {
public:
	enum { P_FAR, P_NEAR, P_LEFT, P_RIGHT, P_UP, P_DOWN, P_SHADOW_L, P_SHADOW_R, P_SHADOW_B, P_SHADOW_T};
	enum { 
		RESET_RENDER = 1,
		SET_CAMERA = 2,
		SET_CENTER = 4,
		SET_TERRAIN = 8,
	};

	static D3DXPLANE	m_vPlaneView[6];
	static D3DXPLANE	m_vPlaneWorld[10];
	static D3DXMATRIXA16	m_mView;
	static D3DXMATRIXA16	m_mViewInv;
	static D3DXMATRIXA16	m_mViewProj;
	static D3DXMATRIXA16	m_mViewProjTrans;
	static D3DXMATRIXA16	m_mViewProjInvTrans;
	static D3DXMATRIXA16	m_mProj;
	static D3DXMATRIXA16	m_mProjTrans;
	static D3DXVECTOR3	m_vCamera;
	static D3DXVECTOR3	m_vCenter;
	static D3DXVECTOR3	m_vNear;
	static D3DXVECTOR3	m_vFar;
	static D3DXVECTOR3	m_vLightWorld;
	static D3DXVECTOR3	m_vLightView;
	static D3DXVECTOR3 m_vWorldNLT;
	static D3DXVECTOR3 m_vWorldNRT;
	static D3DXVECTOR3 m_vWorldNLB;
	static D3DXVECTOR3 m_vWorldNRB;
	static D3DMATERIAL9	m_material;
	static float m_fFovy;
	static float m_fAspect;
	static DWORD m_dwFlags;
	static DWORD	m_dwTimeDiff;
	static float	m_fShadowDistance;

	//init
	static BOOL	m_bInit;

	//angles
	static float m_fYaw;
	static float m_fPitch;
	static float m_fZoom;

	static void	Init();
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
	static BOOL Frustum::IsBoxIn(const D3DXVECTOR3 &center, const D3DXVECTOR3 &extent)
	{
		for(int i=0; i < 6; i++) {
			D3DXPLANE	*plane = &m_vPlaneWorld[i];
			float r = extent.x * fabsf(plane->a) + extent.y * fabsf(plane->b) + extent.z * fabsf(plane->c);
			float d = D3DXPlaneDotCoord(plane, &center);

			if (d + r < 0) {
				return FALSE;
			}
		}
		return TRUE;
	}
	static int IsBoxIn(const D3DXVECTOR3 &center, const D3DXVECTOR3 &extent, int flag);
	static int IsBoxIn(const D3DXVECTOR3 &center, const D3DXVECTOR3 &extent, const D3DXMATRIX &matrix, int flag);
	static int IsBoxInShadow(const D3DXVECTOR3 &center, const D3DXVECTOR3 &extent, int flag);
	static int IsBoxInShadow(const D3DXVECTOR3 &center, const D3DXVECTOR3 &extent, const D3DXMATRIX &matrix, int flag);
	static int IsCapsuleUpIn(const D3DXVECTOR3 &center, float radius, int flag);
	static int	IsCircleUpIn(float x, float z, float radius, int flag);

	static void SetProjection(const D3DXMATRIX &mProjection, FLOAT fovy, FLOAT Aspect, 
									FLOAT zn, FLOAT zf); 
	static void SetViewTransform(D3DXMATRIX &mtx);
	static void SetCenter(const D3DXVECTOR3 &vCenter);
	static void	SetShadowDistance(float fShadowDistance);
	static void	SetLightDirection(const D3DXVECTOR3 &vDirection) { m_vLightWorld = vDirection; }
	static void SetMaterial(const D3DMATERIAL9 &material) { m_material = material; } 
};

#endif // !defined(__FRUSTUM_H__INCLUDED_)