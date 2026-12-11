#include "StdAfx.h"
#include "xengine.h"
#include "Utility.h"
#include "Model.h"

#if	!defined(MODELVIEW)
#include "XModel.h"
#include "roam.h"
#endif

#if !defined(TERRAIN_EDITOR)
#include "KGameSys.h"
#include "KGameSysex.h"
#include "sunlight.h"
#endif

#if !defined(MODELVIEW) && !defined(TERRAIN_EDITOR)
#include "MMap.h"
#endif

#define SLIDE_SLOPE	0.766f // Cos(40 degree)
#define OUTER_EXTENT (0.35f * METER)
#define OUTER_HEIGHT (0.90f * METER)
//#define INNER_EXTENT (0.05f * METER)
#define INNER_HEIGHT (0.70f * METER)
//#define MAX_SLOPE 0.29f // 73 degree
#define MAX_SLOPE 0.438f // 64 degree
// MAX_SLOPE < (OUTER_EXTENT - INNER_EXTENT) / sqrt(INNER_HEIGHT^2 + (OUTER_EXTENT - INNER_EXTENT)^2)
#define MIN_SLOPE 0.9f // 25 degree
#define	GAP	(0.01f * METER)
#define WATER_HEIGHT	(WATER_POS_Y - 0.5f * METER)
D3DXVECTOR3 OuterExtent(OUTER_EXTENT, 0.5f * OUTER_HEIGHT, OUTER_EXTENT); 
#if	defined(INNER_EXTENT)
D3DXVECTOR3 InnerExtent(INNER_EXTENT, 0.05f * METER, INNER_EXTENT);
#endif

#include "gamedata/GameCharacter.h"
#include "gamedata/GameUser.h"

namespace XCollision {
	float		T;
	CStaticModel *m_pModel;
	D3DXVECTOR3	m_vNormal;
	D3DXVECTOR3	C;
	D3DXVECTOR3 E;
	D3DXVECTOR3	V;
	D3DXVECTOR3	m_vCenter;
	D3DXVECTOR3	A0;
	D3DXVECTOR3	A1;
	D3DXVECTOR3	A2;
	D3DXVECTOR3 ABS_A0;
	D3DXVECTOR3 ABS_A1;
	D3DXVECTOR3 ABS_A2;
	D3DXVECTOR3	Cross;
	float	D;
}

namespace XEngine
{
	XNode m_root;
	XObject m_dummy;
	ACTION	m_nAction;
	BOOL	m_bGround;
	BOOL	m_bWall;
	D3DXVECTOR3	m_vGround(0, 1, 0);
	D3DXVECTOR3 m_vWall;
	D3DXVECTOR3 m_vVelocity;
}

namespace	YEngine
{
	YNode	m_rootA, m_rootB;
	YObject	m_dummyA, m_dummyB;
	CLink	m_linkPost;
	int	m_nState = ST_NOTHING;
}

namespace	ZEngine
{
	CLink	m_link;
}

namespace XSortCharacter
{
	CLink	m_link;
	FLOAT	m_fSort;
	CLink	*m_pLink;
}

namespace XSortTransparent
{
	CLink	m_link;
	FLOAT	m_fSort;
	CLink	*m_pLink;
}

void	XNode::Init()
{
	ASSERT(this != &XEngine::m_root);
	m_mask = m_child[0]->m_mask & m_child[1]->m_mask;
	DWORD bit =  m_child[0]->m_bit ^ m_child[1]->m_bit;
	
	for ( ;bit & m_mask; ) {
		m_mask <<= 1;
	}
	m_bit = m_child[0]->m_bit & m_mask;
	D3DXVECTOR3 l_min =  m_child[0]->m_vCenter -  m_child[0]->m_vExtent;
	D3DXVECTOR3 l_max =  m_child[0]->m_vCenter +  m_child[0]->m_vExtent;
	D3DXVECTOR3 r_min = m_child[1]->m_vCenter - m_child[1]->m_vExtent;
	D3DXVECTOR3 r_max = m_child[1]->m_vCenter + m_child[1]->m_vExtent;
	D3DXVECTOR3 vMin, vMax;
	D3DXVec3Minimize(&vMin, &l_min, &r_min);
	D3DXVec3Maximize(&vMax, &l_max, &r_max);
	m_vCenter = 0.5f * (vMin + vMax); 
	m_vExtent = vMax - m_vCenter;
	m_fRadius = D3DXVec3Length(&m_vExtent);

}

void	XNode::Init(XNode *node0, XNode *node1)
{
	if (node0->m_bit <= node1->m_bit) {
		m_child[0] = node0;
		m_child[1] = node1;
	}
	else {
		m_child[0] = node1;
		m_child[1] = node0;
	}
	node0->m_parent = node1->m_parent = this;
	Init();
}

void	XNode::SetCenter(const D3DXVECTOR3 &vCenter)
{
	m_vCenter = vCenter;

	ASSERT(vCenter.x >= -(1 << 16)+1 && vCenter.x <= (1 << 16)-1);
	ASSERT(vCenter.y >= -(1 << 16)+1 && vCenter.y <= (1 << 16)-1); 
	ASSERT(vCenter.z >= -(1 << 16)+1 && vCenter.z <= (1 << 16)-1); 
	DWORD x = (DWORD) floorf(m_vCenter.x);
	DWORD z = (DWORD) floorf(m_vCenter.z);
	m_bit = 0;
	DWORD mask = 0x8000;
	int shift = 16;
	for ( ; ; ) {
		m_bit |= (x & mask) << shift;
		m_bit |= (z & mask) << --shift;
		mask >>= 1;
		if (mask == 0)
			break;
	}
}

void	XNode::SetExtent(const D3DXVECTOR3 &vExtent, const D3DXMATRIX &matrix)
{
	ASSERT(vExtent.x >= 0 && vExtent.x <= (1 << 16) -1);
	ASSERT(vExtent.y >= 0 && vExtent.y <= (1 << 16) -1);
	ASSERT(vExtent.z >= 0 && vExtent.z <= (1 << 16) -1);
	m_vExtent.x = vExtent.x * fabsf(matrix._11) + vExtent.y * fabsf(matrix._21) + vExtent.z * fabsf(matrix._31);
	m_vExtent.y = vExtent.x * fabsf(matrix._12) + vExtent.y * fabsf(matrix._22) + vExtent.z * fabsf(matrix._32);
	m_vExtent.z = vExtent.x * fabsf(matrix._13) + vExtent.y * fabsf(matrix._23) + vExtent.z * fabsf(matrix._33);
}

void	XNode::RenderFlag(int flag)
{
	ASSERT(IsValidNode());
	if (flag > 0) {
		flag = XSystem::IsBoxIn(m_vCenter, m_vExtent, flag);
		if (flag < 0)
			return;
	}
	m_child[0]->RenderFlag(flag);
	m_child[1]->RenderFlag(flag);
}

void	XNode::RenderFlagDecal(int flag)
{
	if (flag > 0)
	{
		flag = XSystem::IsBoxIn(m_vCenter, m_vExtent, flag);
		if (flag < 0)
			return;
		
		if (XSystem::m_decalOrigin.x - XSystem::m_decalExtent.x > m_vCenter.x + m_vExtent.x || 
			XSystem::m_decalOrigin.x + XSystem::m_decalExtent.x < m_vCenter.x - m_vExtent.x)
			return;
		if (XSystem::m_decalOrigin.y - XSystem::m_decalExtent.y > m_vCenter.y + m_vExtent.y || 
			XSystem::m_decalOrigin.y + XSystem::m_decalExtent.y < m_vCenter.y - m_vExtent.y)
			return;
		if (XSystem::m_decalOrigin.z - XSystem::m_decalExtent.z > m_vCenter.z + m_vExtent.z || 
			XSystem::m_decalOrigin.z + XSystem::m_decalExtent.z < m_vCenter.z - m_vExtent.z)
			return;
	}

	m_child[0]->RenderFlagDecal(flag);
	m_child[1]->RenderFlagDecal(flag);
}

void	XNode::RenderFlagShadow(int flag)
{
	if (flag > 0) {
        // 박스 그림자 인지 판별
		flag = XSystem::IsBoxInShadow(m_vCenter, m_vExtent, flag);

		if (flag < 0)
			return;
	}

    // 그림자를 뿌릴 상태값 셋팅
	m_child[0]->RenderFlagShadow(flag);
	m_child[1]->RenderFlagShadow(flag);
}

template<int shift> __forceinline static BOOL DrawDecal(D3DXVECTOR3 &A0, D3DXVECTOR3 &ABS_A0, float E, 
									D3DXVECTOR3 &vCenter, D3DXVECTOR3 &m_vExtent, int &nFlags)
{
	if (nFlags & (3 << shift)) {
		float d = D3DXVec3Dot(&ABS_A0, &m_vExtent);
		float c = D3DXVec3Dot(&vCenter, &A0);
		if (nFlags & (1 << shift)) {
			if (c <= E - d) 
				nFlags &= ~(1 << shift);
			else if ( c >= E + d)
				return FALSE;
		}
		if (nFlags & (2 << shift)) {
			if (c <= -E - d) 
				return FALSE;
			else if ( c >= -E + d)
				nFlags &= ~(2 << shift);
		}
	}
	return TRUE;
}

int XNode::TestDecal(int nFlags)
{
	D3DXVECTOR3 vCenter = m_vCenter - XCollision::C;
	if (!::DrawDecal<0>(XCollision::A0, XCollision::ABS_A0, XCollision::E.x, vCenter, m_vExtent, nFlags))
		return -1;
	if (!::DrawDecal<2>(XCollision::A1, XCollision::ABS_A1, XCollision::E.y, vCenter, m_vExtent, nFlags))
		return -1;
	if (!::DrawDecal<4>(XCollision::A2, XCollision::ABS_A2, XCollision::E.z, vCenter, m_vExtent, nFlags))
		return -1;
	return nFlags;
}

void	XNode::DrawDecal(int nFlags)
{
	if (nFlags && (nFlags = TestDecal(nFlags)) < 0)
		return;
	m_child[0]->DrawDecal(nFlags);
	m_child[1]->DrawDecal(nFlags);
}

void	XNode::CollidePoint()
{
	if (!TestPoint())
		return;
	m_child[0]->CollidePoint();
	m_child[1]->CollidePoint();
}

void	XNode::CollideRect()
{
	if (!TestRect())
		return;
	m_child[0]->CollideRect();
	m_child[1]->CollideRect();
}

#if 0
void	XNode::IntersectBox()
{
	if (!TestBox())
		return;
	m_child[0]->IntersectBox();
	m_child[1]->IntersectBox();
}
#endif

void	XNode::CollideBox()
{
    // 자식 0번과 1번을 제귀적으로 충돌 체크한다.
	if (!TestBox())
		return;
	m_child[0]->CollideBox();
	m_child[1]->CollideBox();
}

inline void	YNode::InitA()
{
	ASSERT(this != &YEngine::m_rootA);
	m_mask = m_child[0]->m_mask & m_child[1]->m_mask;
	DWORD bit =  m_child[0]->m_bit ^ m_child[1]->m_bit;
	
	for ( ;bit & m_mask; ) {
		m_mask <<= 1;
	}
	m_bit = m_child[0]->m_bit & m_mask;
	D3DXVECTOR2 l_min =  m_child[0]->m_vYCenter -  m_child[0]->m_vYExtent;
	D3DXVECTOR2 l_max =  m_child[0]->m_vYCenter +  m_child[0]->m_vYExtent;
	D3DXVECTOR2 r_min = m_child[1]->m_vYCenter - m_child[1]->m_vYExtent;
	D3DXVECTOR2 r_max = m_child[1]->m_vYCenter + m_child[1]->m_vYExtent;
	D3DXVECTOR2 vMin, vMax;
	D3DXVec2Minimize(&vMin, &l_min, &r_min);
	D3DXVec2Maximize(&vMax, &l_max, &r_max);
	m_vYCenter = 0.5f * (vMin + vMax); 
	m_vYExtent = vMax - m_vYCenter;

}

inline void	YNode::InitB()
{
	ASSERT(this != &YEngine::m_rootB);
	m_mask = m_child[0]->m_mask & m_child[1]->m_mask;
	DWORD bit =  m_child[0]->m_bit ^ m_child[1]->m_bit;
	
	for ( ;bit & m_mask; ) {
		m_mask <<= 1;
	}
	m_bit = m_child[0]->m_bit & m_mask;
	D3DXVECTOR2 l_min =  m_child[0]->m_vYCenter -  m_child[0]->m_vYExtent;
	D3DXVECTOR2 l_max =  m_child[0]->m_vYCenter +  m_child[0]->m_vYExtent;
	D3DXVECTOR2 r_min = m_child[1]->m_vYCenter - m_child[1]->m_vYExtent;
	D3DXVECTOR2 r_max = m_child[1]->m_vYCenter + m_child[1]->m_vYExtent;
	D3DXVECTOR2 vMin, vMax;
	D3DXVec2Maximize(&vMin, &l_min, &r_min);
	D3DXVec2Minimize(&vMax, &l_max, &r_max);
	m_vYCenter = 0.5f * (vMin + vMax); 
	m_vYExtent = vMax - m_vYCenter;
	if (m_vYExtent.x <= 0 || m_vYExtent.y <= 0)
		m_vYExtent.x = m_vYExtent.y = 0;
}

inline void	YNode::InitA(YNode *node0, YNode *node1)
{
	if (node0->m_bit <= node1->m_bit) {
		m_child[0] = node0;
		m_child[1] = node1;
	}
	else {
		m_child[0] = node1;
		m_child[1] = node0;
	}
	node0->m_parent = node1->m_parent = this;
	InitA();
}

inline void	YNode::InitB(YNode *node0, YNode *node1)
{
	if (node0->m_bit <= node1->m_bit) {
		m_child[0] = node0;
		m_child[1] = node1;
	}
	else {
		m_child[0] = node1;
		m_child[1] = node0;
	}
	node0->m_parent = node1->m_parent = this;
	InitB();
}

void	YNode::Enter()
{
	if (IsInside()) {
		YNode *child = m_child[1]; // this can be deleted
		m_child[0]->Enter();
		child->Enter();
	}
}

void	YNode::Leave()
{
	if (!IsInside()) {
		YNode *child = m_child[1];
		m_child[0]->Leave();
		child->Leave();
	}
}

XObject::XObject()
{
	m_parent = 0;
	m_mask = 0xffffffff;
	m_child[0] = 0;
	m_child[1] = 0;
}

void	XObject::OnInsertObject()
{
#ifndef TERRAIN_EDITOR
	MMap::InsertObject(this);
#endif
}

#ifndef TERRAIN_EDITOR
void	XObject::OnPreRender()
{
	if ((XSystem::m_dwFlags & (XSystem::USE_GLOBAL_LIGHT | XSystem::USE_PARENT_LIGHT)) == 0)
		XSystem::SetGlobalLight();
}
#endif

YObject::YObject()
{
	m_parent = 0;
	m_mask = 0xffffffff;
	m_child[0] = 0;
	m_child[1] = 0;
}

void	YObject::SetYCenter(const D3DXVECTOR2 &vCenter)
{
	m_vYCenter = vCenter;

	DWORD x = (DWORD) floorf(m_vYCenter.x);
	DWORD y = (DWORD) floorf(m_vYCenter.y);
	m_bit = 0;
	DWORD mask = 0x8000;
	int shift = 16;
	for ( ; ; ) {
		m_bit |= (x & mask) << shift;
		m_bit |= (y & mask) << --shift;
		mask >>= 1;
		if (mask == 0)
			break;
	}
}

void	XCollision::SetClsPoint(float t)
{
	if (XEngine::m_nAction & XEngine::LOW_FLOOR) {
		return;
	}
	XCollision::C += XCollision::V * (t - 1);
	XCollision::V *= t;
	XCollision::T *= t;

	XCollision::E.x = fabsf(XCollision::V.x);
	XCollision::E.y = fabsf(XCollision::V.y);
	XCollision::E.z = fabsf(XCollision::V.z);
}

void	XCollision::SetClsRect(float t)
{
	XCollision::V *= t;
	XCollision::T *= t;

	XCollision::C = XCollision::m_vCenter + XCollision::V;
	XCollision::E.x = fabsf(XCollision::A0.x) + fabsf(XCollision::A1.x) + fabsf(XCollision::V.x);
	XCollision::E.y = fabsf(XCollision::A0.y) + fabsf(XCollision::A1.y) + fabsf(XCollision::V.y);
	XCollision::E.z = fabsf(XCollision::A0.z) + fabsf(XCollision::A1.z) + fabsf(XCollision::V.z);
	XCollision::Cross *= t;  
}

void	XEngine::Init()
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

void	XEngine::InsertObject(XObject *obj)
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
#if !defined(MODELVIEW) && !defined(TERRAIN_EDITOR)
	if (MMap::IsLoaded()) {
		obj->OnInsertObject();
		obj->OnCollectLight();
	}
#endif
}

void	XEngine::RemoveObject(XObject *obj)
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
#if !defined(MODELVIEW) && !defined(TERRAIN_EDITOR)
	if (MMap::IsLoaded())
		MMap::RemoveObject(obj);
#endif
}

void	XEngine::MoveObject(XObject *obj, const D3DXVECTOR3 &vNew)
{
	ASSERT(obj->m_parent);
	DWORD bit = obj->m_bit;
	D3DXVECTOR3 vOld = obj->m_vCenter;
	obj->SetCenter(vNew);
	bit ^= obj->m_bit;
	if (bit == 0 && fabsf(vNew.y - vOld.y) < 1.0f) {
		obj->m_vCenter = vOld;
		return;
	}
	XNode *parent = obj->m_parent;

    if (!parent) return;

	XNode *grand_parent = parent->m_parent;
	if (parent->m_mask & bit) {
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
		
		for ( ; ; ) {
			if ((grand_parent->m_mask & bit) == 0)
				break;
			grand_parent->Init();
			ASSERT(grand_parent->m_child[0]->IsValidNode());
			ASSERT(grand_parent->m_child[1]->IsValidNode());
			grand_parent = grand_parent->m_parent;
		}
		ASSERT(grand_parent->m_child[0]->IsValidNode());
		ASSERT(grand_parent->m_child[1]->IsValidNode());
		XNode *uncle = (!(obj->m_bit & (-(int)grand_parent->m_mask >> 1))) ? grand_parent->m_child[0] : grand_parent->m_child[1];
		for ( ; ((obj->m_bit ^ uncle->m_bit) & uncle->m_mask) == 0 && uncle->m_child[0]; )  {
			uncle = (!(uncle->m_bit & (-(int)uncle->m_mask >> 1))) ? uncle->m_child[0] : uncle->m_child[1];
		}
		grand_parent = uncle->m_parent;
		parent->m_parent = grand_parent;
		if (grand_parent->m_child[0] == uncle) 
			grand_parent->m_child[0] = parent;
		else
			grand_parent->m_child[1] = parent;
		parent->Init(uncle, obj);
		ASSERT(parent->m_child[0]->IsValidNode());
		ASSERT(parent->m_child[1]->IsValidNode());
	}
	else
		parent->Init();
	for ( ;  ; ) {
		// check grand_parent is superset of union obj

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

		// check new grandparent is superset of old deleted obj
		if (vExtent.x >= obj->m_vExtent.x + fabsf(vCenter.x - vOld.x)
			&& vExtent.y >= obj->m_vExtent.y + fabsf(vCenter.y - vOld.y)
			&& vExtent.z >= obj->m_vExtent.z + fabsf(vCenter.z - vOld.z)
			// and old grandparent is superset of new inserted obj
			&& grand_parent->m_vExtent.x >= obj->m_vExtent.x + fabsf(grand_parent->m_vCenter.x - vNew.x)
			&& grand_parent->m_vExtent.y >= obj->m_vExtent.y + fabsf(grand_parent->m_vCenter.y - vNew.y)
			&& grand_parent->m_vExtent.z >= obj->m_vExtent.z + fabsf(grand_parent->m_vCenter.z - vNew.z))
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
#if !defined(MODELVIEW) && !defined(TERRAIN_EDITOR)
    // 던전이 로딩되어 있다면
	if (MMap::IsLoaded()) 
    {
		MMap::RemoveObject(obj);
		MMap::InsertObject(obj);
		obj->OnCollectLight();
	}
#endif
}

#if	!defined(MODELVIEW) && !defined(TERRAIN_EDITOR)
void	XEngine::Render()
{
	XSystem::m_nRenderNumber++;
	XSystem::m_pDevice->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_POINT);
	XSystem::m_pDevice->SetSamplerState(1, D3DSAMP_MIPFILTER, D3DTEXF_POINT);

#ifdef GAME
	XSystem::SetFog();
#endif

	XSortTransparent::Init();
	XSortCharacter::Init();

	m_nAction = RENDER;
#ifndef	_SOCKET_TEST
	if (XSystem::m_dwFlags & XSystem::EDIT_MODE) {
		m_root.m_child[0]->RenderFlag(0x3f);
	}
	else 
#endif
	if (MMap::IsLoaded())
	{		
        // 던전 맵과 던전 오브젝트를 랜더링한다.
		MMap::RenderMap();
		MMap::RenderObject();
	}
	else
	{
		m_root.m_child[0]->RenderFlag(0x3f);
	}

	XSortCharacter::Flush();
	XSortTransparent::Flush();

	XSystem::m_pDevice->SetRenderState( D3DRS_FOGENABLE, FALSE);
}

#ifndef _SOCKET_TEST
void	XEngine::RenderSvMap()
{
	MMap::RenderSvMap();
}
#endif

void	XEngine::RenderWater()
{
	XSystem::m_nRenderNumber++;
	XSystem::m_pDevice->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_POINT);

#ifdef GAME
	XSystem::SetFog();	
#endif

	XSortTransparent::Init();
	//XSortCharacter::Init();
	m_nAction = RENDER_WATER;	
	/*
	D3DMATERIAL9 material = XSystem::m_material;
	XSystem::m_material.Diffuse.r *= 0.5f;
	XSystem::m_material.Diffuse.g *= 0.75f;
	XSystem::m_material.Ambient.r *= 0.5f;
	XSystem::m_material.Ambient.g *= 0.75f;
    XSystem::m_pDevice->SetMaterial(&XSystem::m_material);*/		

	if (MMap::IsLoaded())
	{
		if (!MMap::m_pCameraLeaf)
		{
			m_root.m_child[0]->RenderFlag(0x3f);
		}
		else
		{
			MMap::RenderMap();
			MMap::RenderObject();
		}		
	}
	else
	{
		m_root.m_child[0]->RenderFlag(0x3f);
	}	
		
	//XSortCharacter::Flush();
	XSortTransparent::Flush();
	
    //XSystem::m_pDevice->SetMaterial(&material);
	//XSystem::SetMaterial(material);

	XSystem::m_pDevice->SetRenderState(D3DRS_FOGENABLE,FALSE);
}
#endif

//#include "GameData/GameCharacter.h"

#if !defined(MODELVIEW) && !defined(TERRAIN_EDITOR)
void	XEngine::RenderShadow()
{
	m_nAction = RENDER_SHADOW;
	m_root.m_child[0]->RenderFlagShadow(0x3ff);
}
#endif

#if !defined(MODELVIEW) && !defined(TERRAIN_EDITOR)
void	XEngine::DrawDecal()
{
	//XCollision::A0 = *(D3DXVECTOR3 *) &matrix._11 * extent.x;
	//XCollision::A1 = *(D3DXVECTOR3 *) &matrix._21 * extent.y;
	//XCollision::A2 = *(D3DXVECTOR3 *) &matrix._31 * extent.z;
	//XCollision::C = *(D3DXVECTOR3 *) &matrix._41;
	//XSystem::m_pDecal

	// A0, A1, A2 is orthogonal

	m_nAction = DRAW_DECAL;
	XSystem::m_pDevice->SetTransform(D3DTS_WORLD,  &XSystem::m_mIdentity);
	XSystem::LockVertex();

	
	XCollision::ABS_A0.x = fabsf(XCollision::A0.x);
	XCollision::ABS_A0.y = fabsf(XCollision::A0.y);
	XCollision::ABS_A0.z = fabsf(XCollision::A0.z);

	XCollision::ABS_A1.x = fabsf(XCollision::A1.x);
	XCollision::ABS_A1.y = fabsf(XCollision::A1.y);
	XCollision::ABS_A1.z = fabsf(XCollision::A1.z);

	XCollision::ABS_A2.x = fabsf(XCollision::A2.x);
	XCollision::ABS_A2.y = fabsf(XCollision::A2.y);
	XCollision::ABS_A2.z = fabsf(XCollision::A2.z);

	XCollision::E.x = D3DXVec3Length(&XCollision::A0);
	XCollision::E.y = D3DXVec3Length(&XCollision::A1);
	XCollision::E.z = D3DXVec3Length(&XCollision::A2);

	m_root.m_child[0]->DrawDecal(0x3f);

	XSystem::UnlockVertex();
}

#endif

void XEngine::RenderDecal()
{
	m_nAction = RENDER_DECAL;
	m_root.m_child[0]->RenderFlagDecal(0x3ff);	
}

/**
 *  인자1에서 인자2를 더한 값과의 사이에 임의의 물체가 충돌하는지 체크
 * \param &point 포인트1
 * \param &velocity 포인트2
 * \return 접속 유무
 */
BOOL	XEngine::CollidePoint(const D3DXVECTOR3 &point, const D3DXVECTOR3 &velocity)
{
	XCollision::T = (m_nAction & LOW_FLOOR) ? 0 : 1.0f;
	XCollision::V = velocity * 0.5f;
	XCollision::C = point + XCollision::V;
	XCollision::E.x = fabsf(XCollision::V.x);
	XCollision::E.y = fabsf(XCollision::V.y);
	XCollision::E.z = fabsf(XCollision::V.z);
	m_root.m_child[0]->CollidePoint();
	return XCollision::T < 1.0f;
}

BOOL	XEngine::CollideRect(const D3DXVECTOR3 &center, const D3DXVECTOR3 &a0, 
							 const D3DXVECTOR3 &a1, const D3DXVECTOR3 &velocity)
{
	D3DXVECTOR3 cross0, cross1;

	XCollision::T = 1.0f;
	XCollision::A0 = a0;
	XCollision::A1 = a1;
	XCollision::V = velocity * 0.5f;
	XCollision::m_vCenter = center;
	XCollision::C = XCollision::m_vCenter + XCollision::V;
	// X
	XCollision::E.x = fabsf(XCollision::A0.x) + fabsf(XCollision::A1.x) + fabsf(XCollision::V.x);
	// Y
	XCollision::E.y = fabsf(XCollision::A0.y) + fabsf(XCollision::A1.y) + fabsf(XCollision::V.y);
	// Z
	XCollision::E.z = fabsf(XCollision::A0.z) + fabsf(XCollision::A1.z) + fabsf(XCollision::V.z);
	
	D3DXVec3Cross(&cross0, &XCollision::A0, &XCollision::V);
	D3DXVec3Cross(&cross1, &XCollision::A1, &XCollision::V);
	// V Cross X
	XCollision::Cross.x = fabsf(cross0.x) + fabsf(cross1.x);  
	// V Cross Y
	XCollision::Cross.y = fabsf(cross0.y) + fabsf(cross1.y);  
	// V Cross Z
	XCollision::Cross.z = fabsf(cross0.z) + fabsf(cross1.z);  
	m_root.m_child[0]->CollideRect();
	return XCollision::T < 1.0f;
}

#if 0
BOOL	XEngine::IntersectBox(const D3DXMATRIX &matrix, const D3DXVECTOR3 &extent)
{
	XCollision::T = 1.0f;
	XCollision::A0 = *(D3DXVECTOR3 *) &matrix._11 * extent.x;
	XCollision::A1 = *(D3DXVECTOR3 *) &matrix._21 * extent.y;
	XCollision::A2 = *(D3DXVECTOR3 *) &matrix._31 * extent.z;
	XCollision::C = *(D3DXVECTOR3 *) &matrix._41;
	XCollision::E.x = fabsf(XCollision::A0.x) + fabsf(XCollision::A1.x) + fabsf(XCollision::A2.x);
	XCollision::E.y = fabsf(XCollision::A0.y) + fabsf(XCollision::A1.y) + fabsf(XCollision::A2.y);
	XCollision::E.z = fabsf(XCollision::A0.z) + fabsf(XCollision::A1.z) + fabsf(XCollision::A2.z);
	m_root.m_child[0]->IntersectBox();
	return XCollision::T < 1.0f;
}
#endif

/**
 *  OBB 박스 단위의 충돌 유무 체크 (자세한 사항은 리얼타임렌더링 660 쪽을 참고해라)
 * \param &matrix 오브젝트 매트릭스(캐릭터)
 * \param &extent 충돌 박스 면적 (이값을 고정시킨것은 아마 충돌 크기를 고정시켜 부하를 줄이기 위함일 것이다.)
 * \param &velocity 이동량
 * \return 충돌 유무
 */
BOOL	XEngine::CollideBox(const D3DXMATRIX &matrix, const D3DXVECTOR3 &extent, const D3DXVECTOR3 &velocity)
{
    // 박스 충돌 제반 사항 입력
	XCollision::T = 1.0f;

    // OBB 박스 충돌을 물체를 중심으로 한 U, V, W 축 방향 계산.    
	XCollision::A0 = *(D3DXVECTOR3 *) &matrix._11 * extent.x;
	XCollision::A1 = *(D3DXVECTOR3 *) &matrix._21 * extent.y;
	XCollision::A2 = *(D3DXVECTOR3 *) &matrix._31 * extent.z;

    // OBB 반지름 계산
	XCollision::V = velocity * 0.5f;

	XCollision::m_vCenter = *(D3DXVECTOR3 *) &matrix._41;

	XCollision::C = XCollision::m_vCenter + XCollision::V;

    // OBB 박스 각축 투영 반지름 계산!
	XCollision::E.x = fabsf(XCollision::A0.x) + fabsf(XCollision::A1.x) + fabsf(XCollision::A2.x) + fabsf(XCollision::V.x);
	XCollision::E.y = fabsf(XCollision::A0.y) + fabsf(XCollision::A1.y) + fabsf(XCollision::A2.y) + fabsf(XCollision::V.y);
	XCollision::E.z = fabsf(XCollision::A0.z) + fabsf(XCollision::A1.z) + fabsf(XCollision::A2.z) + fabsf(XCollision::V.z);

    // 충돌 체크
	m_root.m_child[0]->CollideBox();

    // 결과 출력
	return XCollision::T < 1.0f;
}

#if	!defined(MODELVIEW)
/**
 *  마우스 픽업을 처리한다.
 * \param *out 
 * \param &from 
 * \param &to 
 * \param action 
 * \return 
 */
BOOL	XEngine::Pick(D3DXVECTOR3 *out, const D3DXVECTOR3 &from, const D3DXVECTOR3 &to, ACTION action)
{
	m_nAction = action;
	D3DXVECTOR3 velocity = to - from;
	BOOL bCollide = FALSE;
	
    // 충돌점 유무를 얻는다.
    bCollide = CollidePoint(from, velocity);
	
    // 충돌시 충돌? 한다.
	if (bCollide)
		velocity *= XCollision::T;

    // 지형과 충돌을 체크한다.
    // 던전시는 무조건 false
	if (Terrain::CollidePoint(from, velocity)) {
		bCollide = TRUE;
		velocity *= Terrain::T;
		XCollision::T *= Terrain::T;
		XCollision::m_pModel = 0;
	}
#if 0
	if ((m_nAction & CAMERA) &&
        from.y + velocity.y < WATER_POS_Y) {
		float T = (from.y > WATER_POS_Y || velocity.y > 0) ? (WATER_POS_Y - from.y) / velocity.y : 0;
		velocity *= T;
		XCollision::T *= T;
		XCollision::m_pModel = 0;
		bCollide = TRUE;
	}
#endif
    
	if (bCollide) 
    {
		*out = from + velocity;
		return TRUE;
	}
	else
		return FALSE;
}
#endif

/**
 *  플레이어의 움직임 제어 함수
 * \param *out 최종 이동 위치 벡터
 * \param &matrix 현재 위치 정보
 * \param speed 이동 속도
 * \param t 경과 시간
 * \param *on_ground 땅에 접촉유무?
 * \return 최종 결과값 0 or 1 or -1
 */
int		XEngine::MovePlayer(D3DXVECTOR3 *out, const D3DXMATRIX &matrix, float speed, float t, BOOL *on_ground)
{

#if	defined(MODELVIEW)
	return FALSE;
#else

    #ifdef	_DEBUG
	BOOL	&m_bGround = XEngine::m_bGround;
	BOOL	&m_bWall = XEngine::m_bWall;
	D3DXVECTOR3 &m_vGround = XEngine::m_vGround;
	D3DXVECTOR3 &m_vWall = XEngine::m_vWall;
	D3DXVECTOR3 &m_vVelocity = XEngine::m_vVelocity;
    #endif

    // 현재 상태 설정 설정하지 않으면 컬리젼이 되지 않는다!!
	m_nAction = COLLISION;

    // 움직임 간격인듯?
	if (t > 0.5f)
		t = 0.5f;

	BOOL	bMove = FALSE;
	BOOL	bStop = TRUE;

	D3DXMATRIXA16 mat = matrix;

    // 위치를 보정
	mat._42 += INNER_HEIGHT + 0.5f * OUTER_HEIGHT; 

	for (int count = 10 ; ; ) 
    {
        // 경과시간이 0 일때?
        // 경과 시간 없이 최소 10번이상 하지 못한다.?
		if (t <= 0 || --count < 0) 
        {
			bStop = FALSE;
			break;
		}

		D3DXVECTOR3 velocity;
		BOOL	bWall = 0;

        //////////////////////////////////////////////////////////////////////////
        // 픽업된 타켓이 땅에 있다면?
        // 이동량 을 계산하는듯
        //////////////////////////////////////////////////////////////////////////
		if (m_bGround) 
        {
            // 스피드가 없을시 무시
			if (speed == 0) 
				break;

            // 이동량을 추출한다.
            m_vVelocity = D3DXVECTOR3(-matrix._31, 0, -matrix._33);

			// slide 
			D3DXVECTOR3 dir(m_vGround.y * m_vVelocity.x, 
                            -m_vVelocity.x * m_vGround.x - m_vVelocity.z * m_vGround.z, 
				            m_vGround.y * m_vVelocity.z);

            // 방량을 통해 최종 이동량 계산?
			// dir is perpendicular to  m_vGround, projection of dir to xz plane is parellal to dir
			m_vVelocity = dir * ((m_vVelocity.x * dir.x + m_vVelocity.z * dir.z) / D3DXVec3LengthSq(&dir));

			D3DXVECTOR3 vNormal(0, 0, 0);   // 방향
			float dot;  // 내적?
            
            //////////////////////////////////////////////////////////////////////////
            // 벽이 있을 때 양 사이드로 갭만큼 이동 시켜준다.
			if (m_bWall &&                                          // 벽이 있고
                (dot = D3DXVec3Dot(&m_vVelocity, &m_vWall)) < 0 &&  // 내가 이동하려는 방향과 벽이 반대 로 있고
				dot * dot < D3DXVec3LengthSq(&m_vVelocity) * 0.99f) // ?
            {
				D3DXVec3Cross(&dir, &m_vGround, &m_vWall);

				float fLengthSq = D3DXVec3LengthSq(&dir);   // 방향 제곱

				if (fLengthSq > 0.01f) // 제곱이 0.01이상일 때 갭 만큼 이동시켜준다?
                {
					m_vVelocity = dir * (D3DXVec3Dot(&m_vVelocity, &dir) / fLengthSq);
					vNormal = m_vWall * GAP;
				}
			}

            // 이동량에 스피드를 곱해준다.
			m_vVelocity *= speed;
			velocity = m_vVelocity * t + vNormal;

            // 이동량을 통해 장애물 유무 체크
            bWall = CollideBox(mat, OuterExtent, velocity);

            // 이동량이 엄청 적을 때(벽이 있거나 등)
			if (XCollision::T < 0.01f) 
            {
                // 장애물이 없을 때 벽의 방향은 노멀 방향과 같게 해준다.
				if (!m_bWall) 
                {
                    // 장애물이 있다고 설정하고 벽의 방향을 설정한다.
					D3DXVec3Normalize(&m_vWall, &XCollision::m_vNormal);
					m_bWall = TRUE;
					continue;
				}

                // 장애물이 있을 때 스무스 이동
				D3DXVECTOR3 vVelocity = D3DXVECTOR3(-matrix._31, 0, -matrix._33);
                
				float dot = vVelocity.z * m_vWall.x - vVelocity.x * m_vWall.z;
				if (dot >= 0) 
                {
					m_vVelocity.x  = (vVelocity.x - vVelocity.z) * (-SQRT_TWO / 2.0f);
					m_vVelocity.y  = 0;
					m_vVelocity.z  = (vVelocity.x + vVelocity.z) * (-SQRT_TWO / 2.0f);
				}
				else {
					m_vVelocity.x  = (vVelocity.x + vVelocity.z) * (-SQRT_TWO / 2.0f);
					m_vVelocity.y  = 0;
					m_vVelocity.z  = (-vVelocity.x + vVelocity.z) * (-SQRT_TWO / 2.0f);
				}
				D3DXVECTOR3 dir(m_vGround.y * m_vVelocity.x, -m_vVelocity.x * m_vGround.x - m_vVelocity.z * m_vGround.z, 
					m_vGround.y * m_vVelocity.z);
				m_vVelocity = dir * ((m_vVelocity.x * dir.x + m_vVelocity.z * dir.z)/D3DXVec3LengthSq(&dir));
				m_vVelocity *= speed * 0.5f;
				velocity = m_vVelocity * t;

                // 이동량을 통해 장애물 유무 체크
                bWall = CollideBox(mat, OuterExtent, velocity);

				if (XCollision::T < 0.01f) 
                {
                    // 장애물이 없게 한다
					m_bWall = FALSE;
					break;
				}
			}
		}
        //////////////////////////////////////////////////////////////////////////
        // 픽업된 타켓이 땅에 없고 벽에 있다면
        //////////////////////////////////////////////////////////////////////////
		else if (m_bWall) 
        {
            // 최소 이동량 계산
			m_vVelocity = D3DXVECTOR3(0, -4.0f * METER, 0);
            
			if (m_vWall.y > 0 && m_vWall.y < MIN_SLOPE) 
            {
				m_vVelocity -= m_vWall * (m_vWall.y * -4.0f * METER) /*D3DXVec3Dot(&m_vWall, m_vVelocity)*/;
				velocity = m_vVelocity * t + m_vWall * GAP;
			}
			else {
				velocity = m_vVelocity * t;
			}

            // 벽 체크
			bWall = CollideBox(mat, OuterExtent, velocity);

            // 이동 재 설정
			if (XCollision::T < 0.01f) 
            {
				m_vGround = D3DXVECTOR3(0, 1, 0);
				m_bGround = TRUE;
				continue;
			}
		}
        //////////////////////////////////////////////////////////////////////////
        // 픽업된 타켓이 땅에 있지 않고 벽에도 있지 않는 경우
        //////////////////////////////////////////////////////////////////////////
		else
        {
			// 땅에 있지 않다고 판단되었을 경우 t 가 너무 커져버리면 mat._42 의 위치가 땅에 박혀져버리는 현상이 일어나게된다.
			float dv = 0.5f * 9.8f * METER * t;

			velocity = D3DXVECTOR3(m_vVelocity.x, m_vVelocity.y - dv, m_vVelocity.z);

			m_vVelocity.y = velocity.y - dv;

			velocity *= t;

            // 벽체크
			bWall = CollideBox(mat, OuterExtent, velocity);
		}

        //////////////////////////////////////////////////////////////////////////
        // 땅처리 후 높이 처리
		D3DXVECTOR3 vPos = *(D3DXVECTOR3 *) &mat._41;

        // 현재 위치에 이동량을 더해서 위치값에 넌는다.
		*(D3DXVECTOR3 *) &mat._41 += velocity * XCollision::T;

        // 지형의 총 높이를 얻어온다.
		float height = Terrain::GetHeight(mat._41, mat._43);

        // 이동 전 높이 보다 이동 후 높이가 높다면
        // 필드 일때
		if (height > vPos.y)
        {
			// prevent too much height increase
			XCollision::T *= (0.5f * OUTER_HEIGHT + INNER_HEIGHT) / (height - vPos.y + (0.5f * OUTER_HEIGHT + INNER_HEIGHT));
			*(D3DXVECTOR3 *) &mat._41 = vPos + velocity * XCollision::T;
			height = Terrain::GetHeight(mat._41, mat._43);
			bWall = FALSE;
		}
        
        // 물높이에서 INNER_HEIGHT를 빼면 최소 높이가 나온다.
        // 이 최소 높이만큼 밖에 이동하지 못한다.(게임내 필드에서)        
        // 물 안 높이 INNER_HEIGHT
        // 물 밖 높이 OUTER_HEIGHT

        // 필드안
		if (height < WATER_HEIGHT - INNER_HEIGHT) 
        {
			D3DXVECTOR3 vWall = m_vWall;
			float	T = t;

            // 현재 높이에서 물 높이에서 밖의 높이의 절반을 더한 값
            // 아마 현재 들어온 물 깊이 ?
			D3DXVECTOR3 vDown(0, WATER_HEIGHT + 0.5f * OUTER_HEIGHT - mat._42, 0);           

            // 0 이상일 경우는 필드일 경우이다.
			if (vDown.y >= 0) 
            {
rollback:
				*(D3DXVECTOR3 *) &mat._41 = vPos;
				t = T;
				m_vWall = vWall;

                // 땅일 경우 정지
                // 물 끝에 가 있으므로 당연히 정지해야 한다.
				if (m_bGround)
                {
					break;
				}
                // 벽일 경우 
				else if (m_bWall) 
                {
                    // 땅의 높이를 설정하고 땅이라 한다.
                    // 아마 정지 시키기 위한 것인듯
					m_vGround = D3DXVECTOR3(0, 1, 0);
					m_bGround = TRUE;
					continue;
				}
				else // 기타
                {
                    // 기타는 다 벽으로 처리 해버린다?
					m_vWall = D3DXVECTOR3(0, 0, 0); // special case
					m_bWall = TRUE;
					continue;
				}
			}

            // 0 이하 일 경우는 던전일 경우이다.
            // 벽이 있다면 이동시킨다?
			if (bWall) 
            {
                // 노멀값으로 벽을 초기화
				D3DXVec3Normalize(&m_vWall, &XCollision::m_vNormal);

                // t 값 셋팅
				t *= (1.0f - XCollision::T);
			}
			else
                // 나머지는 0
				t = 0;

    #if defined(INNER_EXTENT)
			mat._42 += -0.5f * OUTER_HEIGHT + 0.05f * METER;
			BOOL bCollide = CollideBox(mat, InnerExtent, vDown);
			mat._42 += 0.5f * OUTER_HEIGHT - 0.05f * METER;
			if (!bCollide) 
    #else
            // 현재 위치에서 vDown 아래에 충돌 체크
			if (!CollidePoint(D3DXVECTOR3(mat._41, mat._42 - 0.5f * OUTER_HEIGHT, mat._43), vDown)) 
    #endif
                // 땅과 충돌이 안되면 롤백 쪽으로 처리 해버린다.
				goto rollback;

			XCollision::T *= vDown.y * (-1.0f / INNER_HEIGHT);
			m_bWall = bWall;

			if (XCollision::T < 1.0f)
            {
				goto collide;
            }
			else
				goto not_collide;
		} // end if (height < WATER_HEIGHT - INNER_HEIGHT)
		else 
        {
            // 벽이 있다면
			if (bWall)
            {
                // 벽의 방향 설정
				D3DXVec3Normalize(&m_vWall, &XCollision::m_vNormal); //diob=충돌

                // t에 역값 입력?
				t *= (1.0f - XCollision::T);
			}
			else
				t = 0;
		} // end else

    #if	defined(INNER_EXTENT)
		mat._42 += -0.5f * OUTER_HEIGHT + 0.05f * METER;
		BOOL bCollide = CollideBox(mat, InnerExtent, D3DXVECTOR3(0, -INNER_HEIGHT, 0));
		mat._42 += 0.5f * OUTER_HEIGHT - 0.05f * METER;
		if (bCollide) 
    #else
        // 경사진 땅이나 그런걸 위해 체크 하는듯? 충돌 체크를 한다.
		if (
            CollidePoint(
                         D3DXVECTOR3(mat._41, mat._42 - (0.5f * OUTER_HEIGHT), mat._43), // 현재 위치에 오프셋?
                         D3DXVECTOR3(0, -INNER_HEIGHT - 0.01f, 0) // 최소 높이에 오프셋?
                         )
            )
    #endif
		{
//////////////////////////////////////////////////////////////////////////
// 땅과 충돌되었을 경우 일반 필드에선 오브젝트에 컬리전 정보가 있는 물체랑 충돌시 캐릭터를 위로 올려준다.
//                                    컬리전 정보가 XCollision::T로 오는것 같다.
//                      던전에서는 기본적으로 충돌 처리를 이곳으로 해서 높이값을 정한다.
//
collide:
            // 높이값 만큼 내부 높이를 곱해 더한다.
			mat._42 += INNER_HEIGHT - XCollision::T * INNER_HEIGHT;

            // 땅의 방향 변경
			D3DXVec3Normalize(&m_vGround, &XCollision::m_vNormal);

            // 슬러프 설정?
			if (m_vGround.y < MAX_SLOPE) 
				m_vGround = D3DXVECTOR3(0,1,0);	// prohibit sliding

            // 땅 설정
			m_bGround = TRUE;
		}
		else 
        {
//////////////////////////////////////////////////////////////////////////
// 땅과 충돌되지 않았을 경우 던전에서는 height값이 0이므로 계속 떨어진다.
//                           일반 필드에선 기본 위치 height값으로 기본적으로 정한다.
not_collide:
            // 땅이 아니다
			m_bGround = FALSE;
		}

        // 내부 높이에 외부 높이의 절반을 더한다?        
		height += INNER_HEIGHT + 0.5f * OUTER_HEIGHT;

        //////////////////////////////////////////////////////////////////////////
        // 계산한 위치가 현재 위치보다 높거나 같다면
        //////////////////////////////////////////////////////////////////////////
		if (height >= mat._42) 
        {
			mat._42 = height;

            // 땅의 방향 설정?
            D3DXVec3Normalize(&m_vGround, &Terrain::m_vNormal);

			m_bGround = TRUE;

    #ifdef	SLIDE_SLOPE
			if (m_vGround.y < SLIDE_SLOPE && 
                height > WATER_HEIGHT + INNER_HEIGHT * 2.0f + OUTER_HEIGHT) 
            {
				m_bGround = FALSE;
				m_bWall = TRUE;
				m_vWall = m_vGround;
				bMove = TRUE;
				if (t <= 0) 
					break;
				continue;
			}
    #endif
		}

        //////////////////////////////////////////////////////////////////////////
        // 땅에 붙어 있다면?
        //////////////////////////////////////////////////////////////////////////
		if (m_bGround)
        {
            // 벽에 붙어 있지 않다
			m_bWall = FALSE;

			float dot = m_vVelocity.x * matrix._31 + m_vVelocity.z * matrix._33;

			if (dot > 0 && 
                dot * dot > (m_vVelocity.x * m_vVelocity.x + m_vVelocity.z * m_vVelocity.z) * 0.9f)
				break;
		}
		else 
        {
            // 땅이 아닐 때 
			m_bWall = bWall;
		}

        // 움직이도록 설정
		bMove = TRUE;	
	} // end for

    //ASSERT(count >= 0);
	mat._42 -= INNER_HEIGHT + 0.5f * OUTER_HEIGHT;

    // 땅에 붙어있는지 유무를 외부변수에 입력
	*on_ground = m_bGround;

    // 현재 움직일 수 없다면 그대로 정지?
	if (!bMove) {
		ASSERT(m_bGround);
		return STOP;       
	}
  
    // 최종적으로 이동 위치를 외부변수에 입력
	*out = *(D3DXVECTOR3 *) &mat._41; 

    // 최종적으로 이동 가능유무를 출력
	return bStop ? MOVE_STOP : MOVE;

#endif // end MODELVIEW

}

float	XEngine::GetFloor(float x, float z)
{
	float height;

#ifndef	TERRAIN_EDITOR
	if (MMap::IsLoaded())
	{
		m_nAction = (ACTION) (FLOOR | LOW_FLOOR);
		CollidePoint(D3DXVECTOR3(x, MMap::m_vMax.y - METER, z), D3DXVECTOR3(0, MMap::m_vMin.y - MMap::m_vMax.y, 0));
		if (XCollision::T > 0) 
		{
			height = MMap::m_vMax.y - METER + (MMap::m_vMin.y - MMap::m_vMax.y) * XCollision::T;
		}
		else
		{
			height = 0;
		}
	}
	else 
#endif
	{
		const float MAX_HEIGHT = 100 * METER;
		height = Terrain::GetHeight(x, z);
		m_nAction = (ACTION) (FLOOR);
		XCollision::m_vNormal = Terrain::m_vNormal;
		CollidePoint(D3DXVECTOR3(x, height + MAX_HEIGHT, z), D3DXVECTOR3(0, -MAX_HEIGHT, 0));
		if (XCollision::T > 0)
		{
			height = height + MAX_HEIGHT - MAX_HEIGHT * XCollision::T;
		}		
	}

	return height;
}


#ifndef	_SOCKET_TEST
BOOL	XEngine::CanStand(float x, float z)
{
	float height = GetFloor(x, z);
	if (height <= 0)
		return FALSE;
	D3DXVec3Normalize(&XCollision::m_vNormal, &XCollision::m_vNormal);
	if (XCollision::m_vNormal.y < SLIDE_SLOPE)
		return FALSE;
	// m_nAction = FLOOR;
	if (CollideRect(D3DXVECTOR3(x, height + INNER_HEIGHT, z), D3DXVECTOR3(4.1f, 0, 0), D3DXVECTOR3(0, 0, 4.1f), 
		D3DXVECTOR3(0, OUTER_HEIGHT, 0)))
		return FALSE;
	return TRUE;
}
#endif

#if	!defined(_SOCKET_TEST) && !defined(TERRAIN_EDITOR)

// ex) patchx = 0, patchy = 0 이라면 (00, 01, 10, 11) 4개의 패치크기만큼의 미니맵텍스쳐를 생성한다
LPDIRECT3DTEXTURE9 XEngine::CreateMinimapTexture(int patchx, int patchy, int size)
{
	LPDIRECT3DTEXTURE9 pRenderTexture;
	LPDIRECT3DSURFACE9 pRenderSurface;
	LPDIRECT3DSURFACE9 pBackBufferSurface;
	D3DVIEWPORT9 viewport;
	D3DXMATRIX matProj;
	D3DXMATRIX matView;
	D3DXMATRIX matIdentity;

	// 던젼맵에서만 사용
	if (!MMap::IsLoaded())
		return NULL;

	assert(patchx >= 0 && patchx < 64);
	assert(patchy >= 0 && patchy < 64);	

	float x = ToClient(patchx * MAP_SIZE * CELL_SIZE + MAP_SIZE * CELL_SIZE, XSystem::m_originPatchX);
	float y = ToClient(patchy * MAP_SIZE * CELL_SIZE + MAP_SIZE * CELL_SIZE, XSystem::m_originPatchY);

	D3DXVECTOR3 vCenter = XSystem::m_vCenter;
	XSystem::SetCenter(D3DXVECTOR3(x, MMap::m_vMin.y, y));
	XSystem::m_vExtent = D3DXVECTOR3(SVMAP_SIZE, 0, SVMAP_SIZE);
	XSystem::WaitLoading();

	if (FAILED(D3DXCreateTexture(XSystem::m_pDevice, size, size, 1, 
		D3DUSAGE_RENDERTARGET, D3DFMT_X8R8G8B8, D3DPOOL_DEFAULT, &pRenderTexture)))
		return NULL;

	pRenderTexture->GetSurfaceLevel(0, &pRenderSurface);
	XSystem::m_pDevice->GetRenderTarget(0, &pBackBufferSurface);
	XSystem::m_pDevice->SetRenderTarget(0, pRenderSurface);

	// 투영 행렬 세팅
	float zf = MMap::m_vMax.y - MMap::m_vMin.y + 32.f;
	D3DXMatrixOrthoLH(&matProj, MAP_SIZE * CELL_SIZE * 2, MAP_SIZE * CELL_SIZE * 2, 4.f, zf);
	XSystem::m_pDevice->SetTransform(D3DTS_PROJECTION, &matProj);

	// HACK: XSystem::SetOrtho 를 만들어야 할듯
	XSystem::SetProjection(matProj, 179, 1, 4.f, zf);
	
	// 뷰 행렬 세팅
	float maxHeight = MMap::m_vMax.y + 5.f; // zNear(=4.f) + 1.f
	D3DXVECTOR3 eye = D3DXVECTOR3(x, maxHeight, y);
	D3DXVECTOR3 look = D3DXVECTOR3(x, maxHeight - 1, y);
	D3DXVECTOR3 up = D3DXVECTOR3(0, 0, 1);
	D3DXMatrixLookAtLH(&matView, &eye, &look, &up);	
	XSystem::m_pDevice->SetTransform(D3DTS_VIEW, &matView);

	D3DXMATRIXA16 oldView = XSystem::m_mView;
	XSystem::SetViewTransform(matView);

	// 월드 행렬 세팅
	D3DXMatrixIdentity(&matIdentity);
	XSystem::m_pDevice->SetTransform(D3DTS_WORLD, &matIdentity);

	// 뷰포트 세팅
	viewport.X = 0;
	viewport.Y = 0;
	viewport.Width = size;
	viewport.Height = size;
	viewport.MinZ = 0;
	viewport.MaxZ = 1;
	XSystem::m_pDevice->SetViewport(&viewport);

	XSystem::m_pDevice->BeginScene();
	XSystem::m_pDevice->Clear(0L, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, D3DCOLOR_XRGB(0, 0, 0), 1.0f, 0L);


	XSystem::SetShadowDistance(MAP_SIZE * CELL_SIZE);
	XEngine::m_nAction = RENDER_SHADOW;
	XEngine::m_root.m_child[0]->RenderFlag(0x3f);

	XSystem::m_pDevice->EndScene();
	XSystem::m_pDevice->SetRenderTarget(0, pBackBufferSurface);	

	// 원래 행렬로 복귀
	XSystem::m_pDevice->SetTransform(D3DTS_VIEW, &XSystem::m_mView);
	XSystem::m_pDevice->SetTransform(D3DTS_PROJECTION, &XSystem::m_mProj);

	XSystem::SetViewTransform(oldView);

	pBackBufferSurface->Release();
	pRenderSurface->Release();

	XSystem::SetCenter(vCenter);
	XSystem::m_vExtent = D3DXVECTOR3(0, 0, 0);
	XSystem::WaitLoading();

	return pRenderTexture;
}

LPDIRECT3DTEXTURE9	XEngine::CreateMinimapTextureEx(int patchx, int patchy, int size)
{
    LPDIRECT3DTEXTURE9 pRenderTexture;
    LPDIRECT3DSURFACE9 pRenderSurface;
    LPDIRECT3DSURFACE9 pBackBufferSurface;
    D3DVIEWPORT9 viewport;
    D3DXMATRIX matProj;
    D3DXMATRIX matView;
    D3DXMATRIX matIdentity;

    // 던젼맵에서만 사용
    if (!MMap::IsLoaded())
        return NULL;

    assert(patchx >= 0 && patchx < 64);
    assert(patchy >= 0 && patchy < 64);	

    float x = ToClient(XSystem::m_originPatchX * MAP_SIZE * CELL_SIZE + MAP_SIZE * CELL_SIZE, XSystem::m_originPatchX);
    float y = ToClient(XSystem::m_originPatchY * MAP_SIZE * CELL_SIZE + MAP_SIZE * CELL_SIZE, XSystem::m_originPatchY);

    D3DXVECTOR3 vCenter = XSystem::m_vCenter;
    XSystem::SetCenter(D3DXVECTOR3(x, MMap::m_vMin.y, y));
    XSystem::m_vExtent = D3DXVECTOR3(SVMAP_SIZE, 0, SVMAP_SIZE);
    XSystem::WaitLoading();

    if (FAILED(D3DXCreateTexture(XSystem::m_pDevice, size, size, 1, 
        D3DUSAGE_RENDERTARGET, D3DFMT_X8R8G8B8, D3DPOOL_DEFAULT, &pRenderTexture)))
        return NULL;

    x = ToClient(patchx * MAP_SIZE * CELL_SIZE + (MAP_SIZE * CELL_SIZE) / 2, XSystem::m_originPatchX);
    y = ToClient(patchy * MAP_SIZE * CELL_SIZE + (MAP_SIZE * CELL_SIZE) / 2, XSystem::m_originPatchY);

    pRenderTexture->GetSurfaceLevel(0, &pRenderSurface);
    XSystem::m_pDevice->GetRenderTarget(0, &pBackBufferSurface);
    XSystem::m_pDevice->SetRenderTarget(0, pRenderSurface);

    // 투영 행렬 세팅
    float zf = MMap::m_vMax.y - MMap::m_vMin.y + 32.f;
    D3DXMatrixOrthoLH(&matProj, MAP_SIZE * CELL_SIZE, MAP_SIZE * CELL_SIZE, 4.f, zf);
    XSystem::m_pDevice->SetTransform(D3DTS_PROJECTION, &matProj);

    // HACK: XSystem::SetOrtho 를 만들어야 할듯
    XSystem::SetProjection(matProj, 179, 1, 4.f, zf);

    // 뷰 행렬 세팅
    float maxHeight = MMap::m_vMax.y + 5.f; // zNear(=4.f) + 1.f
    D3DXVECTOR3 eye = D3DXVECTOR3(x, maxHeight, y);
    D3DXVECTOR3 look = D3DXVECTOR3(x, maxHeight - 1, y);
    D3DXVECTOR3 up = D3DXVECTOR3(0, 0, 1);
    D3DXMatrixLookAtLH(&matView, &eye, &look, &up);	
    XSystem::m_pDevice->SetTransform(D3DTS_VIEW, &matView);

    D3DXMATRIXA16 oldView = XSystem::m_mView;
    XSystem::SetViewTransform(matView);

    // 월드 행렬 세팅
    D3DXMatrixIdentity(&matIdentity);
    XSystem::m_pDevice->SetTransform(D3DTS_WORLD, &matIdentity);

    // 뷰포트 세팅
    viewport.X = 0;
    viewport.Y = 0;
    viewport.Width = size;
    viewport.Height = size;
    viewport.MinZ = 0;
    viewport.MaxZ = 1;
    XSystem::m_pDevice->SetViewport(&viewport);

    XSystem::m_pDevice->BeginScene();
    XSystem::m_pDevice->Clear(0L, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, D3DCOLOR_XRGB(0, 0, 0), 1.0f, 0L);


    XSystem::SetShadowDistance(MAP_SIZE * CELL_SIZE);
    XEngine::m_nAction = RENDER_SHADOW;
    XEngine::m_root.m_child[0]->RenderFlag(0x3f);

    XSystem::m_pDevice->EndScene();
    XSystem::m_pDevice->SetRenderTarget(0, pBackBufferSurface);	

    // 원래 행렬로 복귀
    XSystem::m_pDevice->SetTransform(D3DTS_VIEW, &XSystem::m_mView);
    XSystem::m_pDevice->SetTransform(D3DTS_PROJECTION, &XSystem::m_mProj);

    XSystem::SetViewTransform(oldView);

    pBackBufferSurface->Release();
    pRenderSurface->Release();

    XSystem::SetCenter(vCenter);
    XSystem::m_vExtent = D3DXVECTOR3(0, 0, 0);
    XSystem::WaitLoading();

    return pRenderTexture;
}

#endif

void	YEngine::Init()
{
	m_rootA.m_vYExtent = D3DXVECTOR2(FLT_MAX, FLT_MAX);
	m_rootA.m_bit = 0;
	m_rootA.m_mask = 0;
	m_rootA.m_parent = &m_rootA;
	m_rootA.m_child[0] = &m_dummyA;
	m_rootA.m_child[1] = &m_rootA;
	m_dummyA.m_parent = &m_rootA;
	m_dummyA.m_bit = 0;

	m_rootB.m_vYExtent = D3DXVECTOR2(0, 0);
	m_rootB.m_bit = 0;
	m_rootB.m_mask = 0;
	m_rootB.m_parent = &m_rootB;
	m_rootB.m_child[0] = &m_dummyB;
	m_rootB.m_child[1] = &m_rootB;
	m_dummyB.m_parent = &m_rootB;
	m_dummyB.m_bit = 0;
	m_dummyB.m_vYExtent = D3DXVECTOR2(FLT_MAX, FLT_MAX);

	m_linkPost.Initialize();
}

void	YEngine::InsertObjectA(YObject *obj)
{
    // 루트A로 부터 자식0을 얻어온다.
	YNode *node = m_rootA.m_child[0];

    // 입력된 오브젝트의 비트를 사용하여 넓이에 포함된 노드를 찾는다.?
	for ( ; ((obj->m_bit ^ node->m_bit) & node->m_mask) == 0 && node->m_child[0]; ) 
    {
		node = (!(obj->m_bit & (-(int)node->m_mask >> 1))) ? node->m_child[0] : node->m_child[1];
	}

	YNode *p = XConstruct<YNode>();

    // 찾은 노드의 부모를 현재 생성할 노드의 부모로 삽입한다.
	YNode *parent = node->m_parent;
	p->m_parent = parent;

    // 부모의 차일드에 찾은 노드가 있는지 검색하여
    // 찾은 노드가 있다면 0 으로 없다면 1로 ?
	if (parent->m_child[0] == node) 
		parent->m_child[0] = p;
	else
		parent->m_child[1] = p;

	p->InitA(node, obj);

    // 자신을 포함하는 부모를 만나기 전까지 부모를 찾아가며 자신에 의해 놔누어진 부모의 영역을 갱신한다.
	for ( ;  ; ) 
    {
		// check parent is superset of obj
        // 부모의 익스턴트(영역)에 자신이 포함되어 있다면 루프를 벗어난다.
		if (parent->m_vYExtent.x >= obj->m_vYExtent.x + fabsf(parent->m_vYCenter.x - obj->m_vYCenter.x)
			&& parent->m_vYExtent.y >= obj->m_vYExtent.y + fabsf(parent->m_vYCenter.y - obj->m_vYCenter.y))
			break;
		
        // 부모의 센터와 영역을 변경해 준다.
		YNode *left = parent->m_child[0];
		YNode *right = parent->m_child[1];
		D3DXVECTOR2 l_min = left->m_vYCenter - left->m_vYExtent;
		D3DXVECTOR2 l_max = left->m_vYCenter + left->m_vYExtent;
		D3DXVECTOR2 r_min = right->m_vYCenter - right->m_vYExtent;
		D3DXVECTOR2 r_max = right->m_vYCenter + right->m_vYExtent;
		D3DXVECTOR2 vMin, vMax;
		D3DXVec2Minimize(&vMin, &l_min, &r_min);
		D3DXVec2Maximize(&vMax, &l_max, &r_max);
		parent->m_vYCenter = 0.5f * (vMin + vMax);
		parent->m_vYExtent = vMax - parent->m_vYCenter;

        // 부모에 부모를 찾아 간다.
		parent = parent->m_parent;
	}
}

void	YEngine::InsertObjectB(YObject *obj)
{
	YNode *node = m_rootB.m_child[0];
	for ( ; ((obj->m_bit ^ node->m_bit) & node->m_mask) == 0 && node->m_child[0]; ) {
		node = (!(obj->m_bit & (-(int)node->m_mask >> 1))) ? node->m_child[0] : node->m_child[1];
	}
	YNode *p = XConstruct<YNode>();
	YNode *parent = node->m_parent;
	p->m_parent = parent;
	if (parent->m_child[0] == node) 
		parent->m_child[0] = p;
	else
		parent->m_child[1] = p;
	p->InitB(node, obj);
	for ( ;  ; ) {
		// check parent is subset of obj
		if (parent->m_vYExtent.x <= 0 ||
			obj->m_vYExtent.x >= parent->m_vYExtent.x + fabsf(parent->m_vYCenter.x - obj->m_vYCenter.x)
			&& obj->m_vYExtent.y >= parent->m_vYExtent.y + fabsf(parent->m_vYCenter.y - obj->m_vYCenter.y))
			break;
		
		YNode *left = parent->m_child[0];
		YNode *right = parent->m_child[1];
		D3DXVECTOR2 l_min = left->m_vYCenter - left->m_vYExtent;
		D3DXVECTOR2 l_max = left->m_vYCenter + left->m_vYExtent;
		D3DXVECTOR2 r_min = right->m_vYCenter - right->m_vYExtent;
		D3DXVECTOR2 r_max = right->m_vYCenter + right->m_vYExtent;
		D3DXVECTOR2 vMin, vMax;
		D3DXVec2Maximize(&vMin, &l_min, &r_min);
		D3DXVec2Minimize(&vMax, &l_max, &r_max);
		parent->m_vYCenter = 0.5f * (vMin + vMax); 
		parent->m_vYExtent = vMax - parent->m_vYCenter;
		if (parent->m_vYExtent.x <= 0 || parent->m_vYExtent.y <= 0)
			parent->m_vYExtent.x = parent->m_vYExtent.y = 0;

		parent = parent->m_parent;
	}
}

void	YEngine::RemoveObjectA(YObject *obj)
{
	YNode *parent = obj->m_parent;
	if (!parent)
		return;
	obj->m_parent = 0;
	YNode *grand_parent = parent->m_parent;
	YNode *sibling = parent->m_child[0];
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
		YNode *left = grand_parent->m_child[0];
		YNode *right = grand_parent->m_child[1];
		D3DXVECTOR2 l_min = left->m_vYCenter - left->m_vYExtent;
		D3DXVECTOR2 l_max = left->m_vYCenter + left->m_vYExtent;
		D3DXVECTOR2 r_min = right->m_vYCenter - right->m_vYExtent;
		D3DXVECTOR2 r_max = right->m_vYCenter + right->m_vYExtent;
		D3DXVECTOR2 vMin, vMax;
		D3DXVec2Minimize(&vMin, &l_min, &r_min);
		D3DXVec2Maximize(&vMax, &l_max, &r_max);
		D3DXVECTOR2 vYCenter = 0.5f * (vMin + vMax); 
		D3DXVECTOR2 vYExtent = vMax - vYCenter;

		// check new grand_parent is superset of obj
		if (vYExtent.x >= obj->m_vYExtent.x + fabsf(vYCenter.x - obj->m_vYCenter.x)
			&& vYExtent.y >= obj->m_vYExtent.y + fabsf(vYCenter.y - obj->m_vYCenter.y))
			break;

		ASSERT(grand_parent != &m_rootA);
		DWORD mask = left->m_mask & right->m_mask;
		DWORD bit =  left->m_bit ^ right->m_bit;
		
		for ( ;bit & mask; ) {
			mask <<= 1;
		}
		grand_parent->m_mask = mask;
		grand_parent->m_bit = left->m_bit & mask;
		grand_parent->m_vYCenter = vYCenter;
		grand_parent->m_vYExtent = vYExtent;

		grand_parent = grand_parent->m_parent;
	}
}

void	YEngine::RemoveObjectB(YObject *obj)
{
	YNode *parent = obj->m_parent;
	if (!parent)
		return;
	obj->m_parent = 0;
	YNode *grand_parent = parent->m_parent;
	YNode *sibling = parent->m_child[0];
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
		YNode *left = grand_parent->m_child[0];
		YNode *right = grand_parent->m_child[1];
		D3DXVECTOR2 l_min = left->m_vYCenter - left->m_vYExtent;
		D3DXVECTOR2 l_max = left->m_vYCenter + left->m_vYExtent;
		D3DXVECTOR2 r_min = right->m_vYCenter - right->m_vYExtent;
		D3DXVECTOR2 r_max = right->m_vYCenter + right->m_vYExtent;
		D3DXVECTOR2 vMin, vMax;
		D3DXVec2Maximize(&vMin, &l_min, &r_min);
		D3DXVec2Minimize(&vMax, &l_max, &r_max);
		D3DXVECTOR2 vYCenter = 0.5f * (vMin + vMax); 
		D3DXVECTOR2 vYExtent = vMax - vYCenter;
		
		// check new grand parent is subset of obj
		if (vYExtent.x <= 0 || vYExtent.y <= 0 ||
			obj->m_vYExtent.x >= vYExtent.x + fabsf(vYCenter.x - obj->m_vYCenter.x)
			&& obj->m_vYExtent.y >= vYExtent.y + fabsf(vYCenter.y - obj->m_vYCenter.y))
			break;

		ASSERT(grand_parent != &m_rootB);
		DWORD mask = left->m_mask & right->m_mask;
		DWORD bit =  left->m_bit ^ right->m_bit;
	
		for ( ;bit & mask; ) {
			mask <<= 1;
		}
		grand_parent->m_mask = mask;
		grand_parent->m_bit = left->m_bit & mask;

		grand_parent = grand_parent->m_parent;
	}
}

#if	!defined(MODELVIEW)
void	YEngine::EnterAndLeave()
{
	m_nState = ST_LEAVE;
	m_rootB.m_child[0]->Leave();
	m_nState = ST_NOTHING;
	for ( ; ; ) {
		CLink *pLink = m_linkPost.m_pNext;
		if (pLink == &m_linkPost)
			break;
		XBaseModel *obj = LINK_POINTER(pLink, XBaseModel, m_linkPost);
		pLink->Remove();
		obj->OnPostProcess();
	}
	m_nState = ST_ENTER;
	m_rootA.m_child[0]->Enter();
	m_nState = ST_NOTHING;
	for ( ; ; ) {
		CLink *pLink = m_linkPost.m_pNext;
		if (pLink == &m_linkPost)
			break;
		XBaseModel *obj = LINK_POINTER(pLink, XBaseModel, m_linkPost);
		pLink->Remove();
		obj->OnPostProcess();
	}
}

void	YEngine::PostObject(XBaseModel *obj)
{
	obj->m_linkPost.PushBack(&m_linkPost);
}
#endif

void	ZEngine::Init()
{
	m_link.Initialize();
}

void	ZEngine::FrameMove(DWORD dwTime)
{
	for (CLink *pLink = m_link.m_pPrev; pLink != &m_link; pLink = pLink->m_pNext) {
		CModel *pModel = LINK_POINTER(pLink, CModel, m_linkSort);
		pModel->FrameMove(dwTime);
	}
}

void	XSortCharacter::Init()
{
	m_link.Initialize();
	m_pLink = &m_link;
	m_fSort = 0.0f;
}

void XSortCharacter::Insert(CBaseModel* obj)
{
	D3DXVECTOR3 vDiff = XSystem::m_vCenter - obj->m_vCenter;
	FLOAT fSort = D3DXVec3LengthSq(&vDiff);

	if (fSort >= m_fSort) {
		for ( ; ; ) {
			m_pLink = m_pLink->m_pNext;
			if (m_pLink == &m_link)
				break;

			CBaseModel *pObj = LINK_POINTER(m_pLink, CBaseModel, m_linkSort);
			if (fSort <= pObj->m_fSort)
				break;
		}
		obj->m_linkSort.Insert(m_pLink);
	}
	else {
		for ( ; ; ) {
			m_pLink = m_pLink->m_pPrev;
			if (m_pLink == &m_link)
				break;

			CBaseModel *pObj = LINK_POINTER(m_pLink, CBaseModel, m_linkSort);
			if (fSort >= pObj->m_fSort)
				break;
		}
		obj->m_linkSort.Append(m_pLink);
	}


	obj->m_fSort = fSort;
	m_fSort = fSort;
	m_pLink = &obj->m_linkSort;
}

#if !defined( TERRAIN_EDITOR) 
void XSortCharacter::Flush()
{
	int nCount = KSetting::m_nCharCount;

	ASSERT(XEngine::m_nAction & XEngine::RENDER);
	CLink *pLink = m_link.m_pNext;
	for (; ; pLink = pLink->m_pNext) {
		if (pLink == &m_link)
			return;
		CBaseModel *obj = LINK_POINTER(pLink, CBaseModel, m_linkSort);
		//obj->m_bRender = TRUE;		
		obj->Render();		
		if (--nCount <= 0)
			break;
	}
	for ( ; pLink != &m_link; pLink = pLink->m_pNext) {
		CBaseModel *obj = LINK_POINTER(pLink, CBaseModel, m_linkSort);
		obj->m_nFrameNumber--;
	}
}
#endif

void	XSortTransparent::Init()
{
	m_link.Initialize();
	m_pLink = &m_link;
	m_fSort = 0.0f;
}

void XSortTransparent::Insert(CBaseModel* obj)
{

	FLOAT fSort = D3DXVec3Dot((D3DXVECTOR3 *)&XSystem::m_mViewProjTrans._41, &obj->m_vCenter);
	if (fSort >= m_fSort) {
		for ( ; ; ) {
			m_pLink = m_pLink->m_pNext;
			if (m_pLink == &m_link)
				break;
			CBaseModel *pObj = LINK_POINTER(m_pLink, CBaseModel, m_linkSort);
			if (fSort <= pObj->m_fSort)
				break;
		}
		obj->m_linkSort.Insert(m_pLink);
	}
	else {
		for ( ; ; ) {
			m_pLink = m_pLink->m_pPrev;
			if (m_pLink == &m_link)
				break;
			CBaseModel *pObj = LINK_POINTER(m_pLink, CBaseModel, m_linkSort);
			if (fSort >= pObj->m_fSort)
				break;
		}
		obj->m_linkSort.Append(m_pLink);
	}
	obj->m_fSort = fSort;
	m_fSort = fSort;
	m_pLink = &obj->m_linkSort;
}

void XSortTransparent::Flush()
{
	for (CLink *pLink = m_link.m_pPrev; pLink != &m_link; pLink = pLink->m_pPrev) {
		CBaseModel *obj = LINK_POINTER(pLink, CBaseModel, m_linkSort);
		obj->Render();
	}
}
