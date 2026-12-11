#include "StdAfx.h"
#include "LEngine.h"

namespace LEngine
{
	XNode m_root;
	XObject m_dummy;
	D3DXVECTOR3 m_vPosition;
	D3DXVECTOR4	m_vColor;
	D3DXVECTOR3 m_vIntensity;
	D3DXVECTOR3 m_vDirection;
}

void	XNode::CollectLight()
{
	D3DXVECTOR3 vDiff = m_vCenter - LEngine::m_vPosition;
	if (D3DXVec3LengthSq(&vDiff) >= m_fRadius * m_fRadius)
		return;
	m_child[0]->CollectLight();
	m_child[1]->CollectLight();
}

LObject::LObject()
{
	m_parent = 0;
	m_mask = 0xffffffff;
	m_child[0] = 0;
	m_child[1] = 0;
}

static const D3DXVECTOR3	LuminanceVector(0.2125f, 0.7154f, 0.0721f);

void	LObject::CollectLight()
{
	D3DXVECTOR3 vDirection = LEngine::m_vPosition - m_vCenter;
	float fLengthSq = D3DXVec3LengthSq(&vDirection);
	if ( fLengthSq >= m_fRadius * m_fRadius || fLengthSq <= (0.01f * METER) * (0.01f * METER))
		return;
	float fLength = sqrtf(fLengthSq);
	vDirection *= 1.0f / fLength;
	float fIntensity;
	if (m_nType == D3DLIGHT_SPOT) {
		float rho = D3DXVec3Dot(&vDirection, &m_vDirection);
		if (rho <= m_fPhi)
			return;
		if (rho >= m_fTheta)
			fIntensity = 1.0f;
		else
			fIntensity = (rho - m_fPhi) / (m_fTheta - m_fPhi);
	}
	else
		fIntensity = 1.0f;
	if (m_nDecayType == DECAY_NONE) {
		;
	}
	else if (m_nDecayType == DECAY_INVERSE) {
		if (fLength > m_fDecayRadius) 
			fIntensity *= m_fDecayRadius / fLength;
	}
	else { // if (m_nDecayType == DECAY_INVERSE_SQUARE)
		if (fLength > m_fDecayRadius)
			fIntensity *= m_fDecayRadius * m_fDecayRadius / fLengthSq;
	}
	if (fLength > m_fAttenStart) {
		fIntensity *= (m_fRadius - fLength) / (m_fRadius - m_fAttenStart);
	}
	*(D3DXVECTOR3 *) &LEngine::m_vColor += *(D3DXVECTOR3 *) &m_vColor * fIntensity;
	minimize(vDirection.y, -0.5f);
	LEngine::m_vDirection += vDirection * (m_vColor.w * fIntensity);
//	TRACE("\tCollectLight %s %f %f\n", m_szName, m_vColor.w, fIntensity);
}

void	LEngine::Init()
{
	m_root.m_vExtent = D3DXVECTOR3(FLT_MAX, FLT_MAX, FLT_MAX);
	m_root.m_fRadius = FLT_MAX;
	m_root.m_bit = 0;
	m_root.m_mask = 0;
	m_root.m_parent = &m_root;
	m_root.m_child[0] = &m_dummy;
	m_root.m_child[1] = &m_root;
	m_dummy.m_parent = &m_root;
	m_dummy.m_bit = 0;
}

void	LEngine::InsertObject(LObject *obj)
{
	ASSERT(obj->m_parent == 0);
	XNode *node = m_root.m_child[0];
	for ( ; ((obj->m_bit ^ node->m_bit) & node->m_mask) == 0 && node->m_child[0]; ) {
		node = (!(obj->m_bit & (-(int)node->m_mask >> 1))) ? node->m_child[0] : node->m_child[1];
	}
	XNode *p = XConstruct<XNode>();
	XNode *parent = node->m_parent;
	p->m_parent = parent;
	if (parent->m_child[0] == node) 
		parent->m_child[0] = p;
	else
		parent->m_child[1] = p;
	p->Init(node, obj);
	for ( ;  ; ) {
		// check parent is superset of obj
		if (parent->m_vExtent.x >= obj->m_vExtent.x + fabsf(parent->m_vCenter.x - obj->m_vCenter.x)
			&& parent->m_vExtent.y >= obj->m_vExtent.y + fabsf(parent->m_vCenter.y - obj->m_vCenter.y)
			&& parent->m_vExtent.z >= obj->m_vExtent.z + fabsf(parent->m_vCenter.z - obj->m_vCenter.z))
			break;
		
		ASSERT(parent != &m_root);
		XNode *left = parent->m_child[0];
		XNode *right = parent->m_child[1];
		D3DXVECTOR3 l_min = left->m_vCenter - left->m_vExtent;
		D3DXVECTOR3 l_max = left->m_vCenter + left->m_vExtent;
		D3DXVECTOR3 r_min = right->m_vCenter - right->m_vExtent;
		D3DXVECTOR3 r_max = right->m_vCenter + right->m_vExtent;
		D3DXVECTOR3 vMin, vMax;
		D3DXVec3Minimize(&vMin, &l_min, &r_min);
		D3DXVec3Maximize(&vMax, &l_max, &r_max);
		parent->m_vCenter = 0.5f * (vMin + vMax); 
		parent->m_vExtent = vMax - parent->m_vCenter;
		parent->m_fRadius = D3DXVec3Length(&parent->m_vExtent);

		ASSERT(left->IsValidNode());
		ASSERT(right->IsValidNode());
		parent = parent->m_parent;
	}
}

void	LEngine::RemoveObject(LObject *obj)
{
	XNode *parent = obj->m_parent;
	if (!parent)
		return;
	obj->m_parent = 0;
	XNode *grand_parent = parent->m_parent;
	XNode *sibling = parent->m_child[0];
	if (sibling == obj) 
		sibling = parent->m_child[1];
	sibling->m_parent = grand_parent;

	if (grand_parent->m_child[0] == parent) {
		grand_parent->m_child[0] = sibling;
	}
	else {
		grand_parent->m_child[1] = sibling;
	}

	XDestruct(parent);
	for ( ; ; ) {
		XNode *left = grand_parent->m_child[0];
		XNode *right = grand_parent->m_child[1];
		D3DXVECTOR3 l_min = left->m_vCenter - left->m_vExtent;
		D3DXVECTOR3 l_max = left->m_vCenter + left->m_vExtent;
		D3DXVECTOR3 r_min = right->m_vCenter - right->m_vExtent;
		D3DXVECTOR3 r_max = right->m_vCenter + right->m_vExtent;
		D3DXVECTOR3 vMin, vMax;
		D3DXVec3Minimize(&vMin, &l_min, &r_min);
		D3DXVec3Maximize(&vMax, &l_max, &r_max);
		D3DXVECTOR3 vCenter = 0.5f * (vMin + vMax); 
		D3DXVECTOR3 vExtent = vMax - vCenter;

		// check new grandparent is superset of obj
		if (vExtent.x >= obj->m_vExtent.x + fabsf(vCenter.x - obj->m_vCenter.x)
			&& vExtent.y >= obj->m_vExtent.y + fabsf(vCenter.y - obj->m_vCenter.y)
			&& vExtent.z >= obj->m_vExtent.z + fabsf(vCenter.z - obj->m_vCenter.z))
			break;

		ASSERT(grand_parent != &m_root);
        DWORD mask = left->m_mask & right->m_mask;
		DWORD bit =  left->m_bit ^ right->m_bit;
	
		for ( ;bit & mask; ) {
			mask <<= 1;
		}
		grand_parent->m_mask = mask;
		grand_parent->m_bit = left->m_bit & mask;
		grand_parent->m_vCenter = vCenter;
		grand_parent->m_vExtent = vExtent;
		grand_parent->m_fRadius = D3DXVec3Length(&vExtent);
		ASSERT(left->IsValidNode());
		ASSERT(right->IsValidNode());
		
		grand_parent = grand_parent->m_parent;
	}
}

void	LEngine::CollectLight(const D3DXVECTOR3 &vPosition)
{
//	TRACE("Collect Begin\n");
	m_vPosition = vPosition;
	m_vDirection = D3DXVECTOR3(0, -0.1f, 0.05f);
	*(D3DXVECTOR3 *) &m_vColor = D3DXVECTOR3(GLOBAL_AMBIENT, GLOBAL_AMBIENT, GLOBAL_AMBIENT);
	m_root.m_child[0]->CollectLight();
	D3DXVec3Normalize(&m_vDirection, &m_vDirection);
	float luminance = D3DXVec3Dot((D3DXVECTOR3 *)&m_vColor, &LuminanceVector);
	*(D3DXVECTOR3 *) &m_vColor *= 2 / ( luminance + 1); // (2*L) / (L + 1)
	m_vColor.w = 0.125f / luminance + 0.375f; // (0.25 + 0.5*L/(L+1))/(2*L/(L+1))

//	if (luminance > 1.4f) {
//		*(D3DXVECTOR3 *) &m_vColor *= 1.4f / luminance;
//		luminance = 1.4f;
//	}
//	else if (luminance < 0.5f) {
//		*(D3DXVECTOR3 *) &m_vColor *= 0.5f / luminance;
//		luminance = 0.5f;
//	}
//	m_vColor.w = luminance * (1.0f - 0.5f * luminance);
//	minimize(m_vColor.x, 1.4f);
//	minimize(m_vColor.y, 1.4f);
//	minimize(m_vColor.z, 1.4f);

//	TRACE("Collect End\n");
}

void	LEngine::SetLight(const D3DXVECTOR4 &vColor, const D3DXVECTOR3 &vDirection)
{
	XSystem::m_dwFlags &= ~XSystem::USE_GLOBAL_LIGHT;
	D3DLIGHT9 d3dLight;
	memset(&d3dLight, 0, sizeof(d3dLight));
	d3dLight.Type = D3DLIGHT_DIRECTIONAL;
	d3dLight.Ambient = D3DXCOLOR(1, 1, 1, 1);
	d3dLight.Diffuse = D3DXCOLOR(1, 1, 1, 1);
	d3dLight.Specular = D3DXCOLOR(1, 1, 1, 1);
	d3dLight.Direction = vDirection;
	XSystem::m_pDevice->SetLight(0, &d3dLight);
	XSystem::m_pDevice->LightEnable(0, TRUE);
	XSystem::SetLightDirection(vDirection);

	D3DMATERIAL9 mtrl;
    mtrl.Ambient = D3DXCOLOR(vColor.x * vColor.w, vColor.y * vColor.w, vColor.z * vColor.w, 1);
    mtrl.Diffuse = D3DXCOLOR(vColor.x, vColor.y, vColor.z, 1);

	mtrl.Specular = mtrl.Diffuse;
	mtrl.Emissive = D3DXCOLOR(0, 0, 0, 1); 
	mtrl.Power = 10;

	XSystem::m_pDevice->SetMaterial( &mtrl );
	XSystem::SetMaterial(mtrl);
}