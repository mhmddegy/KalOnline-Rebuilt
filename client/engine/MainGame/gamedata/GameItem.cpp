#include "StdAfx.h"
#include "GameItem.h"
#include "GameObject.h"
#include "../KGameSysEX.h"
#include "../KControl.h"	// g_cEvent

static char *g_userDropItemDir =	"Data\\Item\\DropItem\\";

namespace
{
	bool LoadGroundArmor(CGameDropItem& drop, int job, int part)
	{
		const auto& wear = drop.m_pItemInfo->m_stParamWear;
		const bool useAlternate = job == PC_ARCHER && part == 2 &&
			(!KGameSys::IsAdultVersion() || KSetting::op.m_nHigh_Effect2 == 0);
		char name[MAX_PATH];
		sprintf_s(name, "Data\\Model\\Clothes\\C%c_%d_%c%02d%s", GameObject::m_GO_sJob[job],
			wear.m_nClass, GameObject::m_GO_sClothes_Gubun[part], wear.m_nIndex,
			useAlternate ? "_t" : "");
		return drop.LoadEquipmentModel(name);
	}

	bool LoadGroundEquipment(CGameDropItem& drop)
	{
		const KMacro::CItem& item = *drop.m_pItemInfo;
		const auto& wear = item.m_stParamWear;
		if (wear.m_nClass < 0 || wear.m_nIndex <= 0)
			return false;

		int part = -1;
		int species = -1;
		char hand = 'S';
		if (item.m_nBigClass == IC_WEAPON)
		{
			switch (item.m_nSmallClass)
			{
			case ISC_SWORD:
			case ISC_SWORD2HAND: species = PC_KNIGHT; break;
			case ISC_WAND: species = PC_MAGE; break;
			case ISC_BOW: species = PC_ARCHER; break;
			}
		}
		else if (item.m_nBigClass == IC_DEFENSE)
		{
			switch (item.m_nSmallClass)
			{
			case ISC_SHIELD: species = PC_KNIGHT; hand = 'B'; break;
			case ISC_BOOTS: part = 0; break;
			case ISC_GAUNTLET: part = 1; break;
			case ISC_LOWERARMOR: part = 2; break;
			case ISC_UPPERARMOR: part = 3; break;
			case ISC_MASK:
			case ISC_HELMET: part = 5; break;
			}
		}

		if (species >= 0 && wear.m_nClass > 0)
		{
			char name[MAX_PATH];
			sprintf_s(name, "Data\\Item\\Weapon\\P%c_%c%d_%02d",
				GameObject::m_GO_sSpecies[species], hand, wear.m_nClass, wear.m_nIndex);
			return drop.LoadEquipmentModel(name);
		}

		if (part < 0)
			return false;
		if (item.m_byLimit < GO_JOB)
			return LoadGroundArmor(drop, item.m_byLimit, part);
		if (item.m_byLimit != 100)
			return false;

		const int preferredJob = KMainCharInfo::m_byJob;
		if (preferredJob < GO_JOB && LoadGroundArmor(drop, preferredJob, part))
			return true;
		for (int job = 0; job < GO_JOB; ++job)
		{
			if (job != preferredJob && LoadGroundArmor(drop, job, part))
				return true;
		}
		return false;
	}
}

namespace CGame_Item {	
	int ActionType(KMacro::CItem* pItemInfo);

	typedef std::pair< int, ItemInfo> t_ItemInfoItem;
	t_ItemInfoMap m_ItemInfoMap;

	ItemInfo * FindItemInfo(DWORD  FindID);
}

void CGame_Item::Destroy()
{
	m_ItemInfoMap.clear();
}

CGameDropItem * CGame_Item::FindFromPtr( CStaticModel* ptr)
{
	for( t_ItemInfoMap::iterator it = m_ItemInfoMap.begin(); it != m_ItemInfoMap.end(); ++it)
	{
		if ( (*it).second.m_pItem == ptr )
			return (CGameDropItem *)ptr;
	}
	return NULL;
}

CGame_Item::ItemInfo* CGame_Item::FindItemInfo(DWORD  FindID)
{
	t_ItemInfoMap::iterator it = m_ItemInfoMap.find( FindID);
	if( it != m_ItemInfoMap.end())
	{
		return &(*it).second;
	}
	return 0;
}

/**
 *  아이템을 떨구거나 할 때 해당 인덱스의 아이템을 찾아 모델링을 만든다.
 * \param wItemIndex 아이템 인덱스
 * \param ItemID 아이템 iid
 * \param &vPosi 아이템 위치
 * \param nItemNum 아이템 개수
 */
void  CGame_Item::AddItem(WORD wItemIndex, DWORD ItemID, D3DXVECTOR3 &vPosi, int nItemNum)
{
	CGameDropItem * pTemp;
	if ( FindItemInfo(ItemID) )	
		DeleteItem(ItemID);

	KMacro::CItem* itemInfo = KMacro::FindItem(wItemIndex);
	if (!itemInfo)
		return;

	pTemp = new CGameDropItem(ItemID);
	if ( pTemp == NULL ) return;

	pTemp->m_pItemInfo = itemInfo;

	pTemp->m_vPosi = vPosi;
	D3DXMatrixTranslation(&pTemp->m_matrix, vPosi.x, vPosi.y, vPosi.z);
	D3DXMatrixIdentity(&pTemp->m_inverse);

	if (!KSetting::m_bShowGroundEquipment || !LoadGroundEquipment(*pTemp))
	{
		char szTempName[MAX_PATH];
		if( pTemp->m_pItemInfo->m_nBigClass == IC_MONEY)
		{
			int nType=7;
			if( nItemNum >= 1 && nItemNum <= 50)
				nType=7;
			else if( nItemNum >= 51 && nItemNum <= 200)
				nType=8;
			else if( nItemNum >= 201 && nItemNum <= 1000)
				nType=9;
			else if( nItemNum >= 1001)
				nType=10;

			wsprintf(szTempName, "%sDropitem%02d", g_userDropItemDir, nType);
		}
		else
		{
			wsprintf(szTempName, "%sDropitem%02d", g_userDropItemDir, ActionType(pTemp->m_pItemInfo));
		}

		pTemp->LoadModel(szTempName);
	}
	pTemp->m_fEdgeZ = pTemp->m_vEdge.z;

	CGame_Item::t_ItemInfoItem item;
	item.first = ItemID;
	m_ItemInfoMap.insert(item);
	CGame_Item::ItemInfo * itkey = FindItemInfo(ItemID);
	itkey->m_pItem = pTemp;

}

void CGame_Item::DeleteItem(DWORD ItemID)
{
	t_ItemInfoMap::iterator it = m_ItemInfoMap.find(ItemID);
	if (it != m_ItemInfoMap.end())
	{
		m_ItemInfoMap.erase(it);
	}
}

CGameDropItem * CGame_Item::FindItem(DWORD  FindID)
{
	t_ItemInfoMap::iterator it = m_ItemInfoMap.find(FindID);
	if (it != m_ItemInfoMap.end())
	{
		return (*it).second.m_pItem;
	}
	return 0;
}

int	CGame_Item::ActionType(KMacro::CItem* pItemInfo)
{
	//int ItemNo = (rand() % 6) + 1 ;
	int ItemNo=1;

	// 1:주머니 2:칼 3:방패 4:지팡이 5:활 6:비석

	if ( pItemInfo )
	{
		switch(pItemInfo->m_nSmallClass) // DEF_THIEF_DIOB_081002
		{
			case ISC_HELMET:
			case ISC_UPPERARMOR:
			case ISC_LOWERARMOR:
			case ISC_GAUNTLET:
			case ISC_RING:
			case ISC_NECKLACE:
			case ISC_TRINKET:
			case ISC_REFRESH:
			case ISC_CHARM:
			case ISC_GEM:
			case ISC_COIN:
			case ISC_BOOTS:
			case ISC_ETC:
				ItemNo = 1; break;
			case ISC_SWORD:
			case ISC_SWORD2HAND:
				ItemNo = 2; break;
			case ISC_SHIELD:
				ItemNo = 3; break;
			case ISC_WAND:
				ItemNo = 4; break;
			case ISC_BOW:
				ItemNo = 5; break;
			//default:
			//	ASSERT(0);	break;
		}
	}
	else
		ASSERT(0);

	return ItemNo;
}

//------------------------------------------------------------------------------------------------

bool CGameDropItem::LoadEquipmentModel(LPCSTR name)
{
	CStaticModel::Load(name, CModelFile::GROUND_ITEM, this,
		static_cast<XCallee::FUNCTION>(&CGameDropItem::OnLoadEquipmentModel));
	return m_usesEquipmentModel;
}

void CGameDropItem::OnLoadEquipmentModel()
{
	if (!m_pModelFile || !m_pModelFile->m_nMesh || m_pModelFile->m_nMesh >= MODEL_MAX_MESH ||
		m_pModelFile->m_pBone || m_pModelFile->m_nAnim)
		return;

	const D3DXVECTOR3 halfSize = (m_pModelFile->m_vMaximum - m_pModelFile->m_vMinimum) * 0.5f;
	const float halfSpan = max(halfSize.x, max(halfSize.y, halfSize.z));
	if (!(halfSize.x >= 0.0f && halfSize.y >= 0.0f && halfSize.z >= 0.0f &&
		halfSpan > 0.0f && halfSpan <= 65535.0f))
		return;

	// The wearable armor models face -Z in their bind pose.
	const bool bodyArmor = m_pItemInfo->m_nBigClass == IC_DEFENSE &&
		m_pItemInfo->m_nSmallClass != ISC_SHIELD;
	D3DXMatrixIdentity(&m_matrix);
	if (bodyArmor)
		D3DXMatrixRotationX(&m_matrix, D3DX_PI * 0.5f);
	else if (halfSize.x < halfSize.y && halfSize.x <= halfSize.z)
		D3DXMatrixRotationZ(&m_matrix, D3DX_PI * 0.5f);
	else if (halfSize.z < halfSize.y)
		D3DXMatrixRotationX(&m_matrix, -D3DX_PI * 0.5f);

	const float scale = min(1.0f, (1.2f * METER) / halfSpan);
	m_matrix *= scale;
	m_matrix._44 = 1.0f;

	const D3DXVECTOR3 center = (m_pModelFile->m_vMinimum + m_pModelFile->m_vMaximum) * 0.5f;
	D3DXVECTOR3 offset;
	D3DXVec3TransformNormal(&offset, &center, &m_matrix);
	const float halfHeight = fabsf(m_matrix._12) * halfSize.x +
		fabsf(m_matrix._22) * halfSize.y + fabsf(m_matrix._32) * halfSize.z;
	m_matrix._41 = m_vPosi.x - offset.x;
	m_matrix._42 = m_vPosi.y + halfHeight + 0.25f - offset.y;
	m_matrix._43 = m_vPosi.z - offset.z;
	D3DXMatrixInverse(&m_inverse, nullptr, &m_matrix);

	m_usesEquipmentModel = true;
	CStaticModel::OnLoadModel();
}

void CGameDropItem::CollidePoint()
{
	if (XEngine::m_nAction != XEngine::PICK)
		return;
	if (!m_usesEquipmentModel)
	{
		CStaticModel::CollidePoint();
		return;
	}

	if (!TestPoint())
		return;

	// Resolve the nearest point on the displayed model's bounding box.
	const D3DXVECTOR3 origin = XCollision::C - XCollision::V - m_vCenter;
	const D3DXVECTOR3 direction = XCollision::V * 2.0f;
	const float from[] = { origin.x, origin.y, origin.z };
	const float velocity[] = { direction.x, direction.y, direction.z };
	const float extent[] = { m_vExtent.x, m_vExtent.y, m_vExtent.z };
	float entry = 0.0f;
	float exit = 1.0f;
	for (int axis = 0; axis < 3; ++axis)
	{
		if (fabsf(velocity[axis]) < 0.00001f)
		{
			if (fabsf(from[axis]) > extent[axis])
				return;
			continue;
		}
		const float a = (-extent[axis] - from[axis]) / velocity[axis];
		const float b = ( extent[axis] - from[axis]) / velocity[axis];
		entry = max(entry, min(a, b));
		exit = min(exit, max(a, b));
		if (entry > exit)
			return;
	}
	if (entry >= 1.0f)
		return;

	XCollision::m_pModel = this;
	XCollision::m_vNormal = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
	XCollision::SetClsPoint(entry);
}

void CGameDropItem::CollideRect()
{
}

void CGameDropItem::CollideBox()
{
	//if (m_pCollision && ( XEngine::m_nAction != XEngine::COLLISION ))
	//	CStaticModel::CollideBox();

	return;
}

void CGameDropItem::Destroy()
{
	XEngine::RemoveObject(this);
}

void CGameDropItem::Render()
{
	if (g_cEvent.IsActive())
	{
		return;
	}

	CStaticModel::Render();
}

void CGameDropItem::RenderFlagShadow(int flag)
{
	return;
}