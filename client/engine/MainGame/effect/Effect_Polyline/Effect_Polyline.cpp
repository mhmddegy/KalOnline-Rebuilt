#include "stdafx.h"
#include "effect_polyline.h"
#include "../../XSystem.h"

typedef struct polyLineVertex_s {
	D3DXVECTOR3			xyz;
	DWORD				color;
	D3DXVECTOR2			st;
} polyLineVertex_t;

//================================================================================================
// MakeCameraTangentDirection
//
// 현재카메라위치(XSystem::m_vCamera)와 poly line 위치값들로 각각의 카메라 방향벡터와 접선벡터를 구한다
//================================================================================================
static void MakeCameraTangentDirection(polyLinePoint_t *points, int numPoints)
{
	int	i;

	for (i=0; i < numPoints; i++)
	{	
		if (i == 0)
		{
			points[i].cameraDir = XSystem::m_vCamera - (points[i+1].point + points[i].point) * 0.5f;
			points[i].tangentDir = points[i+1].point - points[i].point;
		}
		else if (i == numPoints-1)
		{
			points[i].cameraDir = XSystem::m_vCamera - (points[i].point + points[i-1].point) * 0.5f;
			points[i].tangentDir = points[i].point - points[i-1].point;
		}
		else
		{
			points[i].cameraDir = XSystem::m_vCamera - points[i].point;
			points[i].tangentDir = points[i+1].point - points[i-1].point;
		}

		D3DXVec3Normalize(&points[i].cameraDir, &points[i].cameraDir);
		D3DXVec3Normalize(&points[i].tangentDir, &points[i].tangentDir);
	}
}

//================================================================================================
// DrawPolyLine
//
// 두께있는 폴리곤 라인을 그린다
//================================================================================================
void DrawPolyLine(polyLinePoint_t *points, int numPoints, const CTexture *texture, D3DCOLOR rgb, 
				  float tilingFactor, float lineWidth, float scrollTime)
{
	polyLinePoint_t *	p;
	polyLineVertex_t	v;
	polyLineVertex_t *	ptr;
	D3DXVECTOR3			tmp;
	D3DXMATRIX			mat;
	D3DCOLOR			color;
	int					i;

	if (numPoints < 2)
		return;

	D3DXMatrixIdentity(&mat);
	XSystem::m_pDevice->SetTransform(D3DTS_WORLD, &mat);

	XSystem::m_pDevice->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
	XSystem::m_pDevice->SetRenderState(D3DRS_LIGHTING, FALSE);

	XSystem::m_pDevice->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);

	XSystem::m_pDevice->SetTexture(0, texture->m_pTexture);
	XSystem::m_pDevice->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
	XSystem::m_pDevice->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
	XSystem::m_pDevice->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
	XSystem::m_pDevice->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
	XSystem::m_pDevice->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
	XSystem::m_pDevice->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);

	XSystem::m_pDevice->SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, 0);

	XSystem::m_pDevice->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_WRAP);
	XSystem::m_pDevice->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);

	XSystem::m_pDevice->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
	XSystem::m_pDevice->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
	XSystem::m_pDevice->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_NONE);	

	if (scrollTime)
	{
		D3DXMatrixTranslation(&mat, scrollTime, 0, 0);
		mat._31 = mat._41;
		mat._32 = mat._42;
		mat._13 = mat._14;
		mat._23 = mat._24;
		mat._33 = mat._44;

		XSystem::m_pDevice->SetTransform(D3DTS_TEXTURE0, &mat);
		XSystem::m_pDevice->SetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, 
			(D3DTEXTURETRANSFORMFLAGS)(D3DTTFF_COUNT3 | D3DTTFF_PROJECTED));
	}

	MakeCameraTangentDirection(points, numPoints);

    // 버텍스 확보
	XSystem::m_pVB->Lock(0, sizeof(polyLineVertex_t)*numPoints*2, (void **)&ptr, D3DLOCK_DISCARD);

    // 확보한 버텍스에 값 대입
	for (i=0; i < numPoints; i++)
	{
		p = &points[i];

		int r = (int)(((rgb & 0xff0000) >> 16) * p->alpha);
		int g = (int)(((rgb & 0xff00) >> 8) * p->alpha);
		int b = (int)((rgb & 0xff) * p->alpha);
		color = D3DCOLOR_RGBA(r, g, b, 255);

		D3DXVec3Cross(&tmp, &p->tangentDir, &p->cameraDir);
		D3DXVec3Normalize(&tmp, &tmp);
		tmp *= lineWidth;

		v.xyz = p->point - tmp;
		v.st = D3DXVECTOR2((float)i/tilingFactor, 0.f);
		v.color = color;
		*ptr++ = v;

		v.xyz = p->point + tmp;
		v.st = D3DXVECTOR2((float)i/tilingFactor, 1.f);
		v.color = color;
		*ptr++ = v;
	}

    // 버텍스 해제
	XSystem::m_pVB->Unlock();

    // FVF 설정
	XSystem::m_pDevice->SetFVF(D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1);
	XSystem::m_pDevice->SetStreamSource(0, XSystem::m_pVB, 0, sizeof(polyLineVertex_t));
	XSystem::m_pDevice->DrawPrimitive(D3DPT_TRIANGLESTRIP, 0, numPoints*2 - 2);

	XSystem::m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
	XSystem::m_pDevice->SetRenderState(D3DRS_ZWRITEENABLE, TRUE);

	if (scrollTime)
	{
		D3DXMatrixIdentity(&mat);
		XSystem::m_pDevice->SetTransform(D3DTS_TEXTURE0, &mat);
		XSystem::m_pDevice->SetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, 0);
	}

	XSystem::m_pDevice->SetRenderState(D3DRS_CULLMODE, D3DCULL_CCW);
	XSystem::m_pDevice->SetRenderState(D3DRS_LIGHTING, TRUE);	
}
