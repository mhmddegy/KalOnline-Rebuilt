#include "StdAfx.h"

#include "lisp.h"
#include "XMacro.h"

#include "utility.h"
#include "KgameSys.h"
#include "KGameSysex.h"
//#include "KSocket.h"

#include "gamedata/gameuser.h"
//#include "../common/common.h"
//#include "GameData/GameEffect.h"

#include <mbstring.h>
#include "XObjectDB.h"
#include "china\china.h"
#include <hash_map>


static char s_null[] = "NULL";
static KMacro::CMacroBase* nTempLoop;

namespace KMacro
{
	struct AttributeTable
	{
		char	*pString;
		ATTRIBUTE nAttribute;

		int operator - (const char *str) const { return stricmp(pString, str); }
	};

	static AttributeTable g_vAttribute[] =
	{
		{ "ability",A_ABILITY},
		{ "absorb", A_ABSORB},
		{ "action", A_ACTION},
		{ "active", A_ACTIVE},
		{ "aspeed", A_ASPEED},
		{ "attack", A_ATTACK},
		{ "attheight", A_ATTHEIGHT},
		{ "attack_direction", A_ATTACK_DIRECTION},
		{ "bmpname", A_BMPNAME},
		{ "bone", A_BONE},
		{ "buy", A_BUY},
		{ "changeprefix", A_CHANGEPREFIX},
		{ "charming", A_CHARMING},
		{ "class", A_CLASS},
		{ "cocoon", A_COCOON},
		{ "code", A_CODE},
		{ "combo", A_COMBO},
		{ "compare", A_COMPARE},		
		{ "condition", A_CONDITION},
		{ "config", A_CONFIG},
		{ "cooltime", A_COOLTIME},
        { "cooltime2", A_COOLTIME2},
		{ "correction", A_CORRECTION},		
		{ "country", A_COUNTRY},
		{ "damage", A_DAMAGE},
		{ "damage_direction", A_DAMAGE_DIRECTION},
		{ "damagetype", A_DAMAGETYPE},		
		{ "defense", A_DEFENSE},
		{ "delaytime", A_DELAYTIME},
		{ "desc", A_DESC},
		{ "dex", A_DEX},
		{ "dodge", A_DODGE},
		{ "effect", A_EFFECT},
		{ "explosion", A_EXPLOSION},
        { "filename", A_FILENAME},
		{ "flag", A_FLAG},
        { "fx", A_FX},
		{ "gatename", A_GATENAME},
		{ "grade", A_GRADE},
		{ "height", A_HEIGHT},
		{ "hit", A_HIT},
		{ "hp", A_HP},
		{ "hth", A_HTH},
		{ "image", A_IMAGE},
		{ "imageex", A_IMAGEEX},
		{ "index", A_INDEX},
		{ "int", A_INT},
		{ "ip", A_IP},
		{ "key", A_KEY},
		{ "level", A_LEVEL},
		{ "limit", A_LIMIT},
		{ "loop", A_LOOP},
		{ "magic", A_MAGICATTACK},
		{ "map_bottom", A_MAPBOTTOM},		
		{ "map_left", A_MAPLEFT},
		{ "mapname", A_MAPNAME},		
		{ "maxlevel", A_MAXLEVEL},
		{ "maxparamvalue", A_MAXPARAMVALUE},
		{ "maxprotect", A_MAXPROTECT},		
		{ "motion", A_MOTION},
		{ "mp", A_MP},
		{ "mspeed", A_SPEED},
		{ "name", A_NAME},
        { "object", A_OBJECT},        
		{ "page", A_PAGE},
		{ "param", A_PARAMETER},
		{ "parameter", A_PARAMETER},
		{ "part", A_PART},
		{ "particle", A_PARTICLE},
        { "pay", A_PAY},
		{ "pileskill", A_PILESKILL},		
		{ "plural", A_PLURAL},
		{ "port", A_PORT},
        { "property", A_PROPERTY},
		{ "protect", A_PROTECT},
		{ "range", A_RANGE},
		{ "rank", A_RANK},
		{ "resistcurse", A_RESISTCURSE},
		{ "resistfire", A_RESISTFIRE},
		{ "resistice", A_RESISTICE},
		{ "resistlitning", A_RESISTLITNING},
		{ "resistpalsy", A_RESISTPALSY},
		{ "revival", A_REVIVAL},
		{ "scale", A_SCALE},
		{ "sell", A_SELL},
		{ "servernumber", A_SERVERNUMBER},
		{ "size", A_SIZE},
		{ "sound", A_SOUND},
		{ "specialty", A_SPECIALTY},
		{ "str", A_STR},
		{ "subdesc", A_SUBDESC},
		{ "target", A_TARGET},
		{ "targetkind", A_TARGETKIND},
		{ "test", A_TEST},
		{ "total", A_TOTAL},
		{ "type", A_TYPE},
		{ "use", A_USEABLE},
		{ "wear", A_WEARABLE},
		{ "width", A_WIDTH},
		{ "wis", A_WIS}
	};

	ATTRIBUTE FindAttribute(const char *pString)
	{
		AttributeTable *pTable = equal(&g_vAttribute[0], 
			&g_vAttribute[sizeof(g_vAttribute)/sizeof(AttributeTable)], pString);
		if (pTable != &g_vAttribute[sizeof(g_vAttribute)/sizeof(AttributeTable)]) 
			return pTable->nAttribute;
		return A_NULL;
	}

	typedef std::map< DWORD, CMacroBase*> t_MacroMap;
	typedef std::pair< DWORD, CMacroBase*> t_MacroItem;
	t_MacroMap m_MacroMap;

	t_ServerVec m_ServerVec;
	t_MapInfoVec m_MapInfoVec;

	typedef std::map< int, CStore> t_StoreMap;
	typedef std::pair< int, CStore> t_StoreItem;
	t_StoreMap m_StoreMap;

	typedef std::map< int, CodeInfo> t_MonsterInfoMap;
	typedef std::pair< int, CodeInfo> t_MonsterInfoItem;
	t_MonsterInfoMap m_MonsterInfoMap;

	typedef std::map< int, BoneInfo> t_MonsterBoneInfoMap;
	typedef std::pair< int, BoneInfo> t_MonsterBoneInfoItem;
	t_MonsterBoneInfoMap m_MonsterBoneInfoMap;

	typedef std::map< int, CodeInfo> t_NpcInfoMap;
	typedef std::pair< int, CodeInfo> t_NpcInfoItem;
	t_NpcInfoMap m_NpcInfoMap;

	typedef std::map< int, BoneInfo> t_NpcBoneInfoMap;
	typedef std::pair< int, BoneInfo> t_NpcBoneInfoItem;
	t_NpcBoneInfoMap m_NpcBoneInfoMap;

	typedef std::map< int, CodeInfo> t_CharacterInfoMap;
	typedef std::pair< int, CodeInfo> t_CharacterInfoItem;
	t_CharacterInfoMap m_CharacterInfoMap;

	typedef std::map< int, BoneInfo> t_CharacterBoneInfoMap;
	typedef std::pair< int, BoneInfo> t_CharacterBoneInfoItem;
	t_CharacterBoneInfoMap m_CharacterBoneInfoMap;

	typedef std::map< int, CodeInfo> t_ShinsuInfoMap;
	typedef std::pair< int, CodeInfo> t_ShinsuInfoItem;
	t_ShinsuInfoMap m_ShinsuInfoMap;

	typedef std::map< int, BoneInfo> t_ShinsuBoneInfoMap;
	typedef std::pair< int, BoneInfo> t_ShinsuBoneInfoItem;
	t_ShinsuBoneInfoMap m_ShinsuBoneInfoMap;

#ifndef _DEBUG
	typedef std::map< int, CameraInfo> t_CameraInfoMap;
	typedef std::pair< int, CameraInfo> t_CameraInfoItem;
#endif
	t_CameraInfoMap m_CameraInfoMap;

#ifndef _DEBUG
	typedef std::map< std::string, CSkill*> t_SkillMap;
#endif
	t_SkillMap m_SkillMap;

	typedef std::vector< CTipSystem> t_TipSystemMap;
	t_TipSystemMap m_TipSystemMap;

	typedef std::map< int, BYTE> t_TipRankMap;
	typedef std::pair< int, BYTE> t_TipRankItem;
	t_TipRankMap m_TipRankMap;

	typedef std::vector< CCastleList> t_CastleList;
	t_CastleList m_Castle;

	typedef std::map< int, CMiniMapSize> t_MinimapMap;
	typedef std::pair< int, CMiniMapSize> t_MinimapItem;
	t_MinimapMap m_MinimapMap;

	typedef std::map< int, CShinsu_Ability> t_ShinsuAbilityMap;
	typedef std::pair< int, CShinsu_Ability> t_ShinsuAbilityItem;
	t_ShinsuAbilityMap m_ShinsuAbilityMap;



	BOOL CreateMacro( KMacro::CMacroBase* pMacro, lisp::var param);
}

// Message
namespace KMsg
{
    typedef std::map< DWORD, std::string> t_MsgMap;
    typedef std::pair< DWORD, std::string> t_MsgItem;

    t_MsgMap m_MsgMap;

    BOOL CreateDB( BYTE byType, lisp::var param) {
        int nIndex = param.get( 0);
        LPCTSTR pDesc = param.get( 1);

        m_MsgMap.insert( t_MsgItem( MakeKey( byType, nIndex), pDesc));

        return TRUE;
    }
}


BOOL KMacro::CreateServerListDB( lisp::var param)
{
	// ( serverlist ( name "COSMO - 외부") ( IP "211.108.45.219") ( PORT "30001") )
	ServerListItem Server;
    
	for ( ; param.consp() ; ) 
	{
		lisp::var list = param.pop();
		LPCSTR attribute = list.pop();

		if( attribute == 0)
			return FALSE;

		switch( FindAttribute( attribute))
		{
		case A_IP:
			Server.ip = (LPCTSTR) list.pop();
			break;

		case A_PORT:
			Server.port = list.pop();
			break;

		case A_NAME:
			Server.name = (LPCTSTR) list.pop();
			break;
		case A_CONFIG:
			for ( ; ; ) {
				if (!list.consp())
					return TRUE;
				if (stricmp((LPCTSTR)list.pop(), XObjectDB::m_strConfig.c_str()) == 0)
					break;
			}
			break;		
		case A_SERVERNUMBER:
			Server.byNB = (int) list.pop();
			break;	
		}
	}

	m_ServerVec.push_back( Server);

	return TRUE;
}

BOOL KMacro::CreateMapDB( lisp::var param)
{
	MapInfo info;

	for ( ; param.consp() ; ) 
	{
		lisp::var list = param.pop();
		LPCSTR attribute = list.pop();

		if( attribute == 0)
			return FALSE;

		if (!stricmp(attribute, "index"))
		{
			info.index = (int)list.pop();
		}
		else if (!stricmp(attribute, "xy"))
		{
			int x = (int)list.pop();
			int y = (int)list.pop();
			info.dwKey = MapInfo::MakeKey(x, y);
			info.org.x = x;
			info.org.y = y;
		}
		else if (!stricmp(attribute, "orgPatch"))
		{
			int x = (int)list.pop();
			int y = (int)list.pop();
			info.orgPatch.x = x;
			info.orgPatch.y = y;
		}
		else if (!stricmp(attribute, "fog"))
		{
			info.fogEnd = (float)list.pop();
			info.fogColor[0] = (float)list.pop();
			info.fogColor[1] = (float)list.pop();
			info.fogColor[2] = (float)list.pop();
		}
		else if (!stricmp(attribute, "mapname"))
		{
			info.mapname = (LPCTSTR)list.pop();
		}
	}

	m_MapInfoVec.push_back( info);

	return TRUE;
}

BOOL KMacro::CreateStoreDB( lisp::var param)
{
    t_StoreItem store;

    for ( ; param.consp() ; ) 
    {
        lisp::var list = param.pop();
        LPCSTR attribute = list.pop();

        if( attribute == 0)
            return FALSE;

        switch( FindAttribute( attribute))
        {
        case A_KEY:
            store.first = ( int) list.pop();
            break;

        case A_INDEX:
            for( ; list.consp(); )
                store.second.m_vItemList.push_back( ( int) list.pop());
            break;
        }
    }

    m_StoreMap.insert( store);

    return TRUE;
}


BOOL KMacro::CreateMonsterInfoDB( lisp::var param)
{
	t_MonsterInfoItem item;

	item.second.numParticles = 0;

	for ( ; param.consp() ; )
	{
		lisp::var list = param.pop();
		LPCSTR attribute = list.pop();

		if( attribute == 0)
			return FALSE;

		switch( FindAttribute( attribute))
		{
            case A_FX:
                item.second.fx[item.second.numParticles].name = (LPCTSTR) list.pop();
                item.second.particles[item.second.numParticles].effectbone = ( int) list.pop();
                item.second.particles[item.second.numParticles].offset[0] = ( float) list.pop();
                item.second.particles[item.second.numParticles].offset[1] = ( float) list.pop();
                item.second.particles[item.second.numParticles].offset[2] = ( float) list.pop();
                item.second.numFX++;
                break;
            case A_FILENAME:
                item.second.filename = ( LPCTSTR) list.pop();
                break;
            case A_PART:
                item.second.part[0] = (int) list.pop();
                item.second.part[1] = (int) list.pop();
                break;
			case A_KEY:
				item.first = ( int) list.pop();
				item.second.codeno = item.first;
				item.second.name = KMsg::Get( KMsg::T_MONSTERNAME, (int) item.first);
				break;
			case A_PAGE:
				item.second.page = ( LPCTSTR) list.pop();
				break;
			case A_BONE:
				item.second.boneno = ( int) list.pop();
				break;
			case A_LEVEL:
				item.second.levelno = ( int) list.pop();
				break;
			case A_SCALE:
				item.second.scale[0] = ( float) list.pop();
				item.second.scale[1] = ( float) list.pop();
                item.second.scale[2] = ( float) list.pop();
                item.second.scale[3] = ( float) list.pop();
				break;
			case A_MOTION:
				item.second.motion = ( LPCTSTR) list.pop();
				break;
			case A_SPEED:
				item.second.speedno[0] = (int) list.pop();
				item.second.speedno[1] = (int) list.pop();
				break;
			case A_PARTICLE:				
				ASSERT(item.second.numParticles < MAX_PARTICLE_INFO);
				item.second.particles[item.second.numParticles].name = ( LPCTSTR) list.pop();
				item.second.particles[item.second.numParticles].effectbone = ( int) list.pop();
				item.second.particles[item.second.numParticles].offset[0] = ( float) list.pop();
				item.second.particles[item.second.numParticles].offset[1] = ( float) list.pop();
				item.second.particles[item.second.numParticles].offset[2] = ( float) list.pop();
				item.second.numParticles++;
				break;
			case A_ATTHEIGHT:
				item.second.attheight = (int) list.pop();
				break;
			case A_DAMAGE_DIRECTION:
				item.second.damage_direction = (BYTE)(int) list.pop();
				break;
			case A_ATTACK_DIRECTION:
				item.second.attack_direction = (BOOL)(int) list.pop();
				break;
		}
	}


	m_MonsterInfoMap.insert(item);

	return TRUE;
}

BOOL KMacro::CreateMonsterBoneDB( lisp::var param) //diob=몬스터본(monsterbone)
{
	t_MonsterBoneInfoItem item;

	for ( ; param.consp() ; )
	{
		lisp::var list = param.pop();
		LPCSTR attribute = list.pop();

		if( attribute == 0)
			return FALSE;

		switch( FindAttribute( attribute))
		{
			case A_KEY:
				item.first = ( int) list.pop();
				break;
			case A_BONE:
				for ( int n=0; n<EFFECTBONE_COUNT; ++n) //diob=이펙트본_카운트
					item.second.bone[n] = ( int) list.pop(); //diob=monsterbone
				break;
			case A_TARGET:
				item.second.target[0] = ( float) list.pop();
				item.second.target[1] = ( float) list.pop();
				item.second.target[2] = ( float) list.pop();
				item.second.target[3] = ( float) list.pop();
				break;
			case A_MOTION:
				item.second.motion[0] = ( int) list.pop();
				item.second.motion[1] = ( int) list.pop();
				item.second.motion[2] = ( int) list.pop();
				item.second.motion[3] = ( int) list.pop();
				item.second.motion[4] = ( int) list.pop();
				item.second.motion[5] = ( int) list.pop();
				item.second.motion[6] = ( int) list.pop();		// monster 만 G 동작 추가 sea 20051203
				break;
			case A_PART:
				item.second.part[0] = (int) list.pop();
				item.second.part[1] = (int) list.pop();
				break;
			case A_DAMAGE:
				item.second.damage[0] = D3DXToRadian((float)list.pop());
				item.second.damage[1] = D3DXToRadian((float)list.pop());
				item.second.damage[2] = D3DXToRadian((float)list.pop());
				item.second.damage[3] = D3DXToRadian((float)list.pop());
				break;
		}
	}


	m_MonsterBoneInfoMap.insert( item);

	return TRUE;
}

BOOL KMacro::CreateNpcInfoDB( lisp::var param)
{
	t_NpcInfoItem item;

	item.second.numParticles = 0;

	for ( ; param.consp() ; ) 
	{
		lisp::var list = param.pop();
		LPCSTR attribute = list.pop();

		if( attribute == 0)
			return FALSE;		

		switch( FindAttribute( attribute))
		{
			case A_KEY:
				item.first = ( int) list.pop();
				item.second.codeno = item.first;
				break;
            case A_OBJECT:
                item.second.bObject = true;
                break;
            case A_FILENAME:
                item.second.name = ( LPCTSTR) list.pop();
                break;
			case A_NAME:
				{

                    LPCSTR szName = list.pop();
                    if ( szName != "" )
                        item.second.bName = true;
                    else
                        item.second.bName = false;
				}
				break;
			case A_PAGE:
				item.second.page = ( LPCTSTR) list.pop();                
				break;
			case A_BONE:
				item.second.boneno = ( int) list.pop();                
                item.second.bonenoEx = (int) list.pop();
				break;
			case A_LEVEL:
				item.second.levelno = ( int) list.pop();
				break;
			case A_SCALE:
				item.second.scale[0] = ( float) list.pop();
				item.second.scale[1] = ( float) list.pop();
				break;
			case A_MOTION:
				item.second.motion = ( LPCTSTR) list.pop();
				break;
			case A_SPEED:
				item.second.speedno[0] = (int) list.pop();
				item.second.speedno[1] = (int) list.pop();
				break;
			case A_PARTICLE:
				ASSERT(item.second.numParticles < MAX_PARTICLE_INFO);
				item.second.particles[item.second.numParticles].name = ( LPCTSTR) list.pop();
				item.second.particles[item.second.numParticles].effectbone = ( int) list.pop();
				item.second.particles[item.second.numParticles].offset[0] = ( float) list.pop();
				item.second.particles[item.second.numParticles].offset[1] = ( float) list.pop();
				item.second.particles[item.second.numParticles].offset[2] = ( float) list.pop();
				item.second.numParticles++;
				break;
            case A_FX:
                item.second.fx[item.second.numParticles].name = (LPCTSTR) list.pop();
                item.second.particles[item.second.numParticles].effectbone = ( int) list.pop();
                item.second.particles[item.second.numParticles].offset[0] = ( float) list.pop();
                item.second.particles[item.second.numParticles].offset[1] = ( float) list.pop();
                item.second.particles[item.second.numParticles].offset[2] = ( float) list.pop();
                item.second.numFX++;
                break;
		}
	}


	m_NpcInfoMap.insert( item);
	return TRUE;
}

BOOL KMacro::CreateNpcBoneDB( lisp::var param)
{
	t_NpcBoneInfoItem item;

	for ( ; param.consp() ; ) 
	{
		lisp::var list = param.pop();
		LPCSTR attribute = list.pop();

		if( attribute == 0)
			return FALSE;

		switch( FindAttribute( attribute))
		{
			case A_KEY:
				item.first = ( int) list.pop();
				break;
			case A_BONE:
				for ( int n=0; n<EFFECTBONE_COUNT; ++n)
					item.second.bone[n] = ( int) list.pop(); //diob=npcbone
				break;
			case A_TARGET:
				item.second.target[0] = ( float) list.pop();
				item.second.target[1] = ( float) list.pop();
				item.second.target[2] = ( float) list.pop();
				item.second.target[3] = ( float) list.pop();
				break;
			case A_MOTION:
				item.second.motion[0] = ( int) list.pop();
				item.second.motion[1] = ( int) list.pop();
				item.second.motion[2] = ( int) list.pop();
				item.second.motion[3] = ( int) list.pop();
				item.second.motion[4] = ( int) list.pop();
				item.second.motion[5] = ( int) list.pop();
				break;
			case A_PART:
				item.second.part[0] = (int) list.pop();
				item.second.part[1] = (int) list.pop();
				break;
			case A_DAMAGE:
				item.second.damage[0] = D3DXToRadian((float)list.pop());
				item.second.damage[1] = D3DXToRadian((float)list.pop());
				item.second.damage[2] = D3DXToRadian((float)list.pop());
				item.second.damage[3] = D3DXToRadian((float)list.pop());
				break;
		}
	}

	m_NpcBoneInfoMap.insert( item);

	return TRUE;
}

BOOL KMacro::CreateCharacterInfoDB( lisp::var param)
{
	t_CharacterInfoItem item;

	item.second.numParticles = 0;

	for ( ; param.consp() ; ) 
	{
		lisp::var list = param.pop();
		LPCSTR attribute = list.pop();

		if( attribute == 0)
			return FALSE;		

		switch( FindAttribute( attribute))
		{
			case A_KEY:
				item.first = ( int) list.pop();
				item.second.codeno = item.first;
				item.second.name = KMsg::Get( KMsg::T_SYS, (int) item.first+23);
				break;
			case A_PAGE:
				item.second.page = ( LPCTSTR) list.pop();
				break;
			case A_BONE:
				item.second.boneno = ( int) list.pop();
				break;
			case A_LEVEL:
				item.second.levelno = ( int) list.pop();
				break;
			case A_SCALE:
				item.second.scale[0] = ( float) list.pop();
				item.second.scale[1] = ( float) list.pop();
				break;
			case A_MOTION:
				item.second.motion = ( LPCTSTR) list.pop();
				break;
			case A_SPEED:
				item.second.speedno[0] = (int) list.pop();
				item.second.speedno[1] = (int) list.pop();
				break;
			case A_PARTICLE:				
				ASSERT(item.second.numParticles < MAX_PARTICLE_INFO);
				item.second.particles[item.second.numParticles].name = ( LPCTSTR) list.pop();
				item.second.particles[item.second.numParticles].effectbone = ( int) list.pop();
				item.second.particles[item.second.numParticles].offset[0] = ( float) list.pop();
				item.second.particles[item.second.numParticles].offset[1] = ( float) list.pop();
				item.second.particles[item.second.numParticles].offset[2] = ( float) list.pop();
				item.second.numParticles++;
				break;
		}
	}


	m_CharacterInfoMap.insert(item);
	return TRUE;
}

BOOL KMacro::CreateCharacterBoneDB( lisp::var param)
{
	t_CharacterBoneInfoItem item;

	for ( ; param.consp() ; ) 
	{
		lisp::var list = param.pop();
		LPCSTR attribute = list.pop();

		if( attribute == 0)
			return FALSE;

		switch( FindAttribute( attribute))
		{
			case A_KEY:
				item.first = ( int) list.pop();
				break;
			case A_BONE:
				for ( int n=0; n<EFFECTBONE_COUNT; ++n)
					item.second.bone[n] = ( int) list.pop(); //diob=characterbone
				break;
			case A_TARGET:
				item.second.target[0] = ( float) list.pop();
				item.second.target[1] = ( float) list.pop();
				item.second.target[2] = ( float) list.pop();
				item.second.target[3] = ( float) list.pop();
				break;
			case A_MOTION:
				item.second.motion[0] = ( int) list.pop();
				item.second.motion[1] = ( int) list.pop();
				item.second.motion[2] = ( int) list.pop();
				item.second.motion[3] = ( int) list.pop();
				item.second.motion[4] = ( int) list.pop();
				item.second.motion[5] = ( int) list.pop();
				break;
			case A_PART:
				item.second.part[0] = (int) list.pop();
				item.second.part[1] = (int) list.pop();
				break;
			case A_DAMAGE:
				item.second.damage[0] = D3DXToRadian((float)list.pop());
				item.second.damage[1] = D3DXToRadian((float)list.pop());
				item.second.damage[2] = D3DXToRadian((float)list.pop());
				item.second.damage[3] = D3DXToRadian((float)list.pop());
				break;
		}
	}

	m_CharacterBoneInfoMap.insert( item);

	return TRUE;
}


BOOL KMacro::CreateShinsuInfoDB( lisp::var param)
{
	t_ShinsuInfoItem item;

	item.second.numParticles = 0;

	for ( ; param.consp() ; ) 
	{
		lisp::var list = param.pop();
		LPCSTR attribute = list.pop();

		if( attribute == 0)
			return FALSE;

		switch( FindAttribute( attribute))
		{
			case A_KEY:
				item.first = ( int) list.pop();
				item.second.codeno = item.first;
				item.second.name = KMsg::Get( KMsg::T_SHINSUNAME, (int) item.first);
				break;
			//case A_NAME:
			//	item.second.name = ( LPCTSTR) list.pop();
			//	break;
			case A_PAGE:
				item.second.page = ( LPCTSTR) list.pop();
				break;
			case A_BONE:
				item.second.boneno = ( int) list.pop();
				break;
			case A_LEVEL:
				item.second.levelno = ( int) list.pop();
				break;
			case A_SCALE:
				item.second.scale[0] = ( float) list.pop();
				item.second.scale[1] = ( float) list.pop();
				break;
			case A_MOTION:
				item.second.motion = ( LPCTSTR) list.pop();
				break;
			case A_SPEED:
				item.second.speedno[0] = (int) list.pop();
				item.second.speedno[1] = (int) list.pop();
				break;
			case A_PARTICLE:				
				ASSERT(item.second.numParticles < MAX_PARTICLE_INFO);
				item.second.particles[item.second.numParticles].name = ( LPCTSTR) list.pop();
				item.second.particles[item.second.numParticles].effectbone = ( int) list.pop();
				item.second.particles[item.second.numParticles].offset[0] = ( float) list.pop();
				item.second.particles[item.second.numParticles].offset[1] = ( float) list.pop();
				item.second.particles[item.second.numParticles].offset[2] = ( float) list.pop();
				item.second.numParticles++;
				break;
		}
	}

	m_ShinsuInfoMap.insert( item);
	return TRUE;
}

BOOL KMacro::CreateShinsuBoneDB( lisp::var param)
{
	t_ShinsuBoneInfoItem item;

	for ( ; param.consp() ; ) 
	{
		lisp::var list = param.pop();
		LPCSTR attribute = list.pop();

		if( attribute == 0)
			return FALSE;

		switch( FindAttribute( attribute))
		{
			case A_KEY:
				item.first = ( int) list.pop();
				break;
			case A_BONE:
				for ( int n=0; n<EFFECTBONE_COUNT; ++n)
					item.second.bone[n] = ( int) list.pop(); //diob=shinsubone
				break;
			case A_TARGET:
				item.second.target[0] = ( float) list.pop();
				item.second.target[1] = ( float) list.pop();
				item.second.target[2] = ( float) list.pop();
				item.second.target[3] = ( float) list.pop();
				break;
			case A_MOTION:
				item.second.motion[0] = ( int) list.pop();
				item.second.motion[1] = ( int) list.pop();
				item.second.motion[2] = ( int) list.pop();
				item.second.motion[3] = ( int) list.pop();
				item.second.motion[4] = ( int) list.pop();
				item.second.motion[5] = ( int) list.pop();
				break;
			case A_PART:
				item.second.part[0] = (int) list.pop();
				item.second.part[1] = (int) list.pop();
				break;
			case A_DAMAGE:
				item.second.damage[0] = D3DXToRadian((float)list.pop());
				item.second.damage[1] = D3DXToRadian((float)list.pop());
				item.second.damage[2] = D3DXToRadian((float)list.pop());
				item.second.damage[3] = D3DXToRadian((float)list.pop());
				break;
		}
	}

	m_ShinsuBoneInfoMap.insert( item);

	return TRUE;
}

BOOL KMacro::CreateCameraDB( lisp::var param)
{
	CameraKeyFrame *t_pKeyFrame=0;
	int iKey = 0;
	int nKeyCount = 0;
	int nCurrent = 0;
	float fTotTime = 0;
	int nLoop = 0;


	for ( ; param.consp() ; ) 
	{
		lisp::var list = param.pop();
		LPCSTR attribute = list.pop();
		CameraKeyFrame *pKeyFrame;
		float fTime;

		if( attribute == 0)
			return FALSE;

		switch( FindAttribute( attribute))
		{
		case A_KEY:
			iKey = (int) list.pop();
			break;
		case A_TOTAL:
			nKeyCount = (int) list.pop();
			ASSERT(nKeyCount);
			t_pKeyFrame = new CameraKeyFrame[nKeyCount];
			break;
		case A_LOOP:
			nLoop = (int) list.pop();
			break;
		case A_TARGET:
#ifdef _DEBUG
			if (nCurrent >= nKeyCount)
				MessageBox(0, "event.txt -> nCurrent < nKeyCount", "Error", MB_ICONERROR | MB_SYSTEMMODAL );
#endif
			if (nCurrent < nKeyCount)
			{
				pKeyFrame = t_pKeyFrame+nCurrent;
				fTime = (float)list.pop();
				fTotTime += fTime;
				pKeyFrame->m_fTime = fTotTime;
				pKeyFrame->pos.x = (float)list.pop();
				pKeyFrame->pos.y = (float)list.pop();
				pKeyFrame->pos.z = (float)list.pop();
				pKeyFrame->m_vYawPitch[0] = D3DXToRadian((float)list.pop());
				pKeyFrame->m_vYawPitch[1] = D3DXToRadian((float)list.pop());
			}
			nCurrent++;
			break;
		}
	}

#ifdef _DEBUG
	if (nCurrent != nKeyCount)
	{
		MessageBox(0, "event.txt -> nCurrent != nKeyCount", "Error", MB_ICONERROR | MB_SYSTEMMODAL );
		nKeyCount = min(nCurrent,nKeyCount);
		if ( nKeyCount < 1 )
		{
			SAFE_DELETE_ARRAY(t_pKeyFrame);
		}
	}
	else if ( t_pKeyFrame )
	{
		//t_CameraInfoMap::iterator it = KMacro::m_CameraInfoMap.find(iKey);
		//if( it != KMacro::m_CameraInfoMap.end())
		//{
		//	MessageBox(0, "event.txt -> Key Duplication", "Error", MB_ICONERROR | MB_SYSTEMMODAL );
		//	KMacro::m_CameraInfoMap.erase(it);
		//}
		if ( FindCameraInfo(iKey) )
		{
			MessageBox(0, "event.txt -> Key Duplication", "Error", MB_ICONERROR | MB_SYSTEMMODAL );
			SAFE_DELETE_ARRAY(t_pKeyFrame);
		}
	}
	if ( nLoop >= nKeyCount )
	{
		MessageBox(0, "event.txt -> m_fDelayTime >= fTotTime", "Error", MB_ICONERROR | MB_SYSTEMMODAL );
		nLoop = 0;
	}

#endif

	if (t_pKeyFrame)
	{
		t_CameraInfoItem item;
		item.first = iKey;
		KMacro::m_CameraInfoMap.insert(item);
		CameraInfo * itkey = FindCameraInfo(iKey);
		itkey->m_nKeyCount = nKeyCount;
		itkey->m_pKeyFrame = t_pKeyFrame;
		itkey->m_nLoop = nLoop;
	}

	return TRUE;
}

BOOL KMacro::ProcessXLate( lisp::var param)
{
	param.pop();
	lisp::var key = param.pop();

	LPCTSTR pKey = ( LPCTSTR) key.pop();
	if( stricmp( "key", pKey) != 0)
		return FALSE;

	pKey = key.pop();
	if( pKey == 0)
		return FALSE;

	t_SkillMap::iterator it = m_SkillMap.find(  pKey);
	if( it == m_SkillMap.end())
		return FALSE;

	CSkill* pDest = (*it).second;
	if( NULL == pDest)
		return FALSE;

	pDest->m_szDesc = "";
	pDest->m_szName = "";
	pDest->m_szDescTin = "";
	pDest->m_szNameTin = "";
	pDest->m_szAbility = "";

	for ( ; param.consp() ; ) 
	{
		lisp::var list = param.pop();

		LPCSTR attribute = list.pop();
		if( attribute == 0)
			return FALSE;
	
		ATTRIBUTE attr = FindAttribute( attribute);
		pDest->Set( attr, list);
	}
	return TRUE;
}


void KMacro::CMacroBase::LoadBmp()
{
	ASSERT( m_hBmp == 0);

	static char buf[ MAX_PATH];
	
	if(
		( KGameSys::ChkCountryCode( KGameSys::CHI) && m_szIconTin.size() > 0) ||
		( !KGameSys::IsAdultVersion() && m_szIconTin.size() > 0))
		_snprintf( buf, MAX_PATH, ".\\Data\\HyperText\\%s.bmp", m_szIconTin.c_str());
	else		
		_snprintf( buf, MAX_PATH, ".\\Data\\HyperText\\%s.bmp", m_szIcon.c_str());		

	m_hBmp = (HBITMAP) LoadImage(0, buf, IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);

#ifdef _DEBUG
	if( m_hBmp == 0) {
		DWORD dwError = GetLastError();
		{
			TRACE( "%s bitmap can't find LastError = %x\n", buf, dwError);
		}
	}
#endif

	for( int i=0; i<MAX_IMAGEEX; i++)
	{
		if( !strcmp( m_szIconEX[i].c_str(), ""))
			break;

		_snprintf( buf, MAX_PATH, ".\\Data\\HyperText\\%s.bmp", m_szIconEX[i].c_str());
		m_hBmpEX[i] = (HBITMAP) LoadImage(0, buf, IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);

#ifdef _DEBUG
		if( m_hBmpEX[i] == 0) {
			DWORD dwError = GetLastError();
			{
				TRACE( "%s bitmap can't find LastError = %x\n", buf, dwError);
			}
		}
#endif
	}
}

void KMacro::CMacroBase::ReleaseBmp()
{
	DeleteObject( m_hBmp);
	m_hBmp = 0;

	for( int i=0; i<MAX_IMAGEEX; i++)
	{
		if( m_hBmpEX[i] != 0)
		{
			DeleteObject( m_hBmpEX[i]);
			m_hBmpEX[i] = 0;
		}
	}
}

KMacro::CMacroBase* KMacro::FindMacro( DWORD dwKey)
{
	if( dwKey == 0)
		return NULL;

	t_MacroMap::iterator it = m_MacroMap.find( dwKey);
	if( it != m_MacroMap.end())
	{
		KMacro::CMacroBase *pMacro = (*it).second;
		if (pMacro->m_bTest && !(KGameSys::m_dwSystem & (1 << SYS_TESTSRV)))
			return NULL;
		return pMacro;
	}


	return NULL;
}

KMacro::CodeInfo* KMacro::FindMonsterInfo( DWORD dwKey)
{
	t_MonsterInfoMap::iterator it = m_MonsterInfoMap.find( dwKey);
	if( it != m_MonsterInfoMap.end())
		return &(*it).second;

	return NULL;
}

KMacro::BoneInfo* KMacro::FindMonsterBoneInfo( DWORD dwKey)
{
	t_MonsterBoneInfoMap::iterator it = m_MonsterBoneInfoMap.find( dwKey);
	if( it != m_MonsterBoneInfoMap.end())
		return &(*it).second;

	return NULL;
}

KMacro::CodeInfo* KMacro::FindNpcInfo( DWORD dwKey)
{
	t_NpcInfoMap::iterator it = m_NpcInfoMap.find( dwKey);
	if( it != m_NpcInfoMap.end())
		return &(*it).second;

	return NULL;
}

KMacro::BoneInfo* KMacro::FindNpcBoneInfo( DWORD dwKey)
{
	t_NpcBoneInfoMap::iterator it = m_NpcBoneInfoMap.find( dwKey);
	if( it != m_NpcBoneInfoMap.end())
		return &(*it).second;

	return NULL;
}

KMacro::CodeInfo* KMacro::FindCharacterInfo( DWORD dwKey)
{
	t_CharacterInfoMap::iterator it = m_CharacterInfoMap.find( dwKey);
	if( it != m_CharacterInfoMap.end())
		return &(*it).second;

	return NULL;
}

KMacro::BoneInfo* KMacro::FindCharacterBoneInfo( DWORD dwKey)
{
	t_CharacterBoneInfoMap::iterator it = m_CharacterBoneInfoMap.find( dwKey);
	if( it != m_CharacterBoneInfoMap.end())
		return &(*it).second;

	return NULL;
}

KMacro::CodeInfo* KMacro::FindShinsuInfo( int type, int level)
{
	DWORD dwKey = level * 10 + type;
	t_ShinsuInfoMap::iterator it = m_ShinsuInfoMap.find( dwKey);
	if( it != m_ShinsuInfoMap.end())
		return &(*it).second;

	return NULL;
}

KMacro::BoneInfo* KMacro::FindShinsuBoneInfo( int type, int level)
{
	DWORD dwKey;
	if (level < 3)
		dwKey = type;
	else
		dwKey = level * 10 + type;
	t_ShinsuBoneInfoMap::iterator it = m_ShinsuBoneInfoMap.find( dwKey);
	if( it != m_ShinsuBoneInfoMap.end())
		return &(*it).second;

	return NULL;
}

KMacro::CameraInfo* KMacro::FindCameraInfo( DWORD dwKey) //diob= 카메라: 맵
{
	t_CameraInfoMap::iterator it = KMacro::m_CameraInfoMap.find( dwKey);
	if( it != KMacro::m_CameraInfoMap.end())
		return &(*it).second;

	return NULL;
}

KMacro::CStore* KMacro::FindStore( int key)
{
	t_StoreMap::iterator it = m_StoreMap.find( key);
	if( it != m_StoreMap.end())
		return &(*it).second;

	return NULL;
}

KMacro::CShinsu_Ability* KMacro::FindShinsu_Ability( int key)
{
	t_ShinsuAbilityMap::iterator it = m_ShinsuAbilityMap.find( key);
	if( it != m_ShinsuAbilityMap.end())
		return &(*it).second;

	return NULL;
}

KMacro::CTipSystem* KMacro::FindTipSystem( BYTE byLevel)
{
	if( m_TipSystemMap.size() == 0 || m_TipRankMap.size() == 0)
		return NULL;

	int nCount=0;	
	int nRand=0;
	int nPro=0;
	BYTE byRank=1;
	int nRankRand = rand() %100 +1;	
	static int nSaveTipNumber[2]={0,};

	for( unsigned int i=1; i<m_TipRankMap.size()+1; i++)
	{
		t_TipRankMap::iterator itrank = m_TipRankMap.find( i);
		
		if( nPro <= nRankRand && nPro + (*itrank).second >= nRankRand)
		{
			byRank = (*itrank).first;
			break;
		}
		nPro += (*itrank).second;
	}

	t_TipSystemMap::iterator it;
	for( it = m_TipSystemMap.begin(); it != m_TipSystemMap.end(); ++it)
	{
		if( (*it).m_byRank == byRank)
			nCount++; 
	}

	if( nCount <= 0)
		return NULL;

	int nLoop=0;
	while( 1)
	{
		nRand = rand() % nCount +1;
		if( nSaveTipNumber[0] != byRank || nSaveTipNumber[1] != nRand)
			break;

		nLoop++;
		if( nLoop > 10)
			return NULL;
	}

	for( it = m_TipSystemMap.begin(); it != m_TipSystemMap.end(); ++it)
	{			
		if( (*it).m_byLevelLimit[0] == 0 && (*it).m_byLevelLimit[1] == 0)
		{
			if( (*it).m_byRank == byRank && (*it).m_dwKey == nRand)
			{
				nSaveTipNumber[0] = byRank;
				nSaveTipNumber[1] = nRand;
				return &(*it);
			}
		}
		else
		{
			if( (*it).m_byRank == byRank &&
				(*it).m_dwKey == nRand &&
				(*it).m_byLevelLimit[0] <= byLevel &&
				(*it).m_byLevelLimit[1] >= byLevel)
			{
				nSaveTipNumber[0] = byRank;
				nSaveTipNumber[1] = nRand;
				return &(*it);
			}
		}
	}

	return NULL;
}

int KMacro::FindCastleName( int nKey)
{
	for( t_CastleList::iterator it = m_Castle.begin(); it != m_Castle.end(); ++it)
	{
		if( (*it).m_nKey == nKey)
			return (*it).m_nNameIndex;
	}

	return 0;
}


int KMacro::FindCastleGateName( int nKey, int nGate)
{
	for( t_CastleList::iterator it = m_Castle.begin(); it != m_Castle.end(); ++it)
	{
		if( (*it).m_nKey == nKey)
			return (*it).m_nGateIndex[nGate];
	}

	return 0;
}

KMacro::CMiniMapSize* KMacro::FindMiniMapSize( int key)
{
	t_MinimapMap::iterator it = m_MinimapMap.find( key);
	if( it != m_MinimapMap.end())
		return &(*it).second;

	return NULL;
}

KMacro::CMiniMapSize* KMacro::FindMiniMapSize( LPCTSTR lpMapName)
{
	for( t_MinimapMap::iterator it = m_MinimapMap.begin(); it != m_MinimapMap.end(); ++it)
	{
		if( !strcmp( (*it).second.strMapName.c_str(), lpMapName))
			return &(*it).second;
	}

	return NULL;
}

LPCTSTR KMacro::SystemName( int index)
{
	CSystem* pSys = FindSystem( index);
	if( NULL == pSys)
		return s_null;

	return pSys->GetName();
}


BOOL KMsg::CreateSysMessageDB( lisp::var param)
{
	return CreateDB( KMsg::T_SYS, param);
}

BOOL KMsg::CreateItemNameDB( lisp::var param)
{
	return CreateDB( KMsg::T_ITEMNAME, param);
}

BOOL KMsg::CreateItemDescDB( lisp::var param)
{
	return CreateDB( KMsg::T_ITEMDESC, param);
}

BOOL KMsg::CreatePrefixNameDB( lisp::var param)
{
	return CreateDB( KMsg::T_PREFIX, param);
}

BOOL KMsg::CreateNpcNameDB( lisp::var param) 
{
	return CreateDB( KMsg::T_NPCNAME, param);
}
BOOL KMsg::CreateMonsterNameDB( lisp::var param)
{
	return CreateDB( KMsg::T_MONSTERNAME, param);
}
BOOL KMsg::CreateShinsuNameDB( lisp::var param)
{
	return CreateDB( KMsg::T_SHINSUNAME, param);
}
BOOL KMsg::CreateRevivalNameDB( lisp::var param)
{
	return CreateDB( KMsg::T_REVIVAL, param);
}

const char* KMsg::Get( int index)
{
	DWORD dwKey = MakeKey( T_SYS, index);

	t_MsgMap::iterator it = m_MsgMap.find( dwKey);
	if( it != m_MsgMap.end()) {	
			return (*it).second.c_str();		
	}

	// The classic message package predates the prayer restrictions.
	if (index == 1441)
		return "You cannot do that while praying.";

	return s_null;
}

BOOL KMsg::ChangeMsg(int index_, std::string str_)
{
    DWORD dwKey = MakeKey(T_SYS, index_);

    t_MsgMap::iterator it = m_MsgMap.find(dwKey);

    if (it != m_MsgMap.end()) 
    {	
        (*it).second = str_;		
        return TRUE;
    }

    return FALSE;
}

const char* KMsg::Get_EX( int index)
{
	DWORD dwKey = MakeKey( T_SYS, index);

	t_MsgMap::iterator it = m_MsgMap.find( dwKey);
	if( it != m_MsgMap.end())
	{
		if( Control::m_bHongKong)
		{
			size_t len = strlen( (*it).second.c_str());

			wchar_t *pStart = (wchar_t *) _alloca((len + 1) * sizeof(wchar_t));
			wchar_t *pChar = pStart;
			
			char *pNewBuffer = (char *) _alloca(len+1);
			GB2Big(pNewBuffer, (*it).second.c_str(), -1);
			static char Buffer[MAX_PATH];
			sprintf( Buffer, "%s", pNewBuffer);

			return Buffer;
		}
		else		
			return (*it).second.c_str();		
	}


	// static char s_null[] = "";
	return s_null;
}

int KMsg::GetItemIndex(BYTE byType, LPCSTR name)
{
    int size = m_MsgMap.size();

    for (int i = 0; i < size; i++)
    {
        if (!strcmp(KMsg::Get(byType, i), name))
        {
            for (size_t z = 0; z < KMacro::m_MacroMap.size(); z++)
            {
                KMacro::CItem* pItem = (KMacro::CItem*)KMacro::FindMacro(KMacro::CMacroBase::MT_ITEM, z);

                if (pItem && pItem->m_nName == i)
                    return z;
            }

            return i;
        }        
    }    

    return 0;
}

const char* KMsg::GetItemNameFromItemIndex(int itemIndex_)
{
    return KMsg::Get(KMsg::T_ITEMNAME, (KMacro::FindItem(itemIndex_)->m_nName));
}

const char* KMsg::GetItemNameFromItemIID(int iid_)
{    
    return KMsg::Get(KMsg::T_ITEMNAME, (KMacro::FindItem(KMainCharInfo::FindItemFromIID(iid_)->wIndex)->m_nName));
}

const char* KMsg::Get( BYTE byType, int index)
{
	DWORD dwKey = MakeKey( byType, index);

	t_MsgMap::iterator it = m_MsgMap.find( dwKey);
	if( it != m_MsgMap.end())
		return (*it).second.c_str();

	return s_null;
}

std::string KMsg::Make( LPCSTR msg, ...)
{
	if( !msg)
		return s_null;

	static std::vector< char> buf;
	buf.resize( strlen( msg) + 1024);
	va_list	valist;
	va_start(valist, msg);
	int n = ExpandStringV( &buf[ 0], buf.size(), msg, (const char **) valist);
	va_end(valist);
	return std::string( &buf[ 0]);
}

std::string KMsg::Make( int index, ...)
{
	LPCTSTR msg = KMsg::Get( index);
	if( !msg)
		return s_null;

	static std::vector< char> buf;
	buf.resize( strlen( msg) + 1024);
	va_list	valist;
	va_start(valist, index);
	int n = ExpandStringV( &buf[ 0], buf.size(), msg, (const char **) valist);
	va_end(valist);
	return std::string( &buf[ 0]);
}

const char* KMsg::SkillName( int index)
{
	KMacro::CSkill* pSkill = KMacro::FindSkill( index);
	if( NULL == pSkill)
		return s_null;

	return pSkill->GetName();
}

void KMsg::BitChangeInfo( __int64 before, __int64 after, DWORD flag, LPCTSTR pMsg, int nColor)
{
	if( NULL == pMsg) 
		return;

	if( (before&flag) == (after&flag))
		return;

	std::string s;

	if( after&flag)
		s = Make( 127, pMsg);
	else 
		s = Make( 128, pMsg);

	KGameSys::AddInfoMessage( s.c_str(), nColor, KGameSys::MSG_SKILL);
}

// KConfigEncode

void  KConfigEncode::EncodeFile( char* src, char* dest)
{
	FILE *fpSrc = fopen( src, "rb");
	ASSERT( fpSrc != 0);
	if ( fpSrc == 0 )	return;

	fseek(fpSrc, 0, SEEK_END);
	int size = ftell(fpSrc);
	char *buffer = (char *) _alloca(size);
	rewind(fpSrc);
	fread(buffer, 1, size, fpSrc);
	fclose(fpSrc);

	FILE *fpDst = fopen( dest, "wb");

	// ASSERT( fpDst != 0);
	if( fpDst == 0)
		return;

	Encode( 4, ( BYTE*) buffer, size);
	fwrite( buffer, 1, size, fpDst);
	fclose( fpDst);
}

// CBaseMacro
BOOL KMacro::CreateMacro( KMacro::CMacroBase* pMacro, lisp::var param)
{
	pMacro->Load( param);

	t_MacroMap::iterator it = m_MacroMap.find( pMacro->m_dwKey);

	if( it != m_MacroMap.end()) {
		TRACE( "매크로가 중복됩니다\n");
		//delete pMacro;
		//return TRUE;
		m_MacroMap.erase(it);
	}

	m_MacroMap.insert( t_MacroItem( pMacro->m_dwKey, pMacro));

	return TRUE;
}


BOOL KMacro::CreatePrefixDB( lisp::var param)
{
	return CreateMacro( new CPrefix, param);
}

BOOL KMacro::CreateItemDB( lisp::var param)
{
	return CreateMacro( new CItem(), param);
}

BOOL KMacro::CreateMacroDB( lisp::var param)
{
	return CreateMacro( new CSystem(), param);
}

BOOL KMacro::CreateSkillDB( lisp::var param)
{
	CSkill* pSkill = new CSkill();
	BOOL bRet = CreateMacro( pSkill, param );

	if( bRet)
	{
		t_SkillMap::iterator it = m_SkillMap.find(pSkill->m_szKey);
		if( it != m_SkillMap.end())
		{
			TRACE("Error CreateSkillDB -> Key Duplication\n");
			m_SkillMap.erase(it);
		}
		m_SkillMap.insert( t_SkillMap::value_type( pSkill->m_szKey, pSkill));
	}

	return bRet;
}

BOOL KMacro::CreateSkillBuffDB( lisp::var param)
{
	return CreateMacro( new CSkillBuff(), param);
}

BOOL KMacro::CreateTipSystemBMPDB( lisp::var param)
{
	return CreateMacro( new CTipSystemBMP(), param);
}

BOOL KMacro::CreateRankProDB( lisp::var param)
{
	for ( ; param.consp() ; ) 
	{
		t_TipRankItem tipRank;

		lisp::var list = param.pop();
		LPCSTR attribute = list.pop();

		if( attribute == 0)
			return FALSE;

		switch( FindAttribute(attribute) )
		{
			case A_RANK:
				{
					tipRank.first =  (int) list.pop();
					tipRank.second = (int) list.pop();
				} break;
		}

		m_TipRankMap.insert( tipRank);
	}	

	return TRUE;
}

BOOL KMacro::CreateTipSystemDB( lisp::var param)
{
	CTipSystem tip;
//	t_TipSystemItem tip;

	for ( ; param.consp() ; ) 
	{
		lisp::var list = param.pop();
		LPCSTR attribute = list.pop();

		if( attribute == 0)
			return FALSE;

		switch( FindAttribute(attribute) )
		{
			case A_KEY:
				{					
//					tip.first = ( int) list.pop();
				} break;
			case A_RANK:
				{
					tip.m_byRank = (int) list.pop();
					tip.m_dwKey = (int) list.pop();
				} break;
			case A_LEVEL:
				{
					tip.m_byLevelLimit[0] = (int) list.pop();
					tip.m_byLevelLimit[1] = (int) list.pop();
				} break;
			case A_COMPARE:
				{
					tip.m_nTimeLimit = (int) list.pop();
					tip.m_byColor = (int) list.pop();
				} break;
			case A_DESC:
				{					
					tip.m_szDesc = (LPCTSTR) list.pop();
				} break;
			case A_IMAGE:
				{
					tip.m_szBmpFile = (LPCTSTR) list.pop();
				} break;
		}
	}

	m_TipSystemMap.insert( m_TipSystemMap.end(), tip);

	return TRUE;
}

BOOL KMacro::CreateMiniMapSizeDB( lisp::var param)
{
	t_MinimapItem item;

	for ( ; param.consp() ; ) 
	{
		lisp::var list = param.pop();
		LPCSTR attribute = list.pop();

		if( attribute == 0)
			return FALSE;

		switch( FindAttribute(attribute) )
		{
			case A_INDEX:
				{
					item.first = ( int) list.pop();					
				} break;
			case A_SIZE:
				{
					item.second.m_nSizeX = (int) list.pop();
					item.second.m_nSizeY = (int) list.pop();
				} break;
			case A_WIDTH:
				{
					item.second.m_nTileWidht = (int) list.pop();				
				} break;
			case A_HEIGHT:
				{
					item.second.m_nTileHeight = (int) list.pop();
				} break;
			case A_MAPLEFT:
				{
					item.second.m_nMap_left = (int) list.pop();
				} break;
			case A_MAPBOTTOM:
				{
					item.second.m_nMap_bottom = (int) list.pop();
				} break;
			case A_CORRECTION:
				{
					item.second.m_nCorrection = (int) list.pop();
				} break;
			case A_MAPNAME:
				{
					item.second.strMapName = (LPCTSTR) list.pop();
				} break;
		}
	}

	m_MinimapMap.insert( item);

	return TRUE;
}

BOOL KMacro::CreateCastleDB( lisp::var param)
{
	CCastleList Castle;	

	for ( ; param.consp() ; ) 
	{
		lisp::var list = param.pop();
		LPCSTR attribute = list.pop();

		if( attribute == 0)
			return FALSE;

		switch( FindAttribute(attribute) )
		{
			case A_KEY:
				{					
					Castle.m_nKey = ( int) list.pop();
				} break;
			case A_NAME:
				{
					Castle.m_nNameIndex = ( int) list.pop();
				} break;
			case A_GATENAME:
				{			
					for( int i=0; !list.null(); i++)			
						Castle.m_nGateIndex[i] = (int) list.pop();	

				} break;
		}
	}

	m_Castle.insert( m_Castle.end(), Castle);

	return TRUE;
}

BOOL KMacro::CreateShinsu_Ability( lisp::var param)
{
	t_ShinsuAbilityItem ShinsuAbility;

	for ( ; param.consp() ; ) 
	{
		lisp::var list = param.pop();
		LPCSTR attribute = list.pop();

		if( attribute == 0)
			return FALSE;

		switch( FindAttribute( attribute))
		{
		case A_KEY:
			ShinsuAbility.first = ( int) list.pop();
			break;
		case A_RANGE:		
			ShinsuAbility.second.m_nRange = ( int) list.pop();
			break;
		case A_NAME:
			ShinsuAbility.second.strName = (LPCTSTR) list.pop();
			break;
		}
	}	

	m_ShinsuAbilityMap.insert( ShinsuAbility);

	return TRUE;
}


BOOL KMacro::CMacroBase::Load( lisp::var param)
{
	for ( ; param.consp() ; ) 
	{
		lisp::var list = param.pop();
		LPCSTR attribute = list.pop();
		if( attribute == 0)
			return FALSE;
		
		if( !Set( FindAttribute( attribute), list))
			return FALSE;
	}

	return TRUE;
}

BOOL KMacro::CMacroBase::Set( int attribute, lisp::var param)
{
	switch( attribute)
	{
	case A_TARGET:
		m_bWantTarget = TRUE;
		break;

	case A_IMAGE:
		{
			m_szIcon = ( LPCSTR) param.pop();
			m_szIconTin = ( LPCSTR) param.pop();
		}
		break;
	case A_IMAGEEX:
		{				
			for( int i=0; !param.null(); i++)			
				m_szIconEX[i] = ( LPCSTR) param.pop();
		}
		break;
	}

	return TRUE;
}

// CItem

class iless
{
public:
	bool operator()(const std::string& a, const std::string& b) const {
		return stricmp(a.c_str(), b.c_str()) < 0;
	}
	bool operator()(const char *a, const std::string& b) const {
		return stricmp(a, b.c_str()) < 0;
	}
	bool operator()(const std::string& a, const char *b) const {
		return stricmp(a.c_str(), b) < 0;
	}
	bool operator()(const char *a, const char *b) const {
		return stricmp(a, b) < 0;
	}
};

typedef std::map<const char*, int, iless> KeyMap;
static KeyMap g_mapKey;
static KeyMap::value_type g_keys[] = 
{
	KeyMap::value_type( "weapon", IC_WEAPON),
	KeyMap::value_type( "defense", IC_DEFENSE),
	KeyMap::value_type( "ornament", IC_ORNAMENT),
	KeyMap::value_type( "general", IC_GENERAL),
	KeyMap::value_type( "quest", IC_QUEST),
    KeyMap::value_type( "fish", ISC_FISH),
	KeyMap::value_type( "transform", IC_TRANSFORM),
	KeyMap::value_type( "sword", ISC_SWORD),
	KeyMap::value_type( "sword2h", ISC_SWORD2HAND),	
	KeyMap::value_type( "wand", ISC_WAND),
	KeyMap::value_type( "bow", ISC_BOW),
	KeyMap::value_type( "shield", ISC_SHIELD),
	KeyMap::value_type( "helmet", ISC_HELMET),
	KeyMap::value_type( "upperarmor", ISC_UPPERARMOR),
	KeyMap::value_type( "lowerarmor", ISC_LOWERARMOR),
	KeyMap::value_type( "gauntlet", ISC_GAUNTLET),
	KeyMap::value_type( "boots", ISC_BOOTS),
	KeyMap::value_type( "ring", ISC_RING),
	KeyMap::value_type( "trinket", ISC_TRINKET),
	KeyMap::value_type( "refresh", ISC_REFRESH),
	KeyMap::value_type( "charm", ISC_CHARM),
	KeyMap::value_type( "gem", ISC_GEM),
	KeyMap::value_type( "money", IC_MONEY),
	KeyMap::value_type( "coin", ISC_COIN),
	KeyMap::value_type( "repair", ISC_REPAIR),
	KeyMap::value_type( "necklace", ISC_NECKLACE),	
	KeyMap::value_type( "cocoon", ISC_COCOON),		
	KeyMap::value_type( "mask", ISC_MASK),
	KeyMap::value_type( "standard", ISC_STANDARD),
	KeyMap::value_type( "knight", PC_KNIGHT),
	KeyMap::value_type( "mage", PC_MAGE),
	KeyMap::value_type( "archer", PC_ARCHER),
	KeyMap::value_type( "warrior", PC_WARRIOR),
	KeyMap::value_type( "assassin", PC_ASSASSIN),
	KeyMap::value_type( "talisman", PC_TALISMAN),
	KeyMap::value_type( "spiritknight", PC_SPIRITKNIGHT),
	KeyMap::value_type( "monk", PC_MONK),
	KeyMap::value_type( "hp", P_CURHP),
	KeyMap::value_type( "mp", P_CURMP),
	KeyMap::value_type( "yungsang", 100),
	KeyMap::value_type( "tuguk", 104),
	KeyMap::value_type( "gunchi", 106),
	KeyMap::value_type( "monster", 108),
	KeyMap::value_type( "rest", KMacro::CMacroBase::ACTION_REST),
	KeyMap::value_type( "onoffhyperview", KMacro::CMacroBase::ACTION_HYPERVIEW_ONOFF),
	KeyMap::value_type( "trade", KMacro::CSystem::ACTION_TRADE),
	KeyMap::value_type( "pick", KMacro::CSystem::ACTION_PICK),
	KeyMap::value_type( "party", KMacro::CSystem::ACTION_PARTY),

	// skill start 스킬 관련 스크립트
	KeyMap::value_type( "active", KMacro::CSkill::ST_ACTIVE),							// 액티브
	KeyMap::value_type( "chant", KMacro::CSkill::ST_CHANT),
	KeyMap::value_type( "passive", KMacro::CSkill::ST_PASSIVE),							// 패시브
	KeyMap::value_type( "use", KMacro::CSkill::SU_USE),									// 타겟 스킬
	KeyMap::value_type( "once", KMacro::CSkill::SU_ONCE),								// 범위 스킬
	KeyMap::value_type( "etc", KMacro::CSkill::SU_ETC),
	KeyMap::value_type( "d_none", KMacro::CSkill::SD_NONE),
	KeyMap::value_type( "d_weapon", KMacro::CSkill::SD_WEAPON),
	KeyMap::value_type( "d_range", KMacro::CSkill::SD_RANGE),
	KeyMap::value_type( "d_rangeweapon", KMacro::CSkill::SD_RANGEWEAPON),
	KeyMap::value_type( "d_skill", KMacro::CSkill::SD_SKILL),
	KeyMap::value_type( "none", 0),														// 단
	KeyMap::value_type( "attackauto", KMacro::CSkill::SA_ATTACKAUTO),					// 연속 공격
	KeyMap::value_type( "mul", KMacro::CSkill::OP_MUL),									// 곱하기
	KeyMap::value_type( "div", KMacro::CSkill::OP_DIV),									// 나누기
	KeyMap::value_type( "plus", KMacro::CSkill::OP_PLUS),								// 더하기
	KeyMap::value_type( "minus", KMacro::CSkill::OP_MINUS),								// 빼기
	KeyMap::value_type( "skill_level", KMacro::CSkill::V_SKILL_LEVEL),					// 스킬 레벨
	KeyMap::value_type( "char_level", KMacro::CSkill::V_CHAR_LEVEL),					// 레벨
	KeyMap::value_type( "char_int", KMacro::CSkill::V_CHAR_INT),						// 지능	// 스킬 공격력, 기본 마법 공격력 증가
	KeyMap::value_type( "char_hth", KMacro::CSkill::V_CHAR_HTH),						// 건강	// 최대 HP량, HP 최복량, 방어력(대) 증가
	KeyMap::value_type( "char_wis", KMacro::CSkill::V_CHAR_WIS),						// 지혜	// 최대 MP량, MP 회복량 증가
	KeyMap::value_type( "char_dex", KMacro::CSkill::V_CHAR_DEX),						// 민첩	// 원거리 공격력, 공격 성공률, 회피율, 크리티컬 발동 활률 증가
	KeyMap::value_type( "char_str", KMacro::CSkill::V_CHAR_STR),						// 힘	// 근거리 공격력, 방어력 증가(소)
	KeyMap::value_type( "weapon_range", KMacro::CSkill::V_WEAPON_RANGE),				// 무기 사거리
	KeyMap::value_type( "weapon_speed", KMacro::CSkill::V_WEAPON_SPEED),				// 무기 스피드
	KeyMap::value_type( "lightning_mastery", KMacro::CSkill::V_LIGHTNING_MASTERY),
	KeyMap::value_type( "ice_mastery", KMacro::CSkill::V_ICE_MASTERY),
	KeyMap::value_type( "fire_mastery", KMacro::CSkill::V_FIRE_MASTERY),
	KeyMap::value_type( "shield_application", KMacro::CSkill::V_SHIELD_APPLICATION),
	KeyMap::value_type( "evade", KMacro::CSkill::V_EVADE),
	// skill end

	KeyMap::value_type( "stall", KMacro::CSystem::ACTION_STALL),
	KeyMap::value_type( "guild", KMacro::CSystem::ACTION_GUILD),
	KeyMap::value_type( "transformskill", KMacro::CSystem::ACTION_TRANSFORM),
	KeyMap::value_type( "mastersystem", KMacro::CSystem::ACTION_MASTERSYSTEM),
	KeyMap::value_type( "saveposition", KMacro::CSystem::ACTION_SAVEPOSITIONSYSTEM),
	KeyMap::value_type( "friend", KMacro::CSystem::ACTION_FRIEND),
	KeyMap::value_type( "whisper", KMacro::CSystem::ACTION_WHISPER),
	KeyMap::value_type( "hangdong0", KMacro::CSystem::ACTION_HANGDONG0),		// sea 20051026 캐릭터 애니메이션 추가 
	KeyMap::value_type( "hangdong1", KMacro::CSystem::ACTION_HANGDONG1),
	KeyMap::value_type( "hangdong2", KMacro::CSystem::ACTION_HANGDONG2),
	KeyMap::value_type( "hangdong3", KMacro::CSystem::ACTION_HANGDONG3),
	KeyMap::value_type( "hangdong4", KMacro::CSystem::ACTION_HANGDONG4),
	KeyMap::value_type( "hangdong5", KMacro::CSystem::ACTION_HANGDONG5),
	KeyMap::value_type( "hangdong6", KMacro::CSystem::ACTION_HANGDONG6),
	KeyMap::value_type( "hangdong7", KMacro::CSystem::ACTION_HANGDONG7),
	KeyMap::value_type( "hangdong8", KMacro::CSystem::ACTION_HANGDONG8),
	KeyMap::value_type( "hangdong9", KMacro::CSystem::ACTION_HANGDONG9),
	KeyMap::value_type( "hangdong10", KMacro::CSystem::ACTION_HANGDONG10),
	KeyMap::value_type( "hangdong11", KMacro::CSystem::ACTION_HANGDONG11),
	KeyMap::value_type( "hangdong12", KMacro::CSystem::ACTION_HANGDONG12),
	KeyMap::value_type( "hangdong13", KMacro::CSystem::ACTION_HANGDONG13),
	KeyMap::value_type( "hangdong14", KMacro::CSystem::ACTION_HANGDONG14),
	KeyMap::value_type( "hangdong15", KMacro::CSystem::ACTION_HANGDONG15),
	KeyMap::value_type( "hangdong16", KMacro::CSystem::ACTION_HANGDONG16),
	KeyMap::value_type( "hangdong17", KMacro::CSystem::ACTION_HANGDONG17),
	KeyMap::value_type( "hangdong18", KMacro::CSystem::ACTION_HANGDONG18),
	KeyMap::value_type( "hangdong19", KMacro::CSystem::ACTION_HANGDONG19),
	KeyMap::value_type( "datelimititem", IC_DATELIMIT ), // DEF_STEALTH_DIOB_080311
};

int FindKey( const char* szKey)
{
	static bool bFirst = true;
	if( bFirst)
	{
		int nSize = sizeof( g_keys) / sizeof( *g_keys);
		for( int i = 0; i < nSize; i++)
		{
			std::pair<KeyMap::iterator, bool> r = g_mapKey.insert( g_keys[i]);
			//if( !r.second)
			//	ELOG( "CInitItem: pen() Duplicate Key. (key:%d)", i);
		}

		bFirst = false;
	}


	KeyMap::iterator it = g_mapKey.find( szKey);
	if( it == g_mapKey.end())
		return INVALID_PROPERTY;
	return it->second;
}

/*
******************************************************************

함    수    명 : Set

설          명 : 아이템의 속성을 텍스트로 부터 읽어 들인다

******************************************************************
*/
BOOL KMacro::CItem::Set( int attribute, lisp::var param)
{
	switch( attribute)
	{
//  아이템 가격
	case A_BUY:
		m_nBuy = ( int) param.pop();
		break;
//  아이템 판매 가격
	case A_SELL:
		m_nSell = ( int) param.pop();
		break;
//  소모성아이템유무
	case A_USEABLE:
		if( (int) param.pop() == 1)
			m_dwInfo |= ITEMINFO_USEABLE;
		break;
//  중첩성유무
	case A_PLURAL:
		if( (int) param.pop() == 1)
			m_dwInfo |= ITEMINFO_PLURAL;
		break;
//  착용성유무
	case A_WEARABLE:
		if( (int) param.pop() == 1)
			m_dwInfo |= ITEMINFO_WEARABLE;
		break;
//  다시 자신을 호출한다!!
	case A_SPECIALTY:
		return Load( param);
		break;
//  렙제 설정
	case A_LIMIT:
		{
			const char* limit = param.pop();
			const int limitLevel = (int) param.pop();
			const bool allJobs = stricmp(limit, "all") == 0;
			const bool classRestricted = stricmp(limit, "knight") == 0 ||
				stricmp(limit, "archer") == 0 || stricmp(limit, "mage") == 0
				;

			m_byLimit = allJobs ? 100 : FindKey(limit);
			m_byLimitLevel = allJobs || classRestricted ? limitLevel : 0;

			ASSERT( m_byLimit != 0xFF);
#ifdef _DEBUG
			if( m_byLimit == 0xFF)
				TRACE( limit);
#endif
		}
		break;
//  명궁점수(명궁력인듯)
	case A_HIT:
		m_byHit = (int) param.pop();
		break;
//  사거리
	case A_RANGE:
		m_wRange = ( int) param.pop();
		break;
//  공격력(최소, 최대)
	case A_ATTACK: 
		m_nAttackMin = ( int ) param.pop();
		m_nAttackMax = ( int ) param.pop();
		break;
//  마법공격력(최소, 최대)
	case A_MAGICATTACK:
		m_nMagicAttackMin = ( int) param.pop();
		m_nMagicAttackMax = ( int) param.pop();
		break;
//  화염저항
	case A_RESISTFIRE:
		m_byResistFire = ( int ) param.pop();
		break;
//  빙결저항
	case A_RESISTICE:
		m_byResistIce = ( int ) param.pop();
		break;
//  뇌격저항
	case A_RESISTLITNING:
		m_byResistLitning = ( int ) param.pop();
		break;
//  저주저항
	case A_RESISTCURSE:
		m_byResistCurse = ( int ) param.pop();
		break; 
//  무속성저항
	case A_RESISTPALSY:
		m_byResistPalsy = ( int ) param.pop();
		break;
//  흡수력
	case A_ABSORB:
		m_byAbsorb = ( int ) param.pop();
		break;
//  방어력
	case A_DEFENSE:
		m_byDefense = ( int ) param.pop();
		break;
//  회피점수
	case A_DODGE:
		m_byDodge = ( int) param.pop();
		break;
//  부적(힘, 명중, 마법, 방어, 회피순)
	case A_CHARMING:
		{
			LPCTSTR pKind = param.pop();
			if (!strcmp(pKind,"xattack"))
			{
				m_byCharming = CHARMING_XATTACK;
			}
			else if (!strcmp(pKind,"xhit"))
			{
				m_byCharming = CHARMING_XHIT;
			}
			else if (!strcmp(pKind,"xmagic"))
			{
				m_byCharming = CHARMING_XMAGIC;
			}
			else if (!strcmp(pKind,"xdefense"))
			{
				m_byCharming = CHARMING_XDEFENSE;
			}
			else if (!strcmp(pKind,"xdodge"))
			{
				m_byCharming = CHARMING_XDODGE;
			}
			else
			{
				TRACE("invalid charming attribute '%s'\n",pKind);
			}
		}
		break;

	case A_LEVEL:
		m_nLevel = ( int) param.pop();
		break;
//  아이템 이름
	case A_NAME:
		m_nName = ( int) param.pop();
		break;
//  아이템 설명
	case A_DESC:
		m_nDesc = ( int) param.pop();
		break;
	case A_CLASS: // DEF_THIEF_DIOB_081002
		{
			LPCTSTR pClass = param.pop();
			LPCTSTR pKind = param.pop();
			m_nBigClass = FindKey( pClass);
			if (strcmp(pKind, "etc") == 0)
				m_nSmallClass = ISC_ETC;
			else
				m_nSmallClass = FindKey( pKind);
		}
		break;

	case A_ACTION:
		{
			m_stParamWear.m_nClass = ( int) param.pop();
			m_stParamWear.m_nIndex = ( int) param.pop();
		}
		break;
//  아이템 인덱싱
	case A_INDEX:
		{
			int index = ( int) param.pop();
			m_dwKey = MakeKey( KMacro::CMacroBase::MT_ITEM, index);
		}
		break;

	case A_STR:
		m_byStr = ( int) param.pop();
		break;

	case A_HTH:
		m_byHth = ( int) param.pop();
		break;

	case A_INT:
		m_byInt = ( int) param.pop();
		break;

	case A_WIS:
		m_byWis = ( int) param.pop();
		break;

	case A_DEX:
		m_byDex = ( int) param.pop();
		break;

	case A_HP:
		m_nHp = ( int) param.pop();
		break;

	case A_MP:
		m_nMp = ( int) param.pop();
		break;

	case A_COOLTIME:
	case A_COOLTIME2:
		m_nCoolTime = ( int) param.pop();
		break;
	case A_CHANGEPREFIX:
		{
			LPCTSTR pLimitWear = param.pop();
			m_nChangeprefixPre[0] = (int) param.pop();
			m_nChangeprefixName[0] = (int) param.pop();
			m_nChangeprefixPre[1] = (int) param.pop();
			m_nChangeprefixName[1] = (int) param.pop();

			// sdw_debug
			//m_nChamDestroy = (int) param.pop();

			m_byLimitWear = FindKey( pLimitWear);	
		}
		break;

    // 커쿤(cocoon) : 누에고치등의 뜻으로 개발자가 신수와 관련된 알의 의미로 쓴 듯하다.
    // 0 = 힘, 1 = 건강, 2 = 민첩, 3 = 지능, 4 = 지혜 순
    // 각 배열(m_nCocoonAbility)의 값은 툴팁의 스탯을 계산하기 위해 사용한다!!!
	case A_COCOON: // DEF_THIEF_DIOB_081002 // 도적 신수
		{			
			for( int i=0; i<5; i++)
			{
				LPCTSTR rank = param.pop();
				if( !strcmp(rank,"A"))
					m_nCocoonAbility[i] = 2;
				if( !strcmp(rank,"B"))
					m_nCocoonAbility[i] = 3;
				if( !strcmp(rank,"C"))
					m_nCocoonAbility[i] = 4;
				if( !strcmp(rank,"D"))
					m_nCocoonAbility[i] = 5;
				if( !strcmp(rank,"E"))
					m_nCocoonAbility[i] = 6;
				if( !strcmp(rank,"F"))
					m_nCocoonAbility[i] = 0;
			}
		}
		break;
	case A_ASPEED:
		{
			m_fWeaponDelay = (float)((int) param.pop())/1000.0f;
		}
		break;
	case A_PROTECT:
		{
			m_byProtect = 1;
		}
		break;
	case A_REVIVAL:
		{
			m_byRevivalPer = (BYTE)(int) param.pop();
		}
		break;
	case A_MAXPROTECT:
		{
            m_byMaxprotect = (BYTE)(int) param.pop();
		}
		break;
	case A_CODE:
		{
			m_byCode[0] = (BYTE)(int) param.pop();
			m_byCode[1] = (BYTE)(int) param.pop();
			m_byCode[2] = (BYTE)(int) param.pop();
			m_byCode[3] = (BYTE)(int) param.pop();
			
		}
		break;
	case A_COUNTRY:
		{
			for( int i=0; i<3; i++)			
				m_byCountry |= (BYTE)(int) param.pop();
		}
		break;
    case A_PAY:     //#0004 1-4 유료아이템 유무 속성(Attribute)을 아이템 클래스에 추가 
        {
            m_bPay = (BYTE)(int) param.pop();
        }
        break;
	default:
		return CMacroBase::Set( attribute, param);
	}

	return TRUE;
}

void KMacro::CItem::BeginBatch( CGameUser* pUser) 
{ 
	m_bBatch = TRUE; 
	m_pDestCreature = pUser;

	if( pUser)
		pUser->ClearParts();
}
void KMacro::CItem::EndBatch() 
{ 
	m_bBatch = FALSE; 

	if( m_pDestCreature) 
	{
		m_pDestCreature->OnChangedPart(); 
		m_pDestCreature->OnChangedWeapon();
	}

	m_pDestCreature = NULL;
}


/**
 *  아이템을 착용한다.
 * \param pUser 착용할 유저
 * \param bForce ?
 */
void KMacro::CItem::WearItem( CGameUser* pUser, BOOL bForce)
{
	m_pDestCreature = pUser;
	m_bForce = bForce;
	//if( m_pDestCreature == NULL)
	//	m_pDestCreature = CGame_Character::m_Master;

	switch( m_nSmallClass)
	{
	case ISC_BOOTS:
		Wear( 0, m_stParamWear.m_nClass, m_stParamWear.m_nIndex);
		break;

	case ISC_GAUNTLET:
		Wear( 1, m_stParamWear.m_nClass, m_stParamWear.m_nIndex);
		break;

	case ISC_LOWERARMOR:
		Wear( 2, m_stParamWear.m_nClass, m_stParamWear.m_nIndex);
		break;

	case ISC_UPPERARMOR:
		Wear( 3, m_stParamWear.m_nClass, m_stParamWear.m_nIndex);
		break;

//	case ISC_FACE:
//		Wear( 4, m_stParamWear.m_nClass, m_stParamWear.m_nIndex);
//		break;

	case ISC_MASK:
	case ISC_HELMET:
		Wear( 5, m_stParamWear.m_nClass, m_stParamWear.m_nIndex);
		break;

	case ISC_SWORD:
	case ISC_BOW:
	case ISC_WAND:
	case ISC_SWORD2HAND:
		SetWeapon( m_stParamWear.m_nClass, m_stParamWear.m_nIndex);
		break;

	case ISC_SHIELD:
		SetShield( m_stParamWear.m_nClass, m_stParamWear.m_nIndex);
		break;

	case ISC_STANDARD:
		SetFlag( m_stParamWear.m_nClass, m_stParamWear.m_nIndex);
		break;
	}
}

CGameUser* KMacro::CItem::m_pDestCreature = NULL;
BOOL KMacro::CItem::m_bBatch = FALSE;
BOOL KMacro::CItem::m_bForce = TRUE;

void KMacro::CItem::Wear( int nPartIndex, int nClass, int nIndex)
{
	if( m_pDestCreature) {
		if( !m_bForce) {
			m_pDestCreature->m_ClothesGubun[ nPartIndex] = 0;

			if( nPartIndex == 4)
				m_pDestCreature->m_ClothesItem[ 4] = m_pDestCreature->m_byFace;
			else if( nPartIndex == 5)
				m_pDestCreature->m_ClothesItem[ 5] = m_pDestCreature->m_byHair;
			else
				m_pDestCreature->m_ClothesItem[ nPartIndex] = 1;

		} else {
			m_pDestCreature->m_ClothesGubun[ nPartIndex] = nClass;
			m_pDestCreature->m_ClothesItem[ nPartIndex] = nIndex;
		}

		if( !m_bBatch)
			m_pDestCreature->OnChangedPart();
	}
}

void KMacro::CItem::SetWeapon( int nClass, int nIndex)
{
	if( m_pDestCreature) {
		
		if( !m_bForce) {
			m_pDestCreature->m_WeaponNo[ 0] = 0;
			m_pDestCreature->m_WeaponNo[ 1] = 0;
		} else {
			m_pDestCreature->m_WeaponNo[ 0] = nClass;
			m_pDestCreature->m_WeaponNo[ 1] = nIndex;
		}

		if( !m_bBatch)
			m_pDestCreature->OnChangedWeapon();
	}
}

void KMacro::CItem::SetShield( int nClass, int nIndex)
{
	if( m_pDestCreature) {
		
		if( !m_bForce) {
			m_pDestCreature->m_ShieldNo[ 0] = 0;
			m_pDestCreature->m_ShieldNo[ 1] = 0;
		} else {
			m_pDestCreature->m_ShieldNo[ 0] = nClass;
			m_pDestCreature->m_ShieldNo[ 1] = nIndex;
		}

		if( !m_bBatch)
			m_pDestCreature->OnChangedWeapon();
	}
}

/**
 * 깃발 착용 
 * 아이템 클래스(종류) 와 아이템 인덱스
 */
void KMacro::CItem::SetFlag( int nClass, int nIndex)
{
    // 대상이 있다면
	if (m_pDestCreature)
    {
		if (!m_bForce) 
        {
			m_pDestCreature->m_FlagNo[ 0] = 0;
			m_pDestCreature->m_FlagNo[ 1] = 0;
		} 
        else 
        {
			m_pDestCreature->m_FlagNo[ 0] = nClass;
			m_pDestCreature->m_FlagNo[ 1] = nIndex;
		}

		if( !m_bBatch)
			m_pDestCreature->OnChangedWeapon();
	}
}

LPCTSTR KMacro::CItem::GetItemName()
{
	return KMsg::Get( KMsg::T_ITEMNAME, m_nName);
}

/*
class CItemInfo 
{
public:
	int nIID;

	WORD wIndex;

	BYTE byPrefix;

	BYTE byInfo;

	int nNum;

	BYTE bySetGem;	// 각인

	BYTE byMaxEnd;	// 내구도 최대
	BYTE byCurEnd;	// 내구도 현재
	
	// 추가 능력치
	BYTE byXAttack;	// 공격력
	BYTE byXMagic;	// 마법 공격력
	BYTE byXDefense;// 방어력
	BYTE byXHit;	// 명중점수
	BYTE byXDodge;	// 공격속도

	void Clear() { ZeroMemory( this, sizeof( this));}
	BOOL IsWearItem();
	BOOL IsWearable();
};
*/

int g_nGemAttr[20][2] = {
	{ 2, 3},
	{ 4, 5},
	{ 6, 7},
	{ 8, 9},
	{ 10, 11},
	{ 12, 14},
	{ 15, 18},
	{ 19, 23},
	{ 24, 28},
	{ 29, 34},
	{ 35, 40},
	{ 41, 46},
	{ 47, 52},
	{ 53, 58},
	{ 59, 64},
	{ 65, 71},
	{ 72, 79},
	{ 80, 88},
	{ 89, 98},
	{ 99, 109},
};

/*
REDC	"#r"
#define S_COLOR_GREEN	"#g"
#define S_COLOR_BLUE	"#b"
#define S_COLOR_WHITE	"#w"
#define ORNAGEC	"#o"
#define YELLOWC	"#y"
*/
#define TIP_HELPER( title, original, addition, scolor)	\
	s << KMsg::Get( title) << " " << ( int) original;	\
	if( addition != 0)									\
		s << scolor << " (+" << ( int) addition << ")" << S_COLOR_WHITE;	\
	s << ENDL;

#define TIP_HELPER_SIMPLE( title, original)		\
	s << KMsg::Get( title) << " " << ( int) original;

#define TIP_HELPER_SIMFLE_IF( title, value)						\
	if( value != 0)												\
	s << KMsg::Get( title) << " " << ( int) value << ENDL;

#define TIP_HELPER_SIMFLE_COLOR( title, value, scolor)			\
	if( value != 0)												\
	s << scolor << KMsg::Get( title) << " " << ( int) value << ENDL;

#define TIP_HELPER_MINMAX( title, min, max, addition, scolor)			\
	s << KMsg::Get( title) << " " << ( int) min << " ~ " << ( int) max;	\
	if( addition != 0)													\
		s << scolor << " (+" << ( int) addition << ")" << S_COLOR_WHITE;	\
	s << ENDL;

void KMacro::CItem::MakeShieldTip( std::strstream& s, CItemInfo& rInfo, char *scolor)
{
	/*
	;방패
	(level 1) 등급
	(endurance 100) 내구도 현재/맥스
	(dodge 0) 회피점수 +
	*/
	TIP_HELPER( 78, m_byDodge, rInfo.byXDodge, scolor);
	TIP_HELPER( 79, m_byDefense, rInfo.byXDefense, scolor);
	if( rInfo.byXDefense > 0) { TIP_HELPER_SIMFLE_COLOR( 79, rInfo.byXDefense, scolor); }
	if( m_byAbsorb > 0) { TIP_HELPER_SIMPLE( 80, m_byAbsorb); s << ENDL;}
}

void KMacro::CItem::MakeDefenceTip( std::strstream& s, CItemInfo& rInfo, char *scolor)
{
	/*
	;방어구
	(level 1) 등급
	(endurance 100) 내구도 현재/맥스
	(dodge 0) 회피점수 +
	(defense 0) 방어력 +
	(absorb 0) 흡수력
	(resistfire 0) 화염저항 (resistice 0) 빙결저항
	(resistlitning 0) 뇌격저항 (resistcurse 0) 저주저항
	(resistpalsy 0) 무속성저항
	접두사
	각인
	*/
	if( m_byStr > 0) {	TIP_HELPER_SIMFLE_IF( 33, m_byStr); }	// 힘	
	if( m_byHth > 0) {	TIP_HELPER_SIMFLE_IF( 34, m_byHth);	} 	// 건강	
	if( m_byInt > 0) {	TIP_HELPER_SIMFLE_IF( 35, m_byInt);	}	// 지능	
	if( m_byWis > 0) {	TIP_HELPER_SIMFLE_IF( 36, m_byWis);	}	// 지혜
	if( m_byDex > 0) {	TIP_HELPER_SIMFLE_IF( 37, m_byDex);	}	// 민첩
	if( m_nHp > 0)	 {	TIP_HELPER_SIMFLE_IF( 47, m_nHp);	}	// 체력	
	if( m_nMp > 0)	 {	TIP_HELPER_SIMFLE_IF( 48, m_nMp);	}	// 기력	

	TIP_HELPER( 78, m_byDodge, rInfo.byXDodge, scolor);
	TIP_HELPER( 79, m_byDefense, rInfo.byXDefense, scolor);
	TIP_HELPER_SIMPLE( 80, m_byAbsorb); s << ENDL;
	
	TIP_HELPER_SIMPLE( 81, m_byResistFire); s << " ";
	TIP_HELPER_SIMPLE( 82, m_byResistIce); s << ENDL;
	TIP_HELPER_SIMPLE( 83, m_byResistLitning); s << " ";
	TIP_HELPER_SIMPLE( 84, m_byResistCurse); s << ENDL;
	TIP_HELPER_SIMPLE( 85, m_byResistPalsy); s << ENDL;

}

void KMacro::CItem::MakeWeaponTip( std::strstream& s, CItemInfo& rInfo, char *scolor)
{
	/*
	;무기
	(level 1) 등급
	(endurance 100) 내구도 현재/맥스
	(attack 0 0) 공격력 최소 ~ 최대 +
	(magic 0 0) 마법공격력 최소 ~ 최대 + 
	공격속도 칼 0.7 / 활 0.8 / 지팡이 0.9 (range 0) 사정거리
	(hit 0) 명중점수 +
	*/

	int x = (2 * rInfo.byXAttack * rInfo.byXAttack + 7 * rInfo.byXAttack) / 9;
	int y = (2 * rInfo.byXMagic * rInfo.byXMagic + 7 * rInfo.byXMagic) / 9;

	if( m_nAttackMax != 0) {
		TIP_HELPER_MINMAX( 86, m_nAttackMin, m_nAttackMax, x, scolor);
	}
	if( m_nMagicAttackMax != 0) {
		TIP_HELPER_MINMAX( 87, m_nMagicAttackMin, m_nMagicAttackMax, y, scolor);	
	}

	if( m_byStr > 0) {	TIP_HELPER_SIMFLE_IF( 33, m_byStr); }	// 힘	
	if( m_byHth > 0) {	TIP_HELPER_SIMFLE_IF( 34, m_byHth);	} 	// 건강	
	if( m_byInt > 0) {	TIP_HELPER_SIMFLE_IF( 35, m_byInt);	}	// 지능	
	if( m_byWis > 0) {	TIP_HELPER_SIMFLE_IF( 36, m_byWis);	}	// 지혜
	if( m_byDex > 0) {	TIP_HELPER_SIMFLE_IF( 37, m_byDex);	}	// 민첩
	if( m_nHp > 0)	 {	TIP_HELPER_SIMFLE_IF( 47, m_nHp);	}	// 체력	
	if( m_nMp > 0)	 {	TIP_HELPER_SIMFLE_IF( 48, m_nMp);	}	// 기력	

	TIP_HELPER_SIMPLE( 88, m_wRange); s << ENDL;

	TIP_HELPER( 89, m_byHit, rInfo.byXHit, scolor);
}

void KMacro::CItem::MakeOrnamentTip( std::strstream& s, CItemInfo& rInfo, char *scolor)
{
	int x = (2 * rInfo.byXAttack * rInfo.byXAttack + 7 * rInfo.byXAttack) / 9;
	int y = (2 * rInfo.byXMagic * rInfo.byXMagic + 7 * rInfo.byXMagic) / 9;

	if( m_nAttackMax != 0) {
		TIP_HELPER_MINMAX( 86, m_nAttackMin, m_nAttackMax, x, scolor);
	}
	if( m_nMagicAttackMax != 0) {
		TIP_HELPER_MINMAX( 87, m_nMagicAttackMin, m_nMagicAttackMax, y, scolor);	
	}

	if( m_byStr > 0) {	TIP_HELPER_SIMFLE_IF( 33, m_byStr); }	// 힘	
	if( m_byHth > 0) {	TIP_HELPER_SIMFLE_IF( 34, m_byHth);	} 	// 건강	
	if( m_byInt > 0) {	TIP_HELPER_SIMFLE_IF( 35, m_byInt);	}	// 지능	
	if( m_byWis > 0) {	TIP_HELPER_SIMFLE_IF( 36, m_byWis);	}	// 지혜
	if( m_byDex > 0) {	TIP_HELPER_SIMFLE_IF( 37, m_byDex);	}	// 민첩
	if( m_nHp > 0)	 {	TIP_HELPER_SIMFLE_IF( 47, m_nHp);	}	// 체력	
	if( m_nMp > 0)	 {	TIP_HELPER_SIMFLE_IF( 48, m_nMp);	}	// 기력	
}

int KMacro::CItem::GetPrefixedLevel(int nIID)
{
	CItemInfo *pItemInfo = KMainCharInfo::FindItemFromIID(nIID);
	CPrefix *pPrefix = (CPrefix *)KMacro::FindMacro(MT_PREFIX,pItemInfo->byPrefix);
	if (pPrefix)
		return m_nLevel + pPrefix->m_byLevel;
	
	return m_nLevel;
}

/**
 *  쿨 타임을 가진 아이템을 사용하였을 경우 쿨타임(전체 쿨타임 시간)을 입력한다!
 *  기존 m_nCoolTime 이것과 차이는 뭘까?
 * \param nCoolTime 사용 시간
 */
void KMacro::CItem::SetCoolTime( int nCoolTime)
{
	this->m_nUseCoolTime = nCoolTime;
}


/**
 *  쿨타임 시간을 시작 시킨다.
 */
void KMacro::CItem::BeginDelayTimer()
{
	float delay2 = this->m_nUseCoolTime / 1000.f;
	if( delay2 == 0.0f)
		return;

	m_fDelayTimer = g_fCurrentTime;
}


/**
 *  총 딜레이 시간과 현재 시간을 계산 사용 가능 여부를 체크
 * \return 아이템 사용 불가능 상태면 TRUE 가능 상태이면 FALSE
 */
BOOL KMacro::CItem::WantShowTimer()
{
	float delay2 = this->m_nUseCoolTime / 1000.f;

    // 0일경우 FALSE
	if( delay2 == 0.0f)
		return FALSE;

    // 현재 쿨타임 상태가 전체 보다 작다면 TRUE 아니면 FALSE
	return ( g_fCurrentTime - m_fDelayTimer ) < delay2;
}

/**
 *  현재 쿨타임을 퍼센티지로 나누어 리턴한다.
 *  즉 현재 시간이 전체 쿨타임 100 중 50 이라면 0.5가 리턴된다.
 * \return 전체 쿨타임 대 현재 시간 비율
 */
float KMacro::CItem::GetDelayAmount()
{
	float delay2 = this->m_nUseCoolTime / 1000.f;
	return ( g_fCurrentTime - m_fDelayTimer ) / delay2;	
}

void KMacro::CItem::MakeTip( std::string& rStr, int nIID, int nCount, DWORD dwFlag, int nSelMax, int nSelPrice)
{
	CItemInfo* pItemInfo = KMainCharInfo::FindItemFromIID( nIID);

 	if (NULL == pItemInfo)
 		pItemInfo = KMainCharInfo::FindTmpItemFromIID( nIID);

	CItemInfo rInfo;

	if (pItemInfo)
		rInfo = *pItemInfo;

	std::strstream s;

	BOOL bEnchanted = (rInfo.byXAttack || rInfo.byXDefense || rInfo.byXDodge || rInfo.byXHit || rInfo.byXMagic);
	CPrefix* pPrefix = (CPrefix*) KMacro::FindMacro(MT_PREFIX,rInfo.byPrefix);
	char* scolor;

    //----------------------------------------------------------------------------------------------------------
    // 귀속 출력
    //----------------------------------------------------------------------------------------------------------

#ifdef DEF_ITEMMIXING_CHANGECODE_2006_SEA_04_13
	if( pItemInfo && pItemInfo->wInfo & ITEM_OWN)
	{
		s << S_COLOR_PURPLE;
		s << "(" << KMsg::Get( 1056) << ")" << " ";
	}
#else
	if( pItemInfo && pItemInfo->byInfo & ITEM_OWN)
	{
		s << S_COLOR_PURPLE;
		s << "(" << KMsg::Get( 1056) << ")" << " ";
	}
#endif 


    //----------------------------------------------------------------------------------------------------------
    // 인첸트가된 아이템과 안된 아이템 그리고 접두사가 있는 아이템과 없는 아이템 색깔 지정
    //----------------------------------------------------------------------------------------------------------

	if (bEnchanted)
	{
		if (pPrefix)
			scolor = S_COLOR_BLUE;
		else
			scolor = S_COLOR_YELLOW;
	}
	else
	{
		if (pPrefix)
			scolor = S_COLOR_GREEN;
		else
			scolor = S_COLOR_WHITE;
	}


	s << scolor;


    //----------------------------------------------------------------------------------------------------------
    // 인챈트 정보 출력
    //----------------------------------------------------------------------------------------------------------

	if (bEnchanted)
	{
		KMacro::CItem *pItemDB = KMacro::FindItem(rInfo.wIndex);
		if (pItemDB->m_nBigClass == IC_WEAPON)
		{
			if (pItemDB->m_nSmallClass == ISC_SWORD || pItemDB->m_nSmallClass == ISC_BOW || pItemDB->m_nSmallClass == ISC_SWORD2HAND
				)
			{
				if (rInfo.byXAttack)
					s << "+" << (int)rInfo.byXAttack << " ";
				if (rInfo.byXHit || rInfo.byXMagic)
					s << KMsg::Get(302);
			}
			else if (pItemDB->m_nSmallClass == ISC_WAND)
			{
				if (rInfo.byXMagic)
					s << "+" << (int)rInfo.byXMagic << " ";
				if (rInfo.byXAttack || rInfo.byXHit)
					s << KMsg::Get(302);
			}
			else
			{
				s << "???? ";
			}
		}
		else if (pItemDB->m_nBigClass == IC_DEFENSE)
		{
			if (rInfo.byXDefense)
				s << "+" << (int)rInfo.byXDefense << " ";
			if (rInfo.byXDodge)
				s << KMsg::Get(302);
		}
		else
		{
			TRACE("invalid enchant item\n");
		}
	}

    //----------------------------------------------------------------------------------------------------------
    // prefix 출력 ( 아이템 앞에 붙는 명칭 ex) 파멸의~ )
    //----------------------------------------------------------------------------------------------------------

	if (pPrefix)
	{
		s << KMsg::Get( KMsg::T_PREFIX, rInfo.byPrefix) << " ";
	}

    //----------------------------------------------------------------------------------------------------------
    // 아이템 명 출력
    //----------------------------------------------------------------------------------------------------------

	s << KMsg::Get( KMsg::T_ITEMNAME, m_nName);

    //----------------------------------------------------------------------------------------------------------
    // 아이템 레벨 출력 ( 단 무기일 경우만 )
    //----------------------------------------------------------------------------------------------------------

	if (m_nBigClass == IC_WEAPON && rInfo.byWeaponLevel > 0)
		s << "[" << (int)rInfo.byWeaponLevel << "]";

    //----------------------------------------------------------------------------------------------------------
    // 착용 제한에 따른 출력
    //----------------------------------------------------------------------------------------------------------

	int nLimitLevel = m_byLimitLevel;

	if (nLimitLevel != 0)
	{        
		if (m_byLimit == 100)
		{
			if( nLimitLevel <= KMainCharInfo::m_byLevel) 
				s << S_COLOR_WHITE;
			else
				s << S_COLOR_RED;
		}
		else
		{            
			if( (nLimitLevel <= KMainCharInfo::m_byLevel) && (m_byLimit == KMainCharInfo::m_byJob))
				s << S_COLOR_WHITE;
			else
				s << S_COLOR_RED;
		}
		
		if( m_byLimit == PC_KNIGHT)
			s << ENDL << KMsg::Make( 376, KMsg::Get( 23), nLimitLevel).c_str();
		else if ( m_byLimit == PC_MAGE)
			s << ENDL << KMsg::Make( 376, KMsg::Get( 24), nLimitLevel).c_str();
		else if ( m_byLimit == PC_ARCHER)
			s << ENDL << KMsg::Make( 376, KMsg::Get( 25), nLimitLevel).c_str();
		else
			s << ENDL << KMsg::Make( 676, nLimitLevel).c_str();
	}


    //----------------------------------------------------------------------------------------------------------
    // 접두사 부적 출력
    //----------------------------------------------------------------------------------------------------------
	
	if( m_nSmallClass == ISC_CHARM && m_byLimitWear != 100)	
	{
		if( m_byLimitWear ==IC_ORNAMENT)
			s << ENDL << KMsg::Get( 379);
		else if( m_byLimitWear ==IC_WEAPON)
			s << ENDL << KMsg::Get( 378);
		else if( m_byLimitWear ==IC_DEFENSE)		
			s << ENDL << KMsg::Get( 377);

		CPrefix *pPrefixCharm = (CPrefix*) KMacro::FindMacro(MT_PREFIX,m_nChangeprefixName[0]);
		s << ENDL << KMsg::Get( KMsg::T_PREFIX, m_nChangeprefixName[0]);
		s << ENDL << KMsg::Make( 380, m_nChangeprefixPre[0]).c_str() << ENDL;

		s << S_COLOR_GREEN;

		TIP_HELPER_SIMFLE_IF( 33, pPrefixCharm->m_byStr);
		TIP_HELPER_SIMFLE_IF( 34, pPrefixCharm->m_byHth);
		TIP_HELPER_SIMFLE_IF( 35, pPrefixCharm->m_byInt);
		TIP_HELPER_SIMFLE_IF( 36, pPrefixCharm->m_byWis);
		TIP_HELPER_SIMFLE_IF( 37, pPrefixCharm->m_byDex);

		TIP_HELPER_SIMFLE_IF( 47, pPrefixCharm->m_nHp);
		TIP_HELPER_SIMFLE_IF( 48, pPrefixCharm->m_nMp);
		TIP_HELPER_SIMFLE_IF( 38, pPrefixCharm->m_byHit);		

		TIP_HELPER_SIMFLE_IF( 42, pPrefixCharm->m_nAttackMin);
		TIP_HELPER_SIMFLE_IF( 43, pPrefixCharm->m_nAttackMax);
		TIP_HELPER_SIMFLE_IF( 44, pPrefixCharm->m_nMagicAttackMin);
		TIP_HELPER_SIMFLE_IF( 45, pPrefixCharm->m_nMagicAttackMax);

		TIP_HELPER_SIMFLE_IF( 79, pPrefixCharm->m_byDefense);

		s << S_COLOR_WHITE;

		if( m_nChangeprefixName[1] != 0)
		{
			pPrefixCharm = (CPrefix*) KMacro::FindMacro(MT_PREFIX,m_nChangeprefixName[1]);
			s << ENDL << KMsg::Get( KMsg::T_PREFIX, m_nChangeprefixName[1]);
			s << ENDL << KMsg::Make( 380, m_nChangeprefixPre[1]-m_nChangeprefixPre[0]).c_str() << ENDL;

			s << S_COLOR_GREEN;

			TIP_HELPER_SIMFLE_IF( 33, pPrefixCharm->m_byStr);
			TIP_HELPER_SIMFLE_IF( 34, pPrefixCharm->m_byHth);
			TIP_HELPER_SIMFLE_IF( 35, pPrefixCharm->m_byInt);
			TIP_HELPER_SIMFLE_IF( 36, pPrefixCharm->m_byWis);
			TIP_HELPER_SIMFLE_IF( 37, pPrefixCharm->m_byDex);

			TIP_HELPER_SIMFLE_IF( 47, pPrefixCharm->m_nHp);
			TIP_HELPER_SIMFLE_IF( 48, pPrefixCharm->m_nMp);
			TIP_HELPER_SIMFLE_IF( 38, pPrefixCharm->m_byHit);

			TIP_HELPER_SIMFLE_IF( 42, pPrefixCharm->m_nAttackMin);
			TIP_HELPER_SIMFLE_IF( 43, pPrefixCharm->m_nAttackMax);
			TIP_HELPER_SIMFLE_IF( 44, pPrefixCharm->m_nMagicAttackMin);
			TIP_HELPER_SIMFLE_IF( 45, pPrefixCharm->m_nMagicAttackMax);

			TIP_HELPER_SIMFLE_IF( 79, pPrefixCharm->m_byDefense);
		}

		if( m_nChamDestroy != 0)
		{
			s << ENDL << KMsg::Get( KMsg::T_PREFIX, m_nChangeprefixName[1]);
			s << ENDL << KMsg::Make( 767, m_nChamDestroy - m_nChangeprefixPre[1]).c_str() << ENDL;
		}
	}

	s << S_COLOR_WHITE;

	int nAddLevel=0;

	if( pPrefix) 
    {
		nAddLevel = pPrefix->m_byLevel;

		m_nAttackMin += pPrefix->m_nAttackMin;
		m_nAttackMax += pPrefix->m_nAttackMax;

		m_nMagicAttackMin += pPrefix->m_nMagicAttackMin;
		m_nMagicAttackMax += pPrefix->m_nMagicAttackMax;
	}

    //----------------------------------------------------------------------------------------------------------
    // 자모전
    //----------------------------------------------------------------------------------------------------------

	if (m_nSmallClass == ISC_COIN)
	{
		if( nCount >= 1)
		{
			if ( rInfo.nNum > 0 && nSelMax == 0 )	
			{
				s << ENDL << KCommaSeting::Set( nCount) << "/";
				s << KCommaSeting::Set( rInfo.nNum) << " " << KMsg::Get( 111);
			}
			else
			{
				s << ENDL << KCommaSeting::Set( nCount) << "/";
				s << KCommaSeting::Set( nSelMax) << " " << KMsg::Get( 111);
			}
		}
		else if ( rInfo.nNum > 0 && nSelMax == 0 )
			s << ENDL << KCommaSeting::Set( rInfo.nNum) << " " << KMsg::Get( 111);
		else if ( nSelMax != 0)
			s << ENDL << KCommaSeting::Set( nSelMax) << " " << KMsg::Get( 111);

		goto next;
	}

    //----------------------------------------------------------------------------------------------------------
    // 퀘템 & 부적 & 수리..
    //----------------------------------------------------------------------------------------------------------

	else if ((m_nSmallClass == ISC_REFRESH   || 
              m_nSmallClass == ISC_ETC       || 
              m_nBigClass   == IC_QUEST      || 
              m_nSmallClass == ISC_CHARM     || 
              m_nSmallClass == ISC_REPAIR )  &&
              m_nSmallClass != ISC_FISH)
	{
		// 등급
		if( m_nLevel > 0)
		{
			if( nAddLevel != 0)
				s << ENDL << "[ " << KMsg::Get( 75) << " " << m_nLevel << S_COLOR_BLUE << " +" << nAddLevel << S_COLOR_WHITE << " ]";
			else
            {
                // 임무 문서 아이템일 경우 자신보다 레벨이 낮으면 붉게 표시
				s << ENDL << "[ " << KMsg::Get( 75) << " " << m_nLevel << " ]";
            }
		}

		if (nCount > 1)
		{
			if ( rInfo.nNum > 0 && nSelMax == 0 )
			{
				s << ENDL << KCommaSeting::Set( nCount) << "/";
				s << KCommaSeting::Set( rInfo.nNum) << " " << KMsg::Get( 112);
			}
			else
			{
				s << ENDL << KCommaSeting::Set( nCount) << "/";
				s << KCommaSeting::Set( nSelMax) << " " << KMsg::Get( 112);
			}
		}
		else if ( rInfo.nNum > 0 && nSelMax == 0 )		
			s << ENDL << KCommaSeting::Set( rInfo.nNum) << " " << KMsg::Get( 112);
		else if ( nSelMax != 0)
			s << ENDL << KCommaSeting::Set( nSelMax) << " " << KMsg::Get( 112);

		goto next;
	}

    //----------------------------------------------------------------------------------------------------------
    // 신수 관련
    //----------------------------------------------------------------------------------------------------------

	else if( m_nBigClass == IC_TRANSFORM)
	{
		goto next;
	}

    //----------------------------------------------------------------------------------------------------------
    // Special
    //----------------------------------------------------------------------------------------------------------


    //----------------------------------------------------------------------------------------------------------
    // 등급 연마제 내구도 표시
    //----------------------------------------------------------------------------------------------------------

    if( m_nBigClass != IC_QUEST
      )
	{
        // 퀘스트 아이템이 아닐경우
        // 등급과 연마제와 내구도를 표시한다. 몇몇 예외있음

		// 등급
		if( nAddLevel != 0)
		{
			s << ENDL << "[ " << KMsg::Get( 75) << " " << m_nLevel << S_COLOR_BLUE << " +" << nAddLevel << S_COLOR_WHITE << " ]" << ENDL;
		}			
		else
		{
			s << ENDL << "[ " << KMsg::Get( 75) << " " << m_nLevel << " ]" << ENDL;			
		}

        //----------------------------------------------------------------------------------------------------------
        // 무기와 방어구에는 연마제를 사용횟수 출력 (영문버전에는 연마제를 사용 안함)
        //----------------------------------------------------------------------------------------------------------
        if( !KGameSys::ChkCountryCode( KGameSys::ENG) && !KGameSys::ChkCountryCode( KGameSys::CHI))
		{
			if( (m_nBigClass == IC_WEAPON || m_nBigClass == IC_DEFENSE) && m_nLevel >= 40)
			{
                BYTE byProtectNum = m_byMaxprotect - rInfo.byProtectNum;
				if( m_nBigClass == IC_DEFENSE)
					byProtectNum = 30 - rInfo.byProtectNum;

				s << "[ " << KMsg::Get( 827);
				if( byProtectNum < 10)
					s << S_COLOR_RED;
				else
					s << S_COLOR_GREEN;
				
				s << KCommaSeting::Set( byProtectNum);
				s << S_COLOR_WHITE << " ]" << ENDL;
			}
		}

        //----------------------------------------------------------------------------------------------------------
		// 착용 아이템중 악세서리(노리개)종류는 내구도가 없다.
        //----------------------------------------------------------------------------------------------------------
		if( pItemInfo && m_nSmallClass != ISC_TRINKET && m_nSmallClass != ISC_RING && m_nSmallClass != ISC_NECKLACE)
		{
			// 내구도
			if( rInfo.byCurEnd == 0)
				s << "[ " << KMsg::Get( 77) << " ]" << ENDL;
			else
				s << KMsg::Get( 76) << " " << ( int) rInfo.byCurEnd << " / " << ( int) rInfo.byMaxEnd << ENDL;
		}

        //----------------------------------------------------------------------------------------------------------
        // 원래 장신구...ornament 종류는 내구도가 없으나...명예 아이템중 신선의 반지/호부는 내구도를 가진다...
        //----------------------------------------------------------------------------------------------------------
		if( (rInfo.wIndex == 1057) || (rInfo.wIndex == 1058))
		{
			// 내구도
			if( rInfo.byCurEnd == 0)
				s << "[ " << KMsg::Get( 77) << " ]" << ENDL;
			else
				s << KMsg::Get( 76) << " " << ( int) rInfo.byCurEnd << " / " << ( int) rInfo.byMaxEnd << ENDL;
		}
	}

    //----------------------------------------------------------------------------------------------------------
    // 각 아이템별 툴팁 고유 생성
    //----------------------------------------------------------------------------------------------------------

	if( m_nSmallClass == ISC_SHIELD)
		MakeShieldTip( s, rInfo, scolor);
	else if( m_nSmallClass == ISC_GAUNTLET || m_nSmallClass == ISC_LOWERARMOR || m_nSmallClass == ISC_UPPERARMOR || m_nSmallClass == ISC_HELMET || m_nSmallClass == ISC_BOOTS)
        MakeDefenceTip( s, rInfo, scolor);

	else if( m_nSmallClass == ISC_SWORD || m_nSmallClass == ISC_BOW || m_nSmallClass == ISC_WAND || m_nSmallClass == ISC_SWORD2HAND
		)
		MakeWeaponTip( s, rInfo, scolor);
	else if( m_nSmallClass == ISC_TRINKET || m_nSmallClass == ISC_RING || m_nSmallClass == ISC_NECKLACE)
		MakeOrnamentTip( s, rInfo, scolor);


    //----------------------------------------------------------------------------------------------------------
    // 접두사가 있는 아이템
    //----------------------------------------------------------------------------------------------------------

	if( pPrefix) 
    {
		m_nAttackMin -= pPrefix->m_nAttackMin;
		m_nAttackMax -= pPrefix->m_nAttackMax;

		m_nMagicAttackMin -= pPrefix->m_nMagicAttackMin;
		m_nMagicAttackMax -= pPrefix->m_nMagicAttackMax;

		s << scolor;

		TIP_HELPER_SIMFLE_IF( 33, pPrefix->m_byStr);
		TIP_HELPER_SIMFLE_IF( 34, pPrefix->m_byHth);
		TIP_HELPER_SIMFLE_IF( 35, pPrefix->m_byInt);
		TIP_HELPER_SIMFLE_IF( 36, pPrefix->m_byWis);
		TIP_HELPER_SIMFLE_IF( 37, pPrefix->m_byDex);

		TIP_HELPER_SIMFLE_IF( 47, pPrefix->m_nHp);
		TIP_HELPER_SIMFLE_IF( 48, pPrefix->m_nMp);
		TIP_HELPER_SIMFLE_IF( 38, pPrefix->m_byHit);

		TIP_HELPER_SIMFLE_IF( 42, pPrefix->m_nAttackMin);
		TIP_HELPER_SIMFLE_IF( 43, pPrefix->m_nAttackMax);
		TIP_HELPER_SIMFLE_IF( 44, pPrefix->m_nMagicAttackMin);
		TIP_HELPER_SIMFLE_IF( 45, pPrefix->m_nMagicAttackMax);

		TIP_HELPER_SIMFLE_IF( 79, pPrefix->m_byDefense);
	}

next:

    //----------------------------------------------------------------------------------------------------------
    // DESC 출력
    //----------------------------------------------------------------------------------------------------------

	if( m_nDesc != -1) 
    {
		const char* p = KMsg::Get( KMsg::T_ITEMDESC, m_nDesc);

		if( p )
			s << ENDL S_COLOR_WHITE << p;
	}


    //----------------------------------------------------------------------------------------------------------
    // 신수 렙을 40에서 70으로 상향 기존 표시방법과 다르게 수정
    //
    // 투극등의 신수는 아이템이다!!!(스킬이 아님, 바닥에 버려지는것만으로도 유추 가능)
    // 아이템의 툴팁은 아이템 자체에서 만들어 준다!
    // 현재는 40이하 표시로써 40이상은 불규칙하여 테이블을 사용하여 표시
    //----------------------------------------------------------------------------------------------------------

	if( m_nBigClass == IC_TRANSFORM)
	{
        // 경험치를 구하는 공식 적용(추가 경험치 같음)
		float fMaxEX =  (float)(7200 + ((rInfo.byMaxEnd*rInfo.byMaxEnd)*960)/2);
		char szEX[10];


		sprintf( szEX, "%.2f%%", (float)(rInfo.nNum * (100 / fMaxEX)));

        // 자신보다 아이템 등급이 높으면 붉게 표시 하게 설정
		if( rInfo.byMaxEnd <= KMainCharInfo::m_byLevel)
			s << S_COLOR_WHITE;
		else
			s << S_COLOR_RED;

        // 등급 표시
		s << ENDL << ENDL << KMsg::Get( 75) << " " << (int)rInfo.byMaxEnd; 

        // 나머지는 희게 표시 하도록 설정
		s << S_COLOR_WHITE;

        // 경험치 표시
		s << ENDL << KMsg::Get( 54) << " " << szEX << ENDL; 

		// 투극 등 신수관련 추가 스탯 설명
		if( m_nCocoonAbility[0] != 0)
		{
            // 힘 전사:2, 궁수:4, 법사:6 으로 나누는 공식(40이하에 적용)   
            // 40이상은 랜덤 공식으로 사용
			int nState = 1 + rInfo.byMaxEnd / m_nCocoonAbility[0];
			TIP_HELPER_SIMFLE_IF( 33, nState);
		}
		if( m_nCocoonAbility[1] != 0)
		{
            // 건강
			int nState = 1 + rInfo.byMaxEnd / m_nCocoonAbility[1];
			TIP_HELPER_SIMFLE_IF( 34, nState);
		}
		if( m_nCocoonAbility[2] != 0)
		{
            // 민첩
			int nState = 1 + rInfo.byMaxEnd / m_nCocoonAbility[2];
			TIP_HELPER_SIMFLE_IF( 37, nState);
		}
		if( m_nCocoonAbility[3] != 0)
		{
            // 지능
			int nState = 1 + rInfo.byMaxEnd / m_nCocoonAbility[3];
			TIP_HELPER_SIMFLE_IF( 35, nState);
		}
		if( m_nCocoonAbility[4] != 0)
		{
            // 지혜
			int nState = 1 + rInfo.byMaxEnd / m_nCocoonAbility[4];
			TIP_HELPER_SIMFLE_IF( 36, nState);
		}			
	}


    // 아이템이 무기류이고 무기레벨이 0 이상일 때 툴팁 생성 부분
	if( m_nBigClass == IC_WEAPON && rInfo.byWeaponLevel > 0)
	{
		s << S_COLOR_RED;
		s << "----------------------" << ENDL;
		s << KMsg::Make( 852, rInfo.byWeaponLevel).c_str() << ENDL;
		int n = KWeaponUpgradeSystem::GetActivityPer( rInfo.byWeaponLevel);
		s << KMsg::Make( 853, n).c_str() << ENDL;

		int attack = (2 * rInfo.byXAttack * rInfo.byXAttack + 7 * rInfo.byXAttack) / 9;
		int magic = (2 * rInfo.byXMagic * rInfo.byXMagic + 7 * rInfo.byXMagic) / 9;

		if( m_nAttackMax > 0)
		{
			int nAttackMin = m_nAttackMin + (m_nAttackMin * rInfo.byWeaponLevel/20) + (attack*3);
			int nAttackMax = m_nAttackMax + (m_nAttackMax * rInfo.byWeaponLevel/10) + (attack*3);

			s << KMsg::Make( 854, nAttackMin, nAttackMax).c_str() << ENDL;
		}
		else if( m_nMagicAttackMax > 0)
		{
			int nAttackMin = m_nMagicAttackMin + (m_nMagicAttackMin * rInfo.byWeaponLevel/20) + (magic*3);
			int nAttackMax = m_nMagicAttackMax + (m_nMagicAttackMax * rInfo.byWeaponLevel/10) + (magic*3);

			s << KMsg::Make( 854, nAttackMin, nAttackMax).c_str() << ENDL;
		}
	}

	if (rInfo.byWeaponLevel || rInfo.byCorrectionAddNum)
	{
		s << S_COLOR_RED;
		s << "----------------------" << ENDL;
		s << KMsg::Get( 855) << ENDL;
		int nGrade = KWeaponUpgradeSystem::GetGradeAddPer( rInfo.byWeaponLevel);
		int n = KWeaponUpgradeSystem::GetSuccessPer( rInfo.byWeaponLevel);
		int nTemp = n + (rInfo.byCorrectionAddNum * nGrade);
		if( nTemp > 100)
			nTemp = 100;
		s << KMsg::Make( 856, rInfo.byWeaponLevel, rInfo.byWeaponLevel+1, nTemp).c_str() << ENDL;
	}

	if( dwFlag & SHOWPRICE) {
		s << S_COLOR_WHITE;

		int nSell=m_nSell;
		int nEnchantedCount_A=0;
		int nEnchantedCount_B=0;

		KMacro::CItem *pItemDB = KMacro::FindItem(rInfo.wIndex);
		if( pItemDB)
		{
			if( pPrefix) 
				nSell += ( m_nSell * pPrefix->m_nSell)/100;
			if( bEnchanted)	
			{
				if (pItemDB->m_nSmallClass == ISC_SWORD || pItemDB->m_nSmallClass == ISC_BOW || pItemDB->m_nSmallClass == ISC_SWORD2HAND
					)
				{					
					nEnchantedCount_A = rInfo.byXAttack;
					nEnchantedCount_B = rInfo.byXHit;
					nSell += ( (nEnchantedCount_A*nEnchantedCount_A*nEnchantedCount_A) * 100);
					nSell += ( 2 * (nEnchantedCount_B*nEnchantedCount_B*nEnchantedCount_B) * 100);
					
					nEnchantedCount_A = rInfo.byXDefense;
					nEnchantedCount_B = rInfo.byXDodge;
					nSell += ( (nEnchantedCount_A*nEnchantedCount_A*nEnchantedCount_A) * 100);
					nSell += ( 2 * (nEnchantedCount_B*nEnchantedCount_B*nEnchantedCount_B) * 100);
				}
				else if (pItemDB->m_nSmallClass == ISC_WAND)
				{					
					nEnchantedCount_A = rInfo.byXAttack;
					nEnchantedCount_B = rInfo.byXHit;
					nSell += ( (nEnchantedCount_A*nEnchantedCount_A*nEnchantedCount_A) * 100);
					nSell += ( 2 * (nEnchantedCount_B*nEnchantedCount_B*nEnchantedCount_B) * 100);
					
					nEnchantedCount_A = rInfo.byXMagic;
					nEnchantedCount_B = rInfo.byXDodge;
					nSell += ( (nEnchantedCount_A*nEnchantedCount_A*nEnchantedCount_A) * 100);
					nSell += ( 2 * (nEnchantedCount_B*nEnchantedCount_B*nEnchantedCount_B) * 100);
				
					nEnchantedCount_A = rInfo.byXDefense;				
					nSell += ( 2 * (nEnchantedCount_B*nEnchantedCount_B*nEnchantedCount_B) * 100);
				}			
			}
		}
		if( m_nBuy > 0)
		{	
			int nBuyTemp = m_nBuy*KGameSys::m_byTaxRate/100;
			s << ENDL << KMsg::Get( 147) << " " << KCommaSeting::Set( nBuyTemp);
		}
		if( nSell > 0)
		{
			s << ENDL << KMsg::Get( 156) << " " << KCommaSeting::Set( nSell);
		}
	}

	if( nSelPrice > 0) {
		s << S_COLOR_WHITE;
		s << ENDL << KMsg::Get( 368) << " " << KCommaSeting::Set( nSelPrice);
	}
#ifdef DEF_ITEMMIXING_CHANGECODE_2006_SEA_04_13

	int nStone = 0;
	DWORD nInfo_num =0;	
		
	s << ENDL;
	if( rInfo.wInfo & ITEM_MIX_LEVEL1)
	{
		nInfo_num  = rInfo.wInfo & (~ITEM_MIX_LEVEL1);		
		nInfo_num = nInfo_num/ITEM_MIX_DARK;
		nInfo_num = nInfo_num*ITEM_MIX_DARK;

		s << "----------------------" << ENDL;
		s << S_COLOR_BLUE << KMsg::Get(1278);		
		switch(nInfo_num) {
		case ITEM_MIX_DARK:
			s<< KMsg::Get(1279)<< ENDL ;
			s << KMsg::Get(1292);
			break;
		case ITEM_MIX_SAINT:
			s<< KMsg::Get(1280)<< ENDL ;
			s << KMsg::Get(1293);
			break;
		case ITEM_MIX_FLAME:
			s<< KMsg::Get(1281)<< ENDL ;
			s << KMsg::Get(1294);
			break;
		case ITEM_MIX_ICE:
			s<< KMsg::Get(1282)<< ENDL ;
			s << KMsg::Get(1295);
			break;
		case ITEM_MIX_LIGHT:		//낙뢰석
			s<< KMsg::Get(1283)<< ENDL ;
			s << KMsg::Get(1296)<<ENDL;
			s << KMsg::Get(1297);
			break;
		case ITEM_MIX_POISON:
			s<< KMsg::Get(1284)<< ENDL ;
			s << KMsg::Get(1298);
			break;
		case ITEM_MIX_PARAL:
			s<< KMsg::Get(1285)<< ENDL ;
			s << KMsg::Get(1299);
			break;
		case ITEM_MIX_POWER:
			s<< KMsg::Get(1286)<< ENDL ;
			s << KMsg::Get(1300);
			break;
		case ITEM_MIX_TECH:
			s<< KMsg::Get(1287)<< ENDL ;
			s << KMsg::Get(1301);
			break;
		}
#	ifdef _DEBUG
		s<< ENDL << S_COLOR_RED<< KMsg::Get(1315) ;
#	endif
	}
	else if( rInfo.wInfo&ITEM_MIX_LEVEL2)
	{
		nInfo_num  = rInfo.wInfo & (~ITEM_MIX_LEVEL2);		
		nInfo_num = nInfo_num/ITEM_MIX_DARK;
		nInfo_num = nInfo_num*ITEM_MIX_DARK;

		s << "----------------------" << ENDL;
		s << S_COLOR_BLUE << KMsg::Get(1278);		
		switch(nInfo_num) {
		case ITEM_MIX_DARK:
			s<< KMsg::Get(1279)<< ENDL ;
			s << KMsg::Get(1302);
			break;
		case ITEM_MIX_SAINT:
			s<< KMsg::Get(1280)<< ENDL ;
			s << KMsg::Get(1303);
			break;
		case ITEM_MIX_FLAME:
			s<< KMsg::Get(1281)<< ENDL ;
			s << KMsg::Get(1304);
			break;
		case ITEM_MIX_ICE:
			s<< KMsg::Get(1282)<< ENDL ;
			s << KMsg::Get(1305);
			break;
		case ITEM_MIX_LIGHT:		//낙뢰석
			s<< KMsg::Get(1283)<< ENDL ;
			s << KMsg::Get(1306)<<ENDL;
			s << KMsg::Get(1307);
			break;
		case ITEM_MIX_POISON:
			s<< KMsg::Get(1284)<< ENDL ;
			s << KMsg::Get(1308);
			break;
		case ITEM_MIX_PARAL:
			s<< KMsg::Get(1285)<< ENDL ;
			s << KMsg::Get(1309);
			break;
		case ITEM_MIX_POWER:
			s<< KMsg::Get(1286)<< ENDL ;
			s << KMsg::Get(1310);
			break;
		case ITEM_MIX_TECH:
			s<< KMsg::Get(1287)<< ENDL ;
			s << KMsg::Get(1311);
			break;
		case ITEM_MIX_FANTA:
			s<< KMsg::Get(1288)<< ENDL ;
			s << KMsg::Get(1312);
			break;
		case ITEM_MIX_BLOOD:
			s<< KMsg::Get(1289)<< ENDL ;
			s << KMsg::Get(1313)<<ENDL;
			s << KMsg::Get(1314);
			break;
		}
#	ifdef _DEBUG
		s<< ENDL << S_COLOR_RED<< KMsg::Get(1316) ;
#	endif
	}
#endif





	s << std::ends;

	rStr = s.str();
}

BOOL KMacro::CItem::SafeEnchanted( int nIID, BYTE nEnchantType)
{
	CItemInfo* pItemInfo = KMainCharInfo::FindItemFromIID( nIID);
	if( NULL == pItemInfo)
		pItemInfo = KMainCharInfo::FindTmpItemFromIID( nIID);

	CItemInfo rInfo;

	if( pItemInfo)
		rInfo = *pItemInfo;
	else
		return FALSE;

	BOOL bEnchanted = (rInfo.byXAttack || rInfo.byXDefense || rInfo.byXDodge || rInfo.byXHit || rInfo.byXMagic);

	if( bEnchanted)
	{
		if( ( nEnchantType & CHARMING_XATTACK) || ( nEnchantType & CHARMING_XMAGIC))
		{
			if( rInfo.byXAttack >= 4 || rInfo.byXMagic >=4)
				return FALSE;
		}
		else if( ( nEnchantType & CHARMING_XHIT) || ( nEnchantType & CHARMING_XDEFENSE) || ( nEnchantType & CHARMING_XDODGE))
		{
			if( rInfo.byXHit >=1 || rInfo.byXDefense >=1 || rInfo.byXDodge >=1)
				return FALSE;
		}
	}

	return TRUE;
}

// CSystem
BOOL KMacro::CSystem::Set( int attribute, lisp::var param)
{
	switch( attribute)
	{
	case A_TEST:
		m_bTest = TRUE;
		break;

	case A_NAME:
		m_pName = KMsg::Get( (int)param.pop());
		break;

	case A_DESC:
		m_pDesc = KMsg::Get( (int)param.pop());
		break;
	case A_ACTION:
		{
			LPCTSTR pActionName = param.pop();

			m_nAction = FindKey( pActionName);

			switch( m_nAction)
			{
				case ACTION_HYPERVIEW_ONOFF:
					{
						m_szActionParam = ( LPCTSTR) param.pop();
					}
					break;
			}
		}
		break;

	case A_KEY:
		{
			int key = ( int) param.pop();
			m_dwKey = MakeKey( KMacro::CMacroBase::MT_SYSTEM, key);
		}
		break;
	default:
		return CMacroBase::Set( attribute, param);
	}

	return TRUE;
}

void KMacro::CSystem::GetToolTipString( std::string& rString) 
{
	if( m_pName)
	{
		rString = m_pName;
		if( m_pDesc)
			rString += m_pDesc;
	}
}

BOOL KMacro::CSystem::OnAction()
{
	switch( m_nAction)
	{
	case ACTION_HYPERVIEW_ONOFF:
		OnOffWindow( m_szActionParam.c_str());
		break;
	case ACTION_REST:
		CGame_Character::Send_Rest();
		break;

	case ACTION_TRADE:
		return KGameSys::SendAskTrade();

	case ACTION_PARTY:
		return KGameSys::SendAskParty();

	case ACTION_PICK:
		// KGameSys::AddInfoMessage( KMsg::Get( 109 ));
		CGame_Character::Send_Item(64);
		break;
	
	case ACTION_STALL:
		return KGameSys::SendOpenStall();
	case ACTION_GUILD:
		return KGameSys::SendOpenGuildWindow();
	case ACTION_TRANSFORM:
		return KGameSys::SendOpenTransformWindow();
	case ACTION_MASTERSYSTEM:
		return KGameSys::SendOpenMasterSystemWindow();
	case ACTION_SAVEPOSITIONSYSTEM:
		return KGameSys::SendOpenSavePositionWindow();
	case ACTION_FRIEND:
		return KGameSys::SendOpenSFriendWindow();
	case ACTION_WHISPER:
		return KGameSys::SetWhisper();
	case ACTION_HANGDONG0:		
	case ACTION_HANGDONG1:
	case ACTION_HANGDONG2:
	case ACTION_HANGDONG3:
	case ACTION_HANGDONG4:
	case ACTION_HANGDONG5:
	case ACTION_HANGDONG6:
	case ACTION_HANGDONG7:
	case ACTION_HANGDONG8:
	case ACTION_HANGDONG9:
	case ACTION_HANGDONG10:
	case ACTION_HANGDONG11:
	case ACTION_HANGDONG12:
	case ACTION_HANGDONG13:
	case ACTION_HANGDONG14:
	case ACTION_HANGDONG15:
	case ACTION_HANGDONG16:
	case ACTION_HANGDONG17:
	case ACTION_HANGDONG18:
	case ACTION_HANGDONG19:
		CGame_Character::Action_Animation(m_nAction -ACTION_HANGDONG0+1);
		break;
	}

	return TRUE;
}

void KMacro::CSystem::OnLButtonClk()
{
	if( m_bWantTarget)
		KGameSys::SetActionMacro( m_dwKey);
	else
		OnAction();
}

void KMacro::CSystem::OnOffWindow( LPCTSTR name)
{
	// 메인버튼에서 지도를 선택.
	POINT pt;
	pt.x = pt.y =-1;
	KHyperView* pView=NULL;


	if( stricmp( name, "map") == 0)
	{
		KGameSys::ShowMapSubMenu();
		return;
	}
	else if( stricmp( name, "mapchange") == 0) {
		// 'm'키로 Map창 종류 바꾸기
		pView = (KHyperView*) KWindowCollector::Find( "map2");
		if( pView)
		{
			pt = pView->m_ptWindow;										// 기존에 열려있는 창 위치를 가지고 있자.
			KWindowCollector::CloseReservation( "map2");
			pView = (KHyperView*) KWindowCollector::Load( "map");
			if( pView)
			{
				pView->OnSetType( 0x00000001 | 0x00000008);
				if( pt.x > -1 && pt.y > -1)
					pView->OnMove( pt);									// 기존에 열려있는 창 위치에 맞게 창을 연다.
				return;
			}
		}

		pView = (KHyperView*) KWindowCollector::Find( "map");
		if( pView)
		{		
			KWindowCollector::CloseReservation( "map");				
			return;
		}

		pView = (KHyperView*) KWindowCollector::Load( "map2");
		if( pView)		
			pView->OnSetType( 0x00000001 | 0x00000010);	

		return;
	}
	else if( stricmp( name, "mapsmall") == 0) {
		pView = (KHyperView*) KWindowCollector::Find( "map");
		if( pView)
		{
			pt = pView->m_ptWindow;
			KWindowCollector::CloseReservation( "map");

		}
		else if( KWindowCollector::Find( "map2"))
		{
			KWindowCollector::CloseReservation( "map2");
			return;
		}

		pView = (KHyperView*) KWindowCollector::Load( "map2");
		if( pView)	
		{
			pView->OnSetType( 0x00000001 | 0x00000010);
			if( pt.x > -1 && pt.y > -1)
				pView->OnMove( pt);
		}

		return;
	}
	else if( stricmp( name, "mapnomal") == 0) {
		pView = (KHyperView*) KWindowCollector::Find( "map2");
		if( pView)
		{
			pt = pView->m_ptWindow;
			KWindowCollector::CloseReservation( "map2");
		}
		else if( KWindowCollector::Find( "map"))
		{
			KWindowCollector::CloseReservation( "map");
			return;
		}

		pView = (KHyperView*) KWindowCollector::Load( "map");
		if( pView)
		{
			pView->OnSetType( 0x00000001 | 0x00000008);
			if( pt.x > -1 && pt.y > -1)
				pView->OnMove( pt);
		}			

		return;
	}
	else if( stricmp( name, "worldmap") == 0) {
		// 던전에서 전체지도는 볼 수 없다.
		if( KMiniMapSystem::m_bDungeon)
		{
			KGameSys::AddInfoMessage( KMsg::Get( 879), KGameSys::TEXTCOLOR_FAILED);
			return;
		}
		
		KGameSys::SetToolTip( "");
		if( KWindowCollector::Find( "map_world"))
		{
		//	KGameSys::ShowMapSubMenu( 0);
			KWindowCollector::CloseReservation( "map_world");
			return;
		}

		KWindowCollector::HideAll( FALSE, "map_world");
		KWindowCollector::Load( "map_world");
		return;			
	}

	if( KWindowCollector::Find( name))
		KWindowCollector::CloseReservation( name);
	else
	{
		KGameSys::SetToolTip( "");
		KWindowCollector::Load( name);
	}
}

void KMacro::FreeMacro()
{
	for( t_MacroMap::iterator it = m_MacroMap.begin(); it != m_MacroMap.end(); ++it)
		SAFE_DELETE( (*it).second);
}

KMacro::CMacroBase* KMacro::FindMacro( BYTE byClass, DWORD dwIndex) 
{ 
	return FindMacro( CMacroBase::MakeKey( byClass, dwIndex)); 
}

// CPrefix
BOOL KMacro::CPrefix::Set( int attribute, lisp::var param)
{
	switch( attribute)
	{
	case A_INDEX:
		{
			int index = ( int) param.pop();
			m_dwKey = MakeKey( KMacro::CMacroBase::MT_PREFIX, index);
		}
		break;

	case A_STR:
		m_byStr = ( int) param.pop();
		break;

	case A_HTH:
		m_byHth = ( int) param.pop();
		break;

	case A_INT:
		m_byInt = ( int) param.pop();
		break;

	case A_WIS:
		m_byWis = ( int) param.pop();
		break;

	case A_DEX:
		m_byDex = ( int) param.pop();
		break;

	case A_LEVEL:
		m_byLevel = ( int) param.pop();
		break;

	case A_ATTACK: 
		m_nAttackMin = ( int ) param.pop();
		m_nAttackMax = ( int ) param.pop();
		break;

	case A_MAGICATTACK:
		m_nMagicAttackMin = ( int) param.pop();
		m_nMagicAttackMax = ( int) param.pop();
		break;	
	case A_HP:
		m_nHp = ( int) param.pop();
		break;
	case A_MP:
		m_nMp = ( int) param.pop();
		break;	
	case A_DEFENSE:	
		m_byDefense = ( int) param.pop();
		break;
	case A_HIT:
		m_byHit = ( int) param.pop();
		break;
	case A_SELL:
		m_nSell = ( int) param.pop();
		break;
	}

	return TRUE;
}

KMacro::CItem* KMacro::FindItem( DWORD dwIndex) 
{
	return (CItem*) FindMacro( CMacroBase::MT_ITEM, dwIndex);
}

KMacro::CSystem* KMacro::FindSystem( DWORD dwIndex)
{
	return (CSystem*) FindMacro( CMacroBase::MT_SYSTEM, dwIndex);
}

KMacro::CSkill* KMacro::FindSkill( DWORD dwIndex)
{
	DWORD dwLimit = KMainCharInfo::m_byJob;
	
	if( dwIndex < 2 || dwIndex == 11 ||

	( dwIndex == 100 || dwIndex == 101 || dwIndex == 102))

		dwLimit = 0;

	return (CSkill*) FindMacro( CMacroBase::MT_SKILL, dwLimit << 16 | dwIndex);
}

KMacro::CSkill* KMacro::FindShinsuSkill( int nmetamoType, DWORD dwIndex)
{
	DWORD dwLimit = nmetamoType+100;
	return (CSkill*)KMacro::FindMacro( KMacro::CMacroBase::MT_SKILL, dwLimit << 16 | dwIndex);
}

KMacro::CSkill* KMacro::FindSkill( DWORD dwIndex, DWORD dwJob )
{
	if( dwIndex < 2 || dwIndex == 11 || 

		( dwIndex == 100 || dwIndex == 101 || dwIndex == 102))
		dwJob = 0;

	return (CSkill*) FindMacro( CMacroBase::MT_SKILL, dwJob << 16 | dwIndex);
}

KMacro::CSkill* KMacro::FindMonsterSkill( DWORD dwIndex)
{		
	return (CSkill*)KMacro::FindMacro( KMacro::CMacroBase::MT_SKILL, 108 << 16 | dwIndex);
}

KMacro::CSkillBuff* KMacro::FindSkillBuff( DWORD dwIndex)
{
	return (CSkillBuff*) FindMacro( CMacroBase::MT_SKILLBUFF, dwIndex);
}

// CSkill

#define EvaluateHelper( op)							\
	{												\
		float n = EvaluateParameter( param.pop());	\
		for( ; param.consp();)						\
			n op EvaluateParameter( param.pop());	\
		return n;									\
	}
int KMacro::CSkill::m_n_EVALREF_SKILLLEVEL = -1;
float KMacro::CSkill::EvaluateParameter( lisp::var param)
{
	if( param.null())
		return -1;
	if( param.consp()) {
		const char * szKey = param.pop();
		int op = FindKey(szKey);
		switch( op) {
			case OP_PLUS:				
				EvaluateHelper( +=);
				break;
			case OP_MINUS:
				EvaluateHelper( -=);
				break;
			case OP_MUL:
				EvaluateHelper( *=);
				break;
			case OP_DIV:
				EvaluateHelper( /=);
				break;
			default:
				ASSERT( 0);
		}
	} else {
		if (param.numberp())
			return param;
		ASSERT(param.stringp());
		int value = FindKey( param);
		{
			switch( value) {
				case INVALID_PROPERTY:
					BREAK();
					return param;
				case V_SKILL_LEVEL:
					return (float)m_n_EVALREF_SKILLLEVEL;
				case V_CHAR_LEVEL:
					return KMainCharInfo::m_byLevel;

                case V_CHAR_INT:
                    return KMainCharInfo::m_byInt;
                case V_CHAR_HTH:
                    return KMainCharInfo::m_byHth;
                case V_CHAR_WIS:
                    return KMainCharInfo::m_byWis;
                case V_CHAR_DEX:
                    return KMainCharInfo::m_byDex;
                case V_CHAR_STR:
                    return KMainCharInfo::m_byStr;

                case V_WEAPON_RANGE:
					{
						KMacro::CItem* pItem = KMainCharInfo::GetWearWeapon();
						if ( pItem )
                            return pItem->m_wRange;
						return 0;
					}
					break;
				case V_WEAPON_SPEED:
					{
						KMacro::CItem* pItem = KMainCharInfo::GetWearWeapon();
						if ( pItem )
                            return pItem->m_fWeaponDelay *1000.0f;
						return 0;
					}
				case V_LIGHTNING_MASTERY:
					if (KMainCharInfo::m_byJob == 1)
					{
						return (float)KMainCharInfo::LearnSkillLevel(12);
					}
					break;
				case V_ICE_MASTERY:
					if (KMainCharInfo::m_byJob == 1)
					{
						return (float)KMainCharInfo::LearnSkillLevel(13);
					}
					break;
				case V_FIRE_MASTERY:
					if (KMainCharInfo::m_byJob == 1)
					{
						return (float)KMainCharInfo::LearnSkillLevel(14);
					}
					break;
				case V_SHIELD_APPLICATION:
					if (KMainCharInfo::m_byJob == 0)
					{
						return (float)KMainCharInfo::LearnSkillLevel(6);
					}
					break;
				case V_EVADE:
					if (KMainCharInfo::m_byJob == 2)
					{
						return (float)KMainCharInfo::LearnSkillLevel(8);
					}
					break;
				default:
					ASSERT(0);
			}
		}
	}
	return 0;
}

KMacro::CSkill::~CSkill()
{
	for( int i = 0 ; i < MAXPARAM; ++i)      m_vParam[i].destroy();
	for( i = 0 ; i < MAXCOMPARE; ++i)        m_vCompare[i].destroy();
}

BOOL KMacro::CSkill::Set( int attr, lisp::var param)
{
	switch( attr)
	{
    case A_PROPERTY:
        // #0010
        // 스킬 속성 입력
        // 사용자, 세부사용자, 데미지유무, 사용방법, 스킬속성, 여분, 스킬사용자, 여분 순서
        m_nProperty += skill_property_insert(SKILL_CLASS_USER,           (int)param.pop());
        m_nProperty += skill_property_insert(SKILL_CLASS_DETAIL_USER,    (int)param.pop());
        m_nProperty += skill_property_insert(SKILL_CLASS_DAMAGE,         (int)param.pop());
        m_nProperty += skill_property_insert(SKILL_CLASS_USAGE,          (int)param.pop());
        m_nProperty += skill_property_insert(SKILL_CLASS_FEATURE,        (int)param.pop());
        m_nProperty += skill_property_insert(SKILL_CLASS_EMPTY1,         (int)param.pop());
        m_nProperty += skill_property_insert(SKILL_CLASS_TARGET,         (int)param.pop());
        m_nProperty += skill_property_insert(SKILL_CLASS_EMPTY2,         (int)param.pop());
        break;
	case A_KEY:
		m_szKey = ( LPCTSTR) param.pop();
		break;
	case A_MAXLEVEL:
		{			
			for( int i=0; !param.null(); i++)
				m_byLastLevel[i] = ( int) param.pop();			
		}
		break;
	case A_ABILITY:
		m_szAbility = (LPCSTR) param.pop();
		break;
	case A_PARAMETER:
		{
			int index = (int) param.pop();
			if( index > 0 && index <= MAXPARAM) {
				ASSERT( m_vParam[ index-1].null());
				m_vParam[ index-1] = param.pop().copy();
			}
		}
		break;
	case A_TYPE:
		{
			LPCTSTR pType = param.pop();
			LPCTSTR pUsage = param.pop();

			m_nType = FindKey( pType);
			m_nUsage = FindKey( pUsage);

			if( m_nUsage == SU_USE)
				m_bWantTarget = TRUE;
		}
		break;
	case A_LIMIT:
		{
			DWORD dwLimit = 0;
			LPCTSTR pLimit = ( LPCTSTR) param.pop();

			m_byJobLimit = FindKey( pLimit);
			dwLimit = m_byJobLimit ;
			dwLimit <<= 16;

			m_dwKey = MakeKey( KMacro::CMacroBase::MT_SKILL, (m_dwKey & 0x00FFFFFF) | dwLimit);
		}
		break;
	case A_LEVEL:
		{
			for( int i=0; !param.null(); i++)
				m_byLevelLimit[i] = ( BYTE) ( int) param.pop();		
		}
		break;
	case A_GRADE:
		{
			m_byGradeLimit = ( BYTE) ( int) param.pop();
			m_byBasicSkill = ( BYTE) ( int) param.pop();
		}
		break;
	case A_CONDITION:
		{
			m_byCondition[0] = ( BYTE) ( int) param.pop();
			m_byCondition[1] = ( BYTE) ( int) param.pop();
		}
		break;
	case A_ACTION:
		m_nSkillAction = (int) param.pop();
		m_dwKey = MakeKey( KMacro::CMacroBase::MT_SKILL, (m_dwKey & 0x00FFFFFF) | m_nSkillAction);
		break;
	case A_NAME:
		m_szName = (LPCTSTR) param.pop();
		m_szNameTin = ( LPCTSTR) param.pop();
		break;
	case A_DESC:
		m_szDesc = (LPCTSTR) param.pop();
		m_szDescTin = (LPCTSTR) param.pop();
		break;
	case A_COMPARE:
		{
			int index = (int) param.pop();
			if( index > 0 && index <= MAXCOMPARE) 
            {
				ASSERT( m_vCompare[ index-1].null());
				m_vCompare[ index-1] = param.pop().copy();

                if( index == 4)
				{
					float delay2 = EvaluateParameter( m_vCompare[3])/1000.f;
					if( delay2 == 0.0f)
						break;
					m_fDelayTimer = g_fCurrentTime - delay2;
				}
			}
		}
		break;
	case A_MOTION:
		{
			m_byMotion[0] = (BYTE) (int) param.pop();
			m_byMotion[1] = (BYTE) (int) param.pop();
			LPCTSTR pType = param.pop();
			m_byMotion[2] = FindKey( pType );
		}
		break;
	case A_EFFECT:
		m_szEffectName[0] = (LPCTSTR) param.pop();
		m_szEffectName[1] = (LPCTSTR) param.pop();
		m_szEffectName[2] = (LPCTSTR) param.pop();
		break;
	case A_SOUND:
		m_szSound[0] = (LPCTSTR) param.pop();
		m_szSound[1] = (LPCTSTR) param.pop();
		m_szSound[2] = (LPCTSTR) param.pop();
		break;
	case A_EXPLOSION:
		m_byExplosionNo[0] = (BYTE) (int) param.pop();
		m_byExplosionNo[1] = (BYTE) (int) param.pop();
		m_byExplosionNo[2] = (BYTE) (int) param.pop();
		break;
	case A_BMPNAME:		
		{
			for( int i=0; !param.null(); i++)
				m_szBMPName[i] = (LPCTSTR) param.pop();		
		}
		break;
	case A_COMBO:
		{
			for( int i=0; !param.null(); i++)	
				m_byCombo[i] = (BYTE) (int) param.pop();
		}
		break;
	case A_MAXPARAMVALUE:
		{
			int index = (int) param.pop();
			if( index > 0 && index <= MAXPARAM) {				
				m_maxParamValue[ index-1] = (int) param.pop();
			}		
		}
		break;
	case A_PILESKILL:
		{
			m_byPileSkill =  (BYTE) (int) param.pop();			
			m_nMaxPileCount = (int) param.pop();			
		}
		break;
	case A_DAMAGETYPE:
		{
			m_byDamageType = (BYTE) (int) param.pop();
		}
		break;		
	case A_TARGETKIND:
		{
			m_byTargetKind = (BYTE) (int) param.pop();
			m_byTargetKind += (BYTE) (int) param.pop();
		}
		break;
	default:
		CMacroBase::Set( attr, param);
	}

	return TRUE;
}

/*
******************************************************************

함    수    명 : OnLButtonClk

설          명 : 실질적 스킬 사용 함수, 슬롯에 의해 호출된다.

******************************************************************
*/
void KMacro::CSkill::OnLButtonClk()
{
    // 범위스킬 초기화!!!
	CGame_Character::Reset_RangeSkill();

    // 타켓이 요구되는 스킬이라면 퀵슬롯퀵창에 등록하고
	if( m_bWantTarget)
		KGameSys::SetActionMacro( m_dwKey);
    // 타켓이 요구되지 않는 스킬이라면 바로 사용?
	else
    {
		SendSkill();
    }
}

void KMacro::CSkill::GetAbilityString( std::string& rString)
{
	int nParamValue1 = (int)EvaluateParameter( m_vParam[0]);
	int nParamValue2 = (int)EvaluateParameter( m_vParam[1]);
	int nParamValue3 = (int)EvaluateParameter( m_vParam[2]);

	if(	nParamValue1 > m_maxParamValue[0] && m_maxParamValue[0] != 0)
		nParamValue1 = m_maxParamValue[0];

	if(	nParamValue2 > m_maxParamValue[1] && m_maxParamValue[1] != 0)
		nParamValue2 = m_maxParamValue[1];

	if(	nParamValue3 > m_maxParamValue[2] && m_maxParamValue[2] != 0)
		nParamValue3 = m_maxParamValue[2];


	rString = KMsg::Make( m_szAbility.c_str(), nParamValue1, nParamValue2, nParamValue3
		);
}

void KMacro::CSkill::GetToolTipString( std::string& rString, int level)
{
	rString = S_COLOR_BLUE;
	rString += GetName();
	
	if( (!KGameSys::IsAdultVersion() && !m_szDescTin.empty()) || 
		(KGameSys::ChkCountryCode( KGameSys::CHI) && !m_szDescTin.empty()) )
		rString += m_szDescTin;
	else
		rString += m_szDesc;

	rString += ENDL S_COLOR_GREEN;

	switch( m_nType) {
		case CSkill::ST_ACTIVE:
			rString += KMsg::Get( 204);
			break;
		case CSkill::ST_CHANT:
			rString += KMsg::Get( 205);
			break;
		case CSkill::ST_PASSIVE:
			rString += KMsg::Get( 206);
			break;
		default:
			ASSERT( 0);
	}

	//if( level != -1 && level <= m_byLastLevel) {
	int i;
	if( level != -1)
	{
		m_n_EVALREF_SKILLLEVEL = level;
		rString += ENDL;
		for( i=0; i<MAXSKILLLEVEL; i++)
		{
			if( m_byLastLevel[i] == 0)
			{
				if (level < m_byLastLevel[i-1])
					rString += KMsg::Make( 202, level);
				else
					rString += KMsg::Make( 286, level);
			}
		}
		if( !m_szAbility.empty() && level != 0) {
			std::string szAbility;
			//m_n_EVALREF_SKILLLEVEL = level;
			GetAbilityString( szAbility);
			rString += szAbility;
		}
#ifdef _DEBUG
		if ( !m_vCompare[0].null() )
			rString += KMsg::Make( ENDL S_COLOR_RED"[기력 %1!d!]", EvaluateParameter( m_vCompare[0]) );
		if ( !m_vCompare[1].null() )
			rString += KMsg::Make( ENDL S_COLOR_RED"[거리 %1!d!]", EvaluateParameter( m_vCompare[1]) );

		// 시간 
		float delay1 = EvaluateParameter( m_vCompare[2]) / 1000.0f;
		float delay2 = EvaluateParameter( m_vCompare[3])/1000.0f;
		float fTime = delay1 + delay2;
		if ( m_nType == CSkill::ST_ACTIVE && fTime )
		{
			char szStr[128];
			sprintf(szStr, "[시간 %.2f, %.1f]", delay1, delay2);
			rString += KMsg::Make( ENDL S_COLOR_RED"%1", szStr);

			int iDemage = (int)EvaluateParameter( m_vParam[0]);
			if (iDemage > 0)
			{
				rString += KMsg::Make( ENDL S_COLOR_RED"[초당 공격 %1!d! %2!d!]", (int)((KMainCharInfo::m_wMinmagic+iDemage)/fTime)
					, (int)((KMainCharInfo::m_wMaxmagic+iDemage)/fTime) );
			}
		}
#endif
	}
}

void KMacro::CSkill::GetToolTipString( std::string& rString) 
{
	int level = KMainCharInfo::LearnSkillLevel( m_nSkillAction);

	// 신수 기술이면 변신유무확인하고 사용가능한 기술이면 현재등급 조절

	if( CGame_Character::m_Master && (CGame_Character::m_Master->m_dwGState & CGS_ONTRANSFORM) && m_nSkillAction >= 64)
    {
		KMacro::CSkill* pSkill = KMacro::FindShinsuSkill( CGame_Character::m_Master->m_metamoType, m_nSkillAction);
		if( pSkill)
		{
			if( (pSkill->m_byJobLimit-100) == CGame_Character::m_Master->m_metamoType)
			{
				if( pSkill->m_byGradeLimit <= CGame_Character::m_Master->m_metamoLevel)
					level = 1;
			}
		}
	}

	GetToolTipString( rString, level);
}

LPCTSTR KMacro::CSkill::GetName() 
{ 
	if( (!KGameSys::IsAdultVersion() && !m_szNameTin.empty()) ||
		(KGameSys::ChkCountryCode( KGameSys::CHI) && !m_szNameTin.empty()) )
		return m_szNameTin.c_str();
	else
		return m_szName.c_str();
}

/*
******************************************************************

함    수    명 : SendSkill

설          명 : 자기자신에게 쓰는 스킬일 경우

******************************************************************
*/
BOOL KMacro::CSkill::SendSkill() // 스킬 슬롯 클릭
{
    // 시현시간이내라면
	if( WantShowTimer()) // 쿨타임 중이면 FALSE
		return FALSE;

    // 콤보를 초기화 시키고 캐릭터 자신에게 스킬을 보낸다.
	if( CGame_Character::Reset_ComboSkill( m_nSkillAction))
		return CGame_Character::Send_Skill( m_nSkillAction); //.시전
	else
		return FALSE;
}

void KMacro::CSkill::BeginDelayTimer()
{
	float delay2 = EvaluateParameter( m_vCompare[3])/1000.f;
	if( delay2 == 0.0f)
		return;

	m_fDelayTimer = g_fCurrentTime;
	m_nPileCount = 0;
}


/*
******************************************************************

함    수    명 : WantShowTimer

설          명 : 쿨타임인듯한데?

******************************************************************
*/
BOOL KMacro::CSkill::WantShowTimer() // 쿨타임 중이면 TRUE
{
	float delay2;
	if( m_bDelay_Combo)
		delay2 = m_fDelayTimer_Ex;
	else
		delay2 = EvaluateParameter( m_vCompare[3])/1000.f;

	if( delay2 == 0.0f)
		return FALSE;

	if( ( g_fCurrentTime - m_fDelayTimer ) < delay2)
		return TRUE;
	else 
	{
		m_bDelay_Combo = FALSE;
		return FALSE;
	}
}

float KMacro::CSkill::GetDelayAmount()
{
	float delay2;
	if( m_bDelay_Combo)
		delay2 = m_fDelayTimer_Ex;
	else
		delay2 = EvaluateParameter( m_vCompare[3])/1000.f;

	return ( g_fCurrentTime - m_fDelayTimer ) / delay2;
}

float KMacro::CSkill::GetDelayTime()
{
	return EvaluateParameter( m_vCompare[3])/1000.f;
}

void KMacro::CSkill::SetComboDelay( float fDelay)
{
	m_fDelayTimer_Ex = fDelay;
	m_bDelay_Combo = TRUE;
}

void KMacro::CSkill::SetIcon( BYTE byIndex)
{
	if( strcmp( m_szBMPName[ byIndex].c_str(), ""))
		m_szIcon = m_szBMPName[ byIndex];
}

BYTE KMacro::CSkill::GetPileSkillType()
{
	return m_byPileSkill;
}

float KMacro::CSkill::GetPileCount()
{
	float fRate = (float)(100.0f / m_nMaxPileCount);
	return (float)(((float)m_nPileCount * fRate)/100.0f);
}

void KMacro::CSkill::SetPileCount( int nCount)
{
	m_nPileCount = nCount;
	if( m_nMaxPileCount < m_nPileCount)
		m_nPileCount = m_nMaxPileCount;
}


// CSkillBuff
BOOL KMacro::CSkillBuff::Set( int attribute, lisp::var param)
{
	switch( attribute)
	{
		case A_KEY:
			{
				m_byIndex = ( int) param.pop();
				m_dwKey = MakeKey( KMacro::CMacroBase::MT_SKILLBUFF, m_byIndex);	
			} break;
		case A_NAME:
			{
				m_pName = KMsg::Get( (int)param.pop());
			} break;
		case A_BMPNAME:		
			{				
				for( int i=0; !param.null(); i++) 				
					m_szBMPName[i] = (LPCTSTR) param.pop();				
			} break;
		default:
			return CMacroBase::Set( attribute, param);
	}

	return TRUE;
}

void KMacro::CSkillBuff::GetToolTipString( std::string& rString) 
{
	if (m_pName) 
    {
		std::strstream s;

		s << m_pName << ENDL;

        //! 스킬 시간이 0 이상일 경우 툴팁에 시간을 출력 해준다.
		if( m_n64SkillTime > 0)
		{
			s << S_COLOR_ORANGE;

			switch( m_byTimeType)
			{
				case TYPE_TIME:
					{
						// [시,분,초]를 구해서 보여주자.
						int nTickCount = GetTickCount();
						if( nTickCount >= m_n64SkillTime)
							m_n64SkillTime = nTickCount;

						__int64 n64Sec = (m_n64SkillTime -nTickCount)/1000;
						if( n64Sec <= 0)	 n64Sec = 0;

						int nDay = (int)n64Sec / 86400;
						int nH = (int)(n64Sec % 86400) / 3600;
						int nM = (int)(n64Sec % 3600) / 60;
						int nS = (int)(n64Sec % 3600) % 60;

						if( nDay > 0)
							s << KMsg::Make( 748, nDay, nH, nM).c_str();
						else if( nH > 0)
							s << KMsg::Make( 749, nH, nM).c_str();
						else if( nH <= 0 && nM > 0)
							s << KMsg::Make( 750, nM).c_str();
						else
							s << KMsg::Make( 751, nS).c_str();
					} break;
				case TYPE_NUMBER:
					{
						s << KMsg::Make(937, m_n64SkillTime).c_str();
					} break;

			}
		}

		s << std::ends;

		rString = s.str();
	}
}


void KMacro::CSkillBuff::SetIcon( BYTE byIndex)
{
	if( strcmp( m_szBMPName[ byIndex].c_str(), ""))
		m_szIcon = m_szBMPName[ byIndex];
}

void KMacro::CSkillBuff::SetName(int nNameMsg )
{
	m_pName = KMsg::Get(nNameMsg);
}

void KMacro::CSkillBuff::SetSkillBuffTime( __int64 n64Time, BYTE byType, BOOL bFlag)
{
	m_byTimeType = byType;
	int nTickCount = GetTickCount();

	switch( byType)
	{		 
		case TYPE_TIME:
			{
				if( bFlag)
				{
					// nTime == -1은 남은 시간을 알 수 없을때...(계속 점멸)
					// nTime == -2는 남은 시간 알 수 없음(점멸 없음)					
					if( n64Time <= 0 )
						m_n64SkillTime = n64Time;
					else
						m_n64SkillTime =  nTickCount +n64Time;

					m_nOnOffTime = nTickCount;
					m_bMouseOn = FALSE;
				}
				else
					m_n64SkillTime = -2;
			} 
            break;

		case TYPE_NUMBER:
			{
				m_n64SkillTime = n64Time;
				m_nOnOffTime = nTickCount;
				m_bMouseOn = FALSE;
			} 
            break;
	}

	m_bDrawBuff = TRUE;
}

BOOL KMacro::CSkillBuff::ChkDrawSkillBuff()
{	
	int nTickCount = GetTickCount();

	switch( m_byTimeType)
	{
		case TYPE_TIME:
			{
				if( m_n64SkillTime >= 0)
				{
					// 기본으로 10초이상 남은 버프는 계속 그린다.
					if( m_n64SkillTime - nTickCount >= 10000)
					{
						return FALSE;
					}
					else
					{
						if( nTickCount >= m_n64SkillTime)
							m_n64SkillTime = nTickCount;
					}
				}
				else if( m_n64SkillTime == -2)
				{
					// -2이면 점멸하지 않는다.
					return FALSE;
				}	

				// 점멸기능 활성화된 상태이면 0.3초마다 점멸하게 한다.
				if( nTickCount - m_nOnOffTime >= 300)
				{
					m_bDrawBuff = !m_bDrawBuff;
					m_nOnOffTime = nTickCount;
					return TRUE;
				}
			} break;
		case TYPE_NUMBER:
			{
				if( m_n64SkillTime > 10)
				{
					return FALSE;
				}
				else
				{
					// 점멸기능 활성화된 상태이면 0.3초마다 점멸하게 한다.
					if( nTickCount - m_nOnOffTime >= 300)
					{
						m_bDrawBuff = !m_bDrawBuff;
						m_nOnOffTime = nTickCount;
						return TRUE;
					}
				}
			} break;


	}

	return FALSE;
}

BOOL KMacro::CSkillBuff::IsDrawSkillBuff()
{
	return m_bDrawBuff;
}

void KMacro::CSkillBuff::MouseLeave( BOOL bFlag)
{
	m_bMouseOn = bFlag;
}

BOOL KMacro::CSkillBuff::IsDrawToolTip()
{
	if( m_n64SkillTime == -1)
		return FALSE;

	return m_bMouseOn;
}

void KMacro::CSkillBuff::OnLButtonClk()
{
	KGameSys::SetActionMacro_Buffer( m_byIndex);
}

// CTipSystemBMP
BOOL KMacro::CTipSystemBMP::Set( int attribute, lisp::var param)
{
	switch( attribute)
	{
		case A_KEY:
			{
				int nKey = ( int) param.pop();
				m_dwKey = MakeKey( KMacro::CMacroBase::MT_TIPBMP, nKey);	
			} break;
		default:
			return CMacroBase::Set( attribute, param);
	}

	return TRUE;
}

void KMacro::CTipSystemBMP::SetIcon( LPCTSTR rString) //diob= 도우미창 아이콘
{
	if( m_dwRef > 0)
		UnRef();

	if( strcmp( rString, ""))	
	{
		m_szIcon = rString;	
		Ref();
	}
}

KMacro::MapInfo* KMacro::FindMapInfo( int x, int y)
{
	int mx, my;
	for( KMacro::t_MapInfoVec::iterator it = KMacro::m_MapInfoVec.begin(); it != KMacro::m_MapInfoVec.end(); ++it)
	{
		mx = (*it).org.x;
		my = (*it).org.y;

		if( ( *it).dwKey == MapInfo::MakeKey( x, y))
		{
			return &(*it);
		}
	}
	return NULL;
}

BOOL KMacro::CJobSystem::Set( int attribute, lisp::var param)
{
	switch( attribute) {
		case A_KEY:
			m_dwKey = (int) param.pop();
			break;

		case A_GRADE:
			{
				for(; param.consp();) {
					//LPCTSTR pGrade = param.pop();
					LPCTSTR pGrade = KMsg::Get( ( int) param.pop());
					//TRACE( "%s\n", pGrade);
					m_vGrades.push_back( pGrade);
				}
			}
			break;

		case A_NAME:
			// m_szName = (LPCTSTR) param.pop();
			m_szName = KMsg::Get( (int) param.pop());
			break;
		case A_DELAYTIME:
			m_fDelayTime = (float)  param.pop();
			break;
	}

	return TRUE;
}

LPCTSTR KMacro::CJobSystem::GetGrade( int nGrade) 
{
//	if( nGrade >= 0 && nGrade < (int) m_vGrades.size())
//	{
		BYTE bGrade;
		for ( int iNo=7; iNo>=0; iNo-- )
		{
			bGrade = 1<<iNo;
			if ( nGrade & bGrade)
				return m_vGrades[iNo].c_str();
		}
//	}
	return s_null;
}

DWORD KMacro::CJobSystem::GetSkillIndex( int nNumber)
{
	if( nNumber < 2 || nNumber == 11 
		)
		return nNumber;

	DWORD dwLimit = KMainCharInfo::m_byJob;
	return (  dwLimit << 16) | nNumber;
}

BOOL KMacro::CSkillTeacher::Set( int nAttr, lisp::var param)
{
	switch( nAttr) {
		case A_KEY:
			m_dwKey = (int) param.pop();
			break;

		case A_INDEX:
			{
				for(; param.consp();) {
					m_vSkills.push_back( ( int) param.pop());
				}
			}
			break;

		case A_LIMIT:
			{
				LPCTSTR pLimit = param.pop();
				m_byLimit = FindKey( pLimit);
			}
			break;
	}

	return TRUE;
}

// Task
BOOL KMacro::CTask::CFlag::Set( int nAttr, lisp::var param)
{
	switch( nAttr) {
		case A_KEY:
			m_nKey = param.pop();
			break;
		case A_DESC:
			m_szDesc = (LPCTSTR) param.pop();
			break;
		case A_PARAMETER:
			m_nX = ( int) param.pop();
			m_nY = ( int) param.pop();
			break;
	}

	return TRUE;
}

BOOL KMacro::CTask::Set( int nAttr, lisp::var param)
{
	switch( nAttr) {
		case A_KEY:
			m_dwKey = (int) param.pop();
			break;
		case A_NAME:
			m_szName = (LPCTSTR) param.pop();
			break;
		case A_DESC:
			m_szDesc = (LPCTSTR) param.pop();
			break;
		case A_FLAG:
			{
				CFlag flag;
				for( ; param.consp();){
					lisp::var it = param.pop();
					int nAttr = FindAttribute( it.pop());
					flag.Set( nAttr, it);
				}

				m_vFlag.push_back( flag);
			}
			break;
	}
	return TRUE;
}