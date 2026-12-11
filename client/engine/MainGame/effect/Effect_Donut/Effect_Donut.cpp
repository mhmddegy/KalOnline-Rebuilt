#include "stdafx.h"
#include "effect_donut.h"
#include "../../XSystem.h"

#define MAX_TESS		64

typedef struct donutVertex_s {
	D3DXVECTOR3			xyz;
	DWORD				color;
	D3DXVECTOR2			st;
} donutVertex_t;

void DrawDonut(D3DXVECTOR3 &origin, float radius1, float radius2, float offsetY1, float offsetY2, int tess, 
			   CTexture *texture, D3DCOLOR color, float alpha, float tilingFactor, float scrollTime)
{
	D3DXVECTOR3			vecs[MAX_TESS*4];
	donutVertex_t		v;
	donutVertex_t		*ptr;
	D3DXVECTOR3			tmp;
	D3DXMATRIX			mat;
	int					numPoints;
	int					i;

	assert(tess > 0 && tess <= MAX_TESS);

	numPoints = tess * 4 + 1;
	for (i = 0; i < numPoints; i++)
	{
		vecs[i].x = sinf(D3DX_PI * 2.f * i / (numPoints - 1));
		vecs[i].z = cosf(D3DX_PI * 2.f * i / (numPoints - 1));
	}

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

	XSystem::m_pDevice->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_ONE);
	XSystem::m_pDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
	XSystem::m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
	XSystem::m_pDevice->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
	XSystem::m_pDevice->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);

	if (scrollTime)
	{
		D3DXMatrixTranslation(&mat, scrollTime, 0, 0);
		mat._31 = mat._41;
		mat._32 = mat._42;
		mat._13 = mat._14;
		mat._23 = mat._24;
		mat._33 = mat._44;

		XSystem::m_pDevice->SetTransform(D3DTS_TEXTURE0, &mat);
		XSystem::m_pDevice->SetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, (D3DTEXTURETRANSFORMFLAGS)(D3DTTFF_COUNT3 | D3DTTFF_PROJECTED));
	}
	
	XSystem::m_pVB->Lock(0, sizeof(donutVertex_t)*numPoints*2, (void **)&ptr, D3DLOCK_DISCARD);

	int r = (int)(((color & 0xff0000) >> 16) * alpha);
	int g = (int)(((color & 0xff00) >> 8) * alpha);
	int b = (int)((color & 0xff) * alpha);
	color = D3DCOLOR_RGBA(r, g, b, 255);

	for (i=0; i < numPoints; i++)
	{
		v.xyz.x = origin.x + vecs[i].x * radius1;
		v.xyz.y = origin.y + offsetY1;
		v.xyz.z = origin.z + vecs[i].z * radius1;
		v.st = D3DXVECTOR2((float)i/tilingFactor, 0.f);
		v.color = color;
		*ptr++ = v;

		v.xyz.x = origin.x + vecs[i].x * radius2;
		v.xyz.y = origin.y + offsetY2;
		v.xyz.z = origin.z + vecs[i].z * radius2;	
		v.st = D3DXVECTOR2((float)i/tilingFactor, 1.f);
		v.color = color;
		*ptr++ = v;
	}

	XSystem::m_pVB->Unlock();

	XSystem::m_pDevice->SetFVF(D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1);
	XSystem::m_pDevice->SetStreamSource(0, XSystem::m_pVB, 0, sizeof(donutVertex_t));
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