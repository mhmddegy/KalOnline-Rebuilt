#if !defined( GAME_XENGINE )
#define GAME_XENGINE

#pragma once

#include "Link.h"
#include "XSystem.h"

class CBaseModel;
class CStaticModel;
class XBaseModel;
class MLeaf;
class XObject;

class MObjectLink
{
public:
	CLink	m_linkObject;
	CLink	m_linkLeaf;
	MLeaf	*m_pLeaf;
	XObject	*m_pObject;
	DWORD	reserved; // to make same size as MRegionLink
};

typedef linked_list<MObjectLink *> MObjectList;
typedef linked_list<MObjectLink *, offsetof(MObjectLink, m_linkLeaf)> MObjectLeafList;

namespace XCollision
{
	extern float		T;
	extern CStaticModel *m_pModel;
	extern D3DXVECTOR3	m_vNormal;
	extern D3DXVECTOR3	C;
	extern D3DXVECTOR3	E;
	extern D3DXVECTOR3	V;
	extern D3DXVECTOR3	m_vCenter;
	extern D3DXVECTOR3	A0;
	extern D3DXVECTOR3	A1;
	extern D3DXVECTOR3	A2;
	extern D3DXVECTOR3 ABS_A0;
	extern D3DXVECTOR3 ABS_A1;
	extern D3DXVECTOR3 ABS_A2;
	extern D3DXVECTOR3	Cross;
	extern float	D;
	void	SetClsPoint(float t);
	void	SetClsRect(float t);
}

class XNode : public XCallee
{
public:
	D3DXVECTOR3	m_vCenter;
	D3DXVECTOR3	m_vExtent;

	float	m_fRadius;
	XNode	*m_parent;
	XNode	*m_child[2];
	DWORD	m_mask;
	DWORD	m_bit;
	
	void	Init();
	void	Init(XNode *node0, XNode *node1);
	void	SetCenter(const D3DXVECTOR3 &vCenter);
	void	SetExtent(const D3DXVECTOR3 &vExtent, const D3DXMATRIX &matrix);
	virtual void	RenderFlag(int flag);
	virtual void	RenderFlagDecal(int flag);
	virtual void	RenderFlagShadow(int flag);
	virtual void	DrawDecal(int nFlags);
	virtual void	CollidePoint();
	virtual void	CollideRect();
#if 0
	virtual void	IntersectBox();
#endif
	virtual void	CollideBox();
#ifndef TERRAIN_EDITOR
	virtual void	CollectLight();
#endif

	inline BOOL	TestPoint()
	{
		D3DXVECTOR3 diff;
		// X
		if (XCollision::E.x + m_vExtent.x <= fabsf(diff.x = m_vCenter.x - XCollision::C.x))
			return FALSE;
		// Y
		if (XCollision::E.y + m_vExtent.y <= fabsf(diff.y = m_vCenter.y - XCollision::C.y))
			return FALSE;
		// Z
		if (XCollision::E.z + m_vExtent.z <= fabsf(diff.z = m_vCenter.z - XCollision::C.z))
			return FALSE;
		// XCollision::V Cross X
		if (m_vExtent.y * XCollision::E.z + m_vExtent.z * XCollision::E.y 
			< fabsf(diff.y * XCollision::V.z - diff.z * XCollision::V.y)) // if XCollision::V Cross X == (0, 0, 0)
			return FALSE;
		// XCollision::V Cross Y
		if (m_vExtent.x * XCollision::E.z + m_vExtent.z * XCollision::E.x 
			< fabsf(diff.z * XCollision::V.x - diff.x * XCollision::V.z))
			return FALSE;
		// XCollision::V Cross Z
		if (m_vExtent.x * XCollision::E.y + m_vExtent.y * XCollision::E.x 
			< fabsf(diff.x * XCollision::V.y - diff.y * XCollision::V.x))
			return FALSE;
		return TRUE;
	}

	inline BOOL	TestRect()
	{
		D3DXVECTOR3 diff;
		// X
		if (XCollision::E.x + m_vExtent.x <= fabsf(diff.x = m_vCenter.x - XCollision::C.x))
			return FALSE;
		// Y
		if (XCollision::E.y + m_vExtent.y <= fabsf(diff.y = m_vCenter.y - XCollision::C.y))
			return FALSE;
		// Z
		if (XCollision::E.z + m_vExtent.z <= fabsf(diff.z = m_vCenter.z - XCollision::C.z))
			return FALSE;
		// XCollision::V Cross X
		if (XCollision::Cross.x + m_vExtent.y * fabsf(XCollision::V.z) + m_vExtent.z * fabsf(XCollision::V.y)
			< fabsf(diff.y * XCollision::V.z - diff.z * XCollision::V.y)) 
			return FALSE;
		// XCollision::V Cross Y
		if (XCollision::Cross.y + m_vExtent.x * fabsf(XCollision::V.z) + m_vExtent.z * fabsf(XCollision::V.x) 
			< fabsf(diff.z * XCollision::V.x - diff.x * XCollision::V.z))
			return FALSE;
		// XCollision::V Cross Z
		if (XCollision::Cross.z + m_vExtent.x * fabsf(XCollision::V.y) + m_vExtent.y * fabsf(XCollision::V.x) 
			< fabsf(diff.x * XCollision::V.y - diff.y * XCollision::V.x))
			return FALSE;
		return TRUE;
	}

	/**
	 *  OBB 충돌 예비 테스트
	 * \return 성공 유무
	 */
	inline BOOL	TestBox()
	{
        // OBB 충돌 A와 B 사이의 거리가 A의 반지름과 B의 반지름 보다 크다면 무조건 충돌하지 않는다.
        // 각 축별로 위의 테스트를 실시한다.

        // X
		if (XCollision::E.x + m_vExtent.x <= fabsf(m_vCenter.x - XCollision::C.x))
			return FALSE;
		// Y
		if (XCollision::E.y + m_vExtent.y <= fabsf(m_vCenter.y - XCollision::C.y))
			return FALSE;
		// Z
		if (XCollision::E.z + m_vExtent.z <= fabsf(m_vCenter.z - XCollision::C.z))
			return FALSE;
		return TRUE;
	}
	int	TestDecal(int nFlags);
#ifdef	_DEBUG
	inline BOOL IsValidNode()
	{
		return m_parent->m_vExtent.x + 0.02f >= m_vExtent.x + fabsf(m_parent->m_vCenter.x - m_vCenter.x)
			&& m_parent->m_vExtent.y + 0.02f >= m_vExtent.y + fabsf(m_parent->m_vCenter.y - m_vCenter.y)
			&& m_parent->m_vExtent.z + 0.02f >= m_vExtent.z + fabsf(m_parent->m_vCenter.z - m_vCenter.z);
	}
#endif

};

class YNode
{
public:    
    virtual ~YNode() {}

	D3DXVECTOR2	m_vYCenter;
	D3DXVECTOR2	m_vYExtent;
	YNode	*m_parent;
	YNode	*m_child[2];
	DWORD	m_mask;
	DWORD	m_bit;
	
	inline void	InitA();
	inline void	InitB();
	inline void	InitA(YNode *node0, YNode *node1);
	inline void	InitB(YNode *node0, YNode *node1);
	virtual		void	Enter();
	virtual		void	Leave();
	inline BOOL	IsInside() 
	{
#ifndef	_SOCKET_TEST
		return fabsf(m_vYCenter.x - XSystem::m_vCenter.x) < m_vYExtent.x + XSystem::m_vExtent.x 
			&& fabsf(m_vYCenter.y - XSystem::m_vCenter.z) < m_vYExtent.y + XSystem::m_vExtent.z;
#else
		return fabsf(m_vYCenter.x - XSystem::m_vCenter.x) < m_vYExtent.x 
			&& fabsf(m_vYCenter.y - XSystem::m_vCenter.z) < m_vYExtent.y;
#endif
	}
	inline BOOL	TestLeave()
	{
	}
};

class XObject : public XNode
{
public:
	MObjectLeafList	m_vLeaves;
	int				m_nFrameNumber;
	int				m_nRenderNumber;

	XObject();
	inline void	MoveCenter(const D3DXVECTOR3 &vCenter); 

	virtual void	RenderFlag(int flag) {}
	virtual void	RenderFlagDecal(int flag) {}
	virtual void	RenderFlagShadow(int flag) {}
	virtual void	DrawDecal(int nFlags) {}
	virtual void	Render() {}
	virtual void	RenderDecal() {}
	virtual void	RenderShadow() {}	
	virtual void	CollidePoint() {}
	virtual void	CollideRect() {}
#if	0
	virtual void	IntersectBox() {}
#endif
	virtual void	CollideBox() {}	
	virtual void	OnInsertObject();
#ifndef TERRAIN_EDITOR
	virtual void	CollectLight() {}
	virtual void	OnCollectLight() {}
	virtual void	OnPreRender();
#endif
};

class YObject : public YNode
{
public:
	YObject();
	void	SetYCenter(const D3DXVECTOR2 &vCenter);
	virtual void	Enter() {}
	virtual void	Leave() {}
};


namespace XEngine
{
	enum	ACTION {
		RENDER = 1,
		RENDER_WATER = 2,
		RENDER_SHADOW = 4,
		DRAW_DECAL = 8,
		PICK = 0x10,
		COLLISION = 0x20,
		CAMERA = 0x40,
		FLOOR = 0x80,
		LOW_FLOOR = 0x100,
		RENDER_DECAL = 0x200,
	};
	enum {
		STOP = -1,
		MOVE_STOP = 0,
		MOVE = 1,
	};
	extern ACTION	m_nAction;

	void	Init();
	void	InsertObject(XObject *obj);
	void	RemoveObject(XObject *obj);
	void	MoveObject(XObject *obj, const D3DXVECTOR3 &vCenter);
	void	Render();
	void	RenderSvMap();
	void	RenderWater();	
	void	RenderShadow();
	void	DrawDecal();
	void	RenderDecal();
	BOOL	CollidePoint(const D3DXVECTOR3 &point, const D3DXVECTOR3 &velocity);
	BOOL	CollideRect(const D3DXVECTOR3 &center, const D3DXVECTOR3 &a0, 
					    const D3DXVECTOR3 &a1, const D3DXVECTOR3 &velocity);
	BOOL	IntersectBox(const D3DXMATRIX &matrix, const D3DXVECTOR3 &extent);
	BOOL	CollideBox(const D3DXMATRIX &matrix, const D3DXVECTOR3 &extent, const D3DXVECTOR3 &velocity);
	BOOL	Pick(D3DXVECTOR3 *out, const D3DXVECTOR3 &from, const D3DXVECTOR3 &to, ACTION action=PICK);
	int		MovePlayer(D3DXVECTOR3 *out, const D3DXMATRIX &matrix, float speed, float t, BOOL *on_ground);
	float	GetFloor(float x, float z);
	BOOL	CanStand(float x, float z);
	LPDIRECT3DTEXTURE9	CreateMinimapTexture(int patchx, int patchy, int size);

    // 위의 미니맵 생성기는 4개의 패치를 한꺼번에 생성하지만 이 함수는 각 패치별 미니맵을 생성할 수 있다.
    LPDIRECT3DTEXTURE9	CreateMinimapTextureEx(int patchx, int patchy, int size);
}

namespace YEngine
{
	enum { ST_ENTER = 1, ST_LEAVE = 2, ST_NOTHING = 4};
	extern	int	m_nState;

	void	Init();
	void	InsertObjectA(YObject *obj);
	void	InsertObjectB(YObject *obj);
	void	RemoveObjectA(YObject *obj);
	void	RemoveObjectB(YObject *obj);
	void	EnterAndLeave();
	void	PostObject(XBaseModel *obj) ;
}

namespace ZEngine
{
	extern	CLink	m_link;
	void	Init();
	void	FrameMove(DWORD dwTime);
}

namespace XSortCharacter
{
	void Init();
	void Insert(CBaseModel* obj);
	void Flush();
}

namespace XSortTransparent
{
	void Init();
	void Insert(CBaseModel* obj);
	void Flush();
}

inline	void	XObject::MoveCenter(const D3DXVECTOR3 &vCenter) { XEngine::MoveObject(this, vCenter); }


#endif //GAME_XENGINE