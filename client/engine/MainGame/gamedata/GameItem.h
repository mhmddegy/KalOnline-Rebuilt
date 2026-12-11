#ifndef __GAME_DROP_ITEM_H
#define __GAME_DROP_ITEM_H

#include "../Model.h"
#include "../XMacro.h"

// 드랍 아이템 모델 클래스
class CGameDropItem : public CStaticModel {
public:
	CGameDropItem(DWORD ItemID);
	~CGameDropItem();
	bool LoadEquipmentModel(LPCSTR name);

	virtual void	CollidePoint();
	virtual void	CollideRect();
	virtual void	CollideBox();

	virtual void	Destroy();

	virtual void	Render();
	virtual void	RenderFlagShadow(int flag);	

	DWORD			m_ItemID;
	KMacro::CItem *	m_pItemInfo;
	D3DXVECTOR3		m_vPosi;
	float			m_fEdgeZ;

private:
	void OnLoadEquipmentModel();
	bool m_usesEquipmentModel = false;
};

__inline CGameDropItem::CGameDropItem(DWORD ItemID)
{
	m_ItemID = ItemID;
}

__inline CGameDropItem::~CGameDropItem()
{
	Destroy();
};

//------------------------------------------------------------------------------------------------

namespace CGame_Item {
	void			Destroy();
	void			AddItem(WORD wItemIndex, DWORD ItemID, D3DXVECTOR3 &vPosi, int nItemNum);
	void			DeleteItem(DWORD ItemID);
	CGameDropItem *	FindItem(DWORD FindID);
	CGameDropItem *	FindFromPtr(CStaticModel* ptr);

	class ItemInfo {
	public:
		ItemInfo() : m_pItem(NULL) {};
		~ItemInfo()
		{
			SAFE_DELETE(m_pItem);
		}
		CGameDropItem * m_pItem;
	};

	typedef std::map<int, ItemInfo> t_ItemInfoMap;
	extern t_ItemInfoMap m_ItemInfoMap;
}

#endif // __GAME_DROP_ITEM_H