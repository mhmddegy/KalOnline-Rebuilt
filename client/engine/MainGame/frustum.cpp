#include "stdafx.h"
#include <math.h>
#include "frustum.h"

#if !defined( MODELVIEW) && !defined( TERRAIN_EDITOR)
#include "XEngine.h"
#include "XFont.h"
#include "xsound.h"
#include "MMap.h"
#endif



//******************************************************************
//
// The Frustum Class
//
D3DXPLANE	Frustum::m_vPlaneView[6];
D3DXPLANE	Frustum::m_vPlaneWorld[10];
D3DXMATRIXA16	Frustum::m_mView;
D3DXMATRIXA16	Frustum::m_mViewInv;
D3DXMATRIXA16	Frustum::m_mViewProj;
D3DXMATRIXA16	Frustum::m_mViewProjTrans;
D3DXMATRIXA16	Frustum::m_mViewProjInvTrans;
D3DXMATRIXA16	Frustum::m_mProj;
D3DXMATRIXA16	Frustum::m_mProjTrans;
D3DXVECTOR3 Frustum::m_vCamera;       
D3DXVECTOR3 Frustum::m_vCenter;       
D3DXVECTOR3 Frustum::m_vNear;   
D3DXVECTOR3 Frustum::m_vFar;   
D3DXVECTOR3 Frustum::m_vWorldNLT;
D3DXVECTOR3 Frustum::m_vWorldNRT;
D3DXVECTOR3 Frustum::m_vWorldNLB;
D3DXVECTOR3 Frustum::m_vWorldNRB;
D3DXVECTOR3	Frustum::m_vLightWorld;
D3DXVECTOR3	Frustum::m_vLightView;
D3DMATERIAL9	Frustum::m_material;
float Frustum::m_fFovy;
float Frustum::m_fAspect;
DWORD	Frustum::m_dwFlags;
DWORD	Frustum::m_dwTimeDiff;
float	Frustum::m_fShadowDistance;

//angles
float Frustum::m_fYaw;
float Frustum::m_fPitch;
float Frustum::m_fZoom;

BOOL Frustum::m_bInit = FALSE;

void	Frustum::Init()
{
	m_vPlaneWorld[P_SHADOW_L] = D3DXPLANE(1, 0, 0, 0); 
	m_vPlaneWorld[P_SHADOW_R] = D3DXPLANE(-1, 0, 0, 0); 
	m_vPlaneWorld[P_SHADOW_B] = D3DXPLANE(0, 0, 1, 0); 
	m_vPlaneWorld[P_SHADOW_T] = D3DXPLANE(0, 0, -1, 0); 

	m_fYaw = 0;
	m_fPitch = 0;
	m_fZoom  = 80;
}
void Frustum::SetProjection(const D3DXMATRIX &mProj, FLOAT fovy, FLOAT Aspect, 
									FLOAT zn, FLOAT zf) 
{
	m_mProj = mProj;
	D3DXMatrixTranspose(&m_mProjTrans, &m_mProj);
	m_fFovy = fovy;
	m_fAspect = Aspect;

	fovy *= 0.5f;
	float tany = tanf(fovy);
	float cosy = 1 / sqrtf(tany*tany+1);
	float siny = cosy * tany;
	float tanx = tany * Aspect;
	float cosx = 1 / sqrtf(tanx*tanx+1);
	float sinx = cosx * tanx;

	m_vNear.x = tanx * zn;
	m_vNear.y = tany * zn;
	m_vNear.z = zn;
	m_vFar.x = tanx * zf;
	m_vFar.y = tany * zf;
	m_vFar.z = zf;
	m_vPlaneView[P_FAR] = D3DXPLANE(0, 0, -1, zf); 
	m_vPlaneView[P_NEAR] = D3DXPLANE(0, 0, 1, -zn); 
	m_vPlaneView[P_LEFT] = D3DXPLANE(cosx, 0, sinx, 0); 
	m_vPlaneView[P_RIGHT] = D3DXPLANE(-cosx, 0, sinx, 0); 
	m_vPlaneView[P_UP] = D3DXPLANE(0, -cosy, siny, 0); 
	m_vPlaneView[P_DOWN] = D3DXPLANE(0, cosy, siny, 0); 
}

//-----------------------------------------------------------------------
//
// gets the curent view transofrmation matrix and
// computes the planes (according to the perspective specs)
// extracts the possision of the camera
// 
void Frustum::SetViewTransform(D3DXMATRIX &mView)
{
	m_mView = mView;
	D3DXMatrixMultiply(&m_mViewProj, &mView, &m_mProj);
	D3DXMatrixTranspose(&m_mViewProjTrans, &m_mViewProj);

	D3DXMatrixInverse(&m_mViewProjInvTrans,NULL,&m_mViewProj);
	D3DXMatrixTranspose(&m_mViewProjInvTrans,&m_mViewProjInvTrans);

	D3DXVec3TransformNormal(&m_vLightView, &m_vLightWorld, &mView);

	D3DXMatrixTranspose(&m_mViewInv, &mView);
	for (int i = 0; i < 6; i++) {
		D3DXPlaneTransform(&m_vPlaneWorld[i], &m_vPlaneView[i], &m_mViewInv);
	}
	D3DXVECTOR3 v = -*(D3DXVECTOR3 *) &mView._41;
	D3DXVec3TransformNormal(&m_vCamera, &v, &m_mViewInv);
	*(D3DXVECTOR3 *) &m_mViewInv._41 = m_vCamera;
	m_mViewInv._14 = m_mViewInv._24 = m_mViewInv._34 = 0;

	// World Near...
	D3DXVECTOR3 vWorldNLT( -m_vNear.x, m_vNear.y, m_vNear.z);
	D3DXVECTOR3 vWorldNRT( m_vNear.x, m_vNear.y, m_vNear.z);
	D3DXVECTOR3 vWorldNLB( -m_vNear.x, -m_vNear.y, m_vNear.z);
	D3DXVECTOR3 vWorldNRB( m_vNear.x, -m_vNear.y, m_vNear.z);
	D3DXVec3TransformCoord( &m_vWorldNLT, &vWorldNLT, &m_mViewInv);
	D3DXVec3TransformCoord( &m_vWorldNRT, &vWorldNRT, &m_mViewInv);
	D3DXVec3TransformCoord( &m_vWorldNLB, &vWorldNLB, &m_mViewInv);
	D3DXVec3TransformCoord( &m_vWorldNRB, &vWorldNRB, &m_mViewInv);

#if !defined( MODELVIEW) && !defined( TERRAIN_EDITOR)
	XFont::OnChangeCamera();
	XSoundSystem::SetOrientation(*(D3DXVECTOR3 *) &m_mViewInv._31);
	MMap::OnSetCamera();
#endif

	m_bInit = TRUE;
}

void	Frustum::SetCenter(const D3DXVECTOR3 &vCenter)
{
	m_vCenter = vCenter;

	m_dwFlags |= SET_CAMERA | SET_CENTER;
#if !defined( MODELVIEW) && !defined( TERRAIN_EDITOR)
	XSoundSystem::SetPosition(vCenter);
#endif
}

void	Frustum::SetShadowDistance(float fShadowDistance)
{
	Frustum::m_fShadowDistance = fShadowDistance;
	fShadowDistance += METER;
	m_vPlaneWorld[P_SHADOW_L].d = -m_vCenter.x + fShadowDistance;
	m_vPlaneWorld[P_SHADOW_R].d = m_vCenter.x + fShadowDistance;
	m_vPlaneWorld[P_SHADOW_B].d = -m_vCenter.z + fShadowDistance;
	m_vPlaneWorld[P_SHADOW_T].d = m_vCenter.z + fShadowDistance;
}
//-----------------------------------------------------------------------
//
// checks if a vector is in the view frustum 
//
bool Frustum::IsVectorIn(const D3DXVECTOR3 &vec)
{
	// if inside all planes then view frustum :)
	for(int i=0;i < 6;i++)
		if (D3DXPlaneDotCoord(&m_vPlaneWorld[i], &vec) <0) 
		return false;

	return true;
}

//-----------------------------------------------------------------------
//
// checks if a sphere with center "vec" and radius is in the
// Frustum or is outside or intersects it?
//
BYTE Frustum::IsSphereIn(const D3DXVECTOR3 &vec,float radius)
{
	//inital resut = in
	BYTE res=2;
	float f;
	for(int i=0;i < 6;i++) {
		//compute distance to plane
		f= D3DXPlaneDotCoord(&m_vPlaneWorld[i], &vec);

		//avoiding the abs	saves one check... :)
		if (f<0) {
			if (-f < radius) res=1; //intersects
				else return 0; //outside completely
		}
		else {
			if (f < radius) res=1; //intersects
		}
	}
	return res;
}

//-----------------------------------------------------------------------
//
// checks sphere but with squared radius
//
BYTE Frustum::IsSphereInSQ(const D3DXVECTOR3 &vec,float sqradius)
{
	//inital resut = in
	BYTE res=2;
	float f;
	for(int i=0;i<6;i++) {
		//compute distance to plane
		f = D3DXPlaneDotCoord(&m_vPlaneWorld[i], &vec);

		if (f<0) {
			if (f*f < sqradius) res=1; //intersects
				else return 0; //outside completely
		}
		else {
			if (f*f < sqradius) res=1; //intersects
		}
	}
	return res;
}

//-----------------------------------------------------------------------
//
// intersecting the Frustum with cylinder up orientated
//
// binf - the BYTE that has the six bits for the six planes
//		  if the bit is 0 for a plane then skip the check
//
int Frustum::IsCapsuleUpIn(const D3DXVECTOR3 &center, float height, float radius, int flag)
{
	int shift = 1;
	for(int i=0; i < 6; i++, shift <<= 1) {
		if (flag & shift) {

			float d1 = D3DXPlaneDotCoord( &m_vPlaneWorld[i], &center);
			float d2 = d1+ (m_vPlaneWorld[i].b * height); 

			if (d1 >= radius) {
				if (d2 >= radius) {
					flag &= ~shift;
				}
			}
			else if (d1 < -radius) {
				if (d2 < -radius) {
					return -1;
				}
			}
		}

	}
	return flag;
}

int Frustum::IsCapsuleUpInShadow(const D3DXVECTOR3 &center, float height, float radius, int flag)
{
	int shift = 1;
	for(int i=0; i< 10; i++, shift <<= 1) {
		if (flag & shift) {

			float d1 = D3DXPlaneDotCoord(&m_vPlaneWorld[i], &center);
			float d2 = d1+ (m_vPlaneWorld[i].b * height); 

			if (d1 >= radius) {
				if (d2 >= radius) {
					flag &= ~shift;
				}
			}
			else if (d1 < -radius) {
				if (d2 < -radius) {
					return -1;
				}
			}
		}

	}
	return flag;
}


int Frustum::IsBoxIn(const D3DXVECTOR3 &center, const D3DXVECTOR3 &extent, int flag)
{
	int shift = 1;
	for(int i=0; i < 6; i++, shift <<= 1) {
		if (flag & shift) {
			D3DXPLANE	*plane = &m_vPlaneWorld[i];
			float r = extent.x * fabsf(plane->a) + extent.y * fabsf(plane->b) + extent.z * fabsf(plane->c);
			float d = D3DXPlaneDotCoord(plane, &center);

			if (d >= r) {
				flag &= ~shift;
			}
			else if (d < -r) {
				return -1;
			}
		}

	}
	return flag;
}

int Frustum::IsBoxIn(const D3DXVECTOR3 &center, const D3DXVECTOR3 &extent, const D3DXMATRIX &matrix, int flag)
{
//	ASSERT(matrix._12 == 0 && matrix._21 == 0 && matrix._22 == 1 && matrix._23 == 0 && matrix._32 == 0);
	int shift = 1;
	for(int i=0; i < 6; i++, shift <<= 1) {
		if (flag & shift) {
			D3DXPLANE	*plane = &m_vPlaneWorld[i];
			float r = extent.x * fabsf(D3DXPlaneDotNormal(plane, (D3DXVECTOR3 *)&matrix._11))
				+ extent.y * fabsf(D3DXPlaneDotNormal(plane, (D3DXVECTOR3 *)&matrix._21)) 
				+ extent.z * fabsf(D3DXPlaneDotNormal(plane, (D3DXVECTOR3 *)&matrix._31));
//			float r = extent.x * fabsf(plane->a * matrix._11 + plane->c * matrix._13)
//				    + extent.y * fabsf(plane->b)
//					+ extent.z * fabsf(plane->a * matrix._31 + plane->c * matrix._33);
			float d = D3DXPlaneDotCoord(plane, &center);

			if (d >= r) {
				flag &= ~shift;
			}
			else if (d < -r) {
				return -1;
			}
		}

	}
	return flag;
}

int Frustum::IsBoxInShadow(const D3DXVECTOR3 &center, const D3DXVECTOR3 &extent, int flag)
{
	int shift = 1;
	for(int i=0; i < 10; i++, shift <<= 1) {
		if (flag & shift) {
			D3DXPLANE	*plane = &m_vPlaneWorld[i];
			float r = extent.x * fabsf(plane->a) + extent.y * fabsf(plane->b) + extent.z * fabsf(plane->c);
			float d = D3DXPlaneDotCoord(plane, &center);

			if (d >= r) {
				flag &= ~shift;
			}
			else if (d < -r) {
				return -1;
			}
		}

	}
	return flag;
}


int Frustum::IsBoxInShadow(const D3DXVECTOR3 &center, const D3DXVECTOR3 &extent, const D3DXMATRIX &matrix, int flag)
{
//	ASSERT(matrix._12 == 0 && matrix._21 == 0 && matrix._22 == 1 && matrix._23 == 0 && matrix._32 == 0);
	int shift = 1;
	for(int i=0; i < 10; i++, shift <<= 1) {
		if (flag & shift) {
			D3DXPLANE	*plane = &m_vPlaneWorld[i];
			float r = extent.x * fabsf(D3DXPlaneDotNormal(plane, (D3DXVECTOR3 *)&matrix._11))
				+ extent.y * fabsf(D3DXPlaneDotNormal(plane, (D3DXVECTOR3 *)&matrix._21)) 
				+ extent.z * fabsf(D3DXPlaneDotNormal(plane, (D3DXVECTOR3 *)&matrix._31));
//			float r = extent.x * fabsf(plane->a * matrix._11 + plane->c * matrix._13)
//				    + extent.y * fabsf(plane->b)
//					+ extent.z * fabsf(plane->a * matrix._31 + plane->c * matrix._33);
			float d = D3DXPlaneDotCoord(plane, &center);

			if (d >= r) {
				flag &= ~shift;
			}
			else if (d < -r) {
				return -1;
			}
		}

	}
	return flag;
}

int Frustum::IsCircleUpIn(float x, float z, float radius, int flag)
{
	// if (flag == 0) return 0; // inside
	int shf=1;
	for(int i=0; i< 6; i++, shf<<=1) {
		if (flag & shf) {
			float d = m_vPlaneWorld[i].a * x + m_vPlaneWorld[i].c * z + m_vPlaneWorld[i].d; //D3DXPlaneDotCoord(plane[i], center); 

			if ( d >= radius) {
				// inside
				flag &= ~shf;
			}
			else if (d <= -radius)  {
				// outside
				return -1;
			}
		}
	}
	return flag;
}