#pragma once

#include "lisp.h"

#include "../common/common.h"
#include <strstream>

class CGameUser;
class CItemInfo;

#define CHARMING_XATTACK	0x1
#define CHARMING_XHIT		0x2
#define CHARMING_XMAGIC		0x4
#define CHARMING_XDEFENSE	0x8
#define CHARMING_XDODGE		0x10

#define EFFECTBONE_EFFECT	0
#define EFFECTBONE_SPINE1	1
#define EFFECTBONE_HEAD		2
#define	EFFECTBONE_EXTRA0	3
#define	EFFECTBONE_EXTRA1	4
#define	EFFECTBONE_EXTRA2	5
#define	EFFECTBONE_EXTRA3	6
#define	EFFECTBONE_EXTRA4	7
#define EFFECTBONE_COUNT	8

#define MAGIC_COUNT			32

#define	MAXSKILLLEVEL		10

#define MAX_IMAGEEX			5

#define COLOR_BLACK			'0'
#define COLOR_RED			'1'
#define COLOR_ORANGE		'2'
#define COLOR_YELLOW		'3'
#define COLOR_GREEN			'4'
#define COLOR_CYAN			'5'
#define COLOR_BLUE			'6'
#define COLOR_MAGENTA		'7'
#define COLOR_WHITE			'8'
#define COLOR_PURPLE		'9'

#define S_COLOR_BLACK		"#0"
#define S_COLOR_RED			"#1"
#define S_COLOR_ORANGE		"#2"
#define S_COLOR_YELLOW		"#3"
#define S_COLOR_GREEN		"#4"
#define S_COLOR_CYAN		"#5"
#define S_COLOR_BLUE		"#6"
#define S_COLOR_MAGENTA		"#7"
#define S_COLOR_WHITE		"#8"
#define S_COLOR_PURPLE		"#9"
#define ENDL				"#n"

#define MAX_PARTICLE_INFO 8

namespace KMacro
{

	BOOL	Load(LPCSTR szPath);

	BOOL	CreateItemDB( lisp::var param);
	BOOL	CreatePrefixDB( lisp::var param);
	BOOL	CreateStoreDB( lisp::var param);
	BOOL	CreateMacroDB( lisp::var param);
	BOOL	CreateServerListDB( lisp::var param);
	BOOL	CreateMonsterInfoDB( lisp::var param);
	BOOL	CreateMonsterBoneDB( lisp::var param);
	BOOL	CreateNpcInfoDB( lisp::var param);
	BOOL	CreateNpcBoneDB( lisp::var param);
	BOOL	CreateCharacterInfoDB( lisp::var param);
	BOOL	CreateCharacterBoneDB( lisp::var param);
	BOOL	CreateShinsuInfoDB( lisp::var param);
	BOOL	CreateShinsuBoneDB( lisp::var param);
	BOOL	CreateSkillDB( lisp::var param);
	BOOL	CreateSkillBuffDB( lisp::var param);
	BOOL	CreateMapDB( lisp::var param);
	BOOL	ProcessXLate( lisp::var param);
	BOOL	CreateCameraDB( lisp::var param);
	BOOL	CreateTipSystemDB( lisp::var param);
	BOOL	CreateRankProDB( lisp::var param);
	BOOL	CreateTipSystemBMPDB( lisp::var param);
	BOOL	CreateMiniMapSizeDB( lisp::var param);
	BOOL	CreateCastleDB( lisp::var param);
	BOOL	CreateShinsu_Ability( lisp::var param);




	void	FreeMacro();

	enum Command
	{
		PARTY_INVITE		= 0,
		SYSTEM_GRASS_ONOFF	= 1,
		SYSTEM_SOUND_ONOFF	= 2,
		END_COMMAND,
	};

	enum ATTRIBUTE
	{
		A_NULL,
		A_USEABLE,
		A_USE = A_USEABLE,
		A_KEY,
		A_IMAGE,
		A_IMAGEEX,
		A_DAMAGE,
		A_DESC,
		A_SUBDESC,
		A_ACTION,
		A_NAME,
		A_OBJECT,
		A_IP,
		A_PORT,
		A_PAGE,
		A_PART,
		A_BONE,
		A_SCALE,
		A_MOTION,
		A_SPEED,
		A_INDEX,
		A_CLASS,
		A_CONFIG,
		A_LEVEL,
		A_DODGE,
		A_DEFENSE,
		A_ABSORB,
		A_RESISTFIRE,
		A_RESISTICE,
		A_RESISTLITNING,
		A_RESISTCURSE,
		A_RESISTPALSY,
		A_ATTACK,
		A_MAGICATTACK,
		A_RANGE,
		A_HIT,
		A_LIMIT,
		A_LOOP,
		A_SPECIALTY,
		A_STR,
		A_HTH,
		A_INT,
		A_WIS,
		A_DEX,
		A_WEARABLE,
		A_PLURAL,
		A_BUY,
		A_SELL,
		A_GRADE,
		A_CONDITION,
		A_TYPE,
		A_ACTIVE,
		A_TARGET,
		A_DELAYTIME,
		A_EFFECT,
		A_COMPARE,
		A_PARAMETER,
		A_ABILITY,
		A_MAXLEVEL,
		A_SOUND,
		A_EXPLOSION,
		A_TOTAL,
		A_FLAG,
		A_FX,
		A_HP,
		A_MP,
		A_CHARMING,		
		A_COOLTIME,
		A_COOLTIME2,
		A_CHANGEPREFIX,
		A_BMPNAME,
		A_RANK,
		A_COCOON,
		A_COMBO,
		A_MAXPARAMVALUE,
		A_SERVERNUMBER,
		A_SIZE,
		A_HEIGHT,
		A_WIDTH,
		A_GATENAME,
		A_TEST,
		A_PARTICLE,
		A_PILESKILL,
		A_ASPEED,
		A_PROTECT,
		A_REVIVAL,
		A_MAPLEFT,
		A_MAPBOTTOM,
		A_CORRECTION,
		A_MAXPROTECT,
		A_ATTHEIGHT,
		A_MAPNAME,
		A_CODE,
		A_COUNTRY,
		A_DAMAGE_DIRECTION,
		A_DAMAGETYPE,
		A_TARGETKIND,
		A_ATTACK_DIRECTION,
		A_HONOR,
		A_SKILL,        
		A_PAY,
		A_PROPERTY,
		A_FILENAME,
	};

	ATTRIBUTE FindAttribute(const char *pString);

	template< typename t>
	class CBaseDB
	{
	public:
		DWORD m_dwKey;
		static BOOL LoadConfig( lisp::var param) {
			t data;
			BOOL bOK = data.Load( param);
			if( bOK) 
			{
				t_map::iterator it = s_map.find(data.m_dwKey);
				if( it != s_map.end())
				{
					TRACE("Error CBaseDB LoadConfig -> Key Duplication\n");
					s_map.erase(it);
				}
				s_map.insert( t_map::value_type( data.m_dwKey, data));
			}
			return bOK;
		}

		static t* Find( DWORD index) {
			t_map::iterator it = s_map.find( index);
			if( it != s_map.end())
				return &((*it).second);

			return NULL;
		}

		virtual BOOL Set( int attribute, lisp::var param){ return TRUE;}
		virtual BOOL Load( lisp::var param) {
			for ( ; param.consp() ; ) {
				lisp::var list = param.pop();
				LPCSTR attribute = list.pop();
				if( attribute == 0)
					return FALSE;
				if( !Set( FindAttribute( attribute), list))
					return FALSE;
			}
			return TRUE;
		}

		//protected:
		typedef std::map< DWORD, t> t_map;
		static t_map s_map;
	};

	class CJobSystem : public CBaseDB< CJobSystem>
	{
	public:
		BOOL Set( int attribute, lisp::var param);
		LPCTSTR GetGrade( int nGrade);
		DWORD	GetSkillIndex( int nNumber);
		typedef std::vector< std::string> t_grades;
		t_grades m_vGrades;

		std::string	m_szName;
		float			m_fDelayTime;
	};

	class CSkillTeacher : public CBaseDB< CSkillTeacher>
	{
	public:
		CSkillTeacher() : m_byLimit( 0xFF) {}
		BOOL Set( int nAttr, lisp::var param);

		typedef		std::vector< int> t_skills;
		t_skills		m_vSkills;
		BYTE		m_byLimit;
	};

	class CTask : public CBaseDB< CTask>
	{
	public:
		class CFlag
		{
		public:
			int			m_nKey;
			int			m_nX;
			int			m_nY;
			std::string	m_szDesc;

			BOOL Set( int nAttr, lisp::var param);
		};

		typedef std::vector< CFlag> t_flag;
		t_flag m_vFlag;

		std::string	m_szName;
		std::string m_szDesc;

		BOOL Set( int nAttr, lisp::var param);
	};

	typedef struct particleInfo_s
	{
		std::string	name;
		int			effectbone;
		float		offset[3];
	} particleInfo_t;

	class CodeInfo
	{
	public:

        CodeInfo() : levelno(0), attheight(15),damage_direction( 1), attack_direction( 1), bonenoEx(0), bName(true), numFX(0), bObject(false) 
		{
			part[0] = 0;
			part[1] = 0;
			boneno = 0;
			memset(&scale, 0, sizeof(scale));

		}

		std::string	filename;
		int			codeno;
		std::string	name;
		std::string	page;
		int			levelno;
		int			boneno;
		float		scale[4];
		std::string	motion;
		int			speedno[2];
		int			numParticles;
		int			numFX;
		int			attheight;
		BYTE		damage_direction;
		BYTE		attack_direction;
		particleInfo_t	particles[MAX_PARTICLE_INFO];
		particleInfo_t	fx[MAX_PARTICLE_INFO];

		int	        part[2];                            //@ 추가적으로 같은 본을 사용한 캐릭인데 파트가 다를경우 사용한다.

		int         bonenoEx;                           //@ 추가적으로 동일한 본이 동일한 버텍스를 사용할 때 사용
		bool        bName;                              //@ 이름을 보여줄지를 결정한다. ( 현재 npc에서 사용 )
		bool        bObject;                            //@ 오브젝트 유무

	};

	class BoneInfo
	{
	public:

		int   bone[EFFECTBONE_COUNT];
		float target[4];
		int   motion[6];
		int	  part[2];
		float damage[4];
	};

	struct CameraKeyFrame
	{
		float	m_fTime;
		D3DXVECTOR2 m_vYawPitch;
		D3DXVECTOR3 pos;
	};

	class CameraInfo
	{
	public:
		CameraInfo():m_pKeyFrame(0), m_nKeyCount(0), m_nLoop(0)
		{};
		~CameraInfo()
		{
			SAFE_DELETE_ARRAY(m_pKeyFrame);
		}
		CameraKeyFrame *m_pKeyFrame;
		int		m_nKeyCount;
		int		m_nLoop;
	};

	class CMacroBase
	{
	public:

		BOOL Load( lisp::var param);

		virtual BOOL Set( int attribute, lisp::var param);

		virtual void GetToolTipString( std::string& rString) { return;}

		virtual void OnLButtonClk() {}
		virtual void OnRButtonClk() {}
		virtual void OnLButtonDblClk(){}
		virtual void OnHotKey() {}
		virtual BOOL OnAction() {return FALSE;}

		BOOL IsType( BYTE byType) { return ( m_dwKey >> 24) == byType; }
		BYTE GetType() { return BYTE( m_dwKey >> 24); }

		DWORD GetIndex() { return m_dwKey & 0x00FFFFFF;}

		enum ACTION {
			ACTION_UNKNOWN,
			ACTION_HYPERVIEW_ONOFF,
			ACTION_REST,
			ACTION_TRADE,
			ACTION_PICK,			
			ACTION_PARTY,
			ACTION_STALL,
			ACTION_GUILD,			
			ACTION_TRANSFORM,
			ACTION_MASTERSYSTEM,
			ACTION_SAVEPOSITIONSYSTEM,
			ACTION_FRIEND,
			ACTION_WHISPER,
			ACTION_HANGDONG0,
			ACTION_HANGDONG1,
			ACTION_HANGDONG2,
			ACTION_HANGDONG3,
			ACTION_HANGDONG4,
			ACTION_HANGDONG5,
			ACTION_HANGDONG6,
			ACTION_HANGDONG7,
			ACTION_HANGDONG8,
			ACTION_HANGDONG9,
			ACTION_HANGDONG10,
			ACTION_HANGDONG11,
			ACTION_HANGDONG12,
			ACTION_HANGDONG13,
			ACTION_HANGDONG14,
			ACTION_HANGDONG15,
			ACTION_HANGDONG16,
			ACTION_HANGDONG17,
			ACTION_HANGDONG18,
			ACTION_HANGDONG19,			
		};

		enum MACRO_TYPE {
			MT_UNKNOWN,
			MT_SYSTEM,		// {"macro",			KMacro::CreateMacroDB},
			MT_ITEM,		// {"item",				KMacro::CreateItemDB},
			MT_PREFIX,		// {"prefix",			KMacro::CreatePrefixDB}
			MT_SKILL,		// {"skill",			KMacro::CreateSkillDB},
			MT_SKILLBUFF,	// {"skillbuff"			KMacro::CreateSkillBuffDB},			
			MT_TIPBMP,
		};

		std::string m_szIcon;
		std::string m_szIconEX[MAX_IMAGEEX];
		std::string m_szIconTin;

		HBITMAP m_hBmp;
		HBITMAP	m_hBmpTin;
		HBITMAP m_hBmpEX[MAX_IMAGEEX];

		int		m_nAction;
		BOOL	m_bWantTarget;

		DWORD	m_dwRef;
		DWORD	m_dwKey;
		BOOL	m_bTest;

	public:
		CMacroBase() :
		  m_dwKey( MT_UNKNOWN),
			  m_dwRef( 0), 	
			  m_bTest( 0),
			  m_hBmp( 0),
			  m_hBmpTin( 0),
			  m_nAction( ACTION_UNKNOWN),
			  m_bWantTarget( FALSE) {
				  for( int i=0; i<MAX_IMAGEEX; i++) {
					  m_szIconEX[i] = "";
					  m_hBmpEX[i] = 0;
				  }
			  }

			  virtual ~CMacroBase() { ASSERT( m_dwRef == 0);}

			  virtual BOOL IsWearable() { return FALSE;}
			  virtual BOOL IsUseable() { return FALSE;}
			  virtual BOOL IsPlural() { return FALSE;}

			  static DWORD MakeKey( BYTE byClass, DWORD dwIndex) {
				  ASSERT( ( dwIndex & 0xFF000000) == 0);
				  DWORD dwKey = byClass;
				  dwKey <<= 24;
				  dwKey |= dwIndex;
				  return dwKey;
			  }

			  void Ref() { 
				  ASSERT( m_dwRef != 0xFFFFFFFF); 
				  if( m_dwRef++ == 0)
					  LoadBmp();
			  }

			  void UnRef() {
				  ASSERT( m_dwRef > 0);
				  if( --m_dwRef == 0)
					  ReleaseBmp();
			  }

			  void LoadBmp();
			  void ReleaseBmp();
	};

	class CSystem : public CMacroBase
	{
	public:
		CSystem():m_pName(NULL), m_pDesc(NULL){}
		BOOL			Set( int attribute, lisp::var param);
		std::string		m_szActionParam;
		void				GetToolTipString( std::string& rString);
		LPCTSTR	GetName() { return m_pName;}

		void		OnLButtonClk();
		BOOL	OnAction();
	private: 
		void OnOffWindow( LPCTSTR name);

		LPCTSTR	m_pName;
		LPCTSTR	m_pDesc;
	};

	class CItem : public CMacroBase
	{
	public:

		typedef struct 
		{
			int m_nClass; 
			int m_nIndex; 
		} PARAM_WEAR;

		union
		{
			PARAM_WEAR m_stParamWear;
		};

		enum TIPATTR{
			USESECONDARYCOUNT	= ( 1 << 0),
			SHOWPRICE			= ( 1 << 1),
		};

		BOOL Set( int attribute, lisp::var param);

		int	GetPrefixedLevel(int nIID);
		void MakeTip( std::string& rStr, int nIID, int nCount = 1, DWORD dwFlag = 0, int nSelMax = 0, int nSelPrice = 0);
		BOOL SafeEnchanted( int nIID, BYTE nEnchantType);

		BOOL IsWeapon( void) { return m_nBigClass == IC_WEAPON;}

		int m_nName;                    //!<  아이템 명?
		int m_nDesc;                    //!<  아이템 설명?
		//int	m_nClass;
		int m_nLevel;                   //!<  아이템 레벨

		BYTE m_byDodge;
		BYTE m_byDefense;
		BYTE m_byAbsorb;

		BYTE m_byResistFire;            //!<  화염저항
		BYTE m_byResistIce;
		BYTE m_byResistLitning;
		BYTE m_byResistCurse;
		BYTE m_byResistPalsy;

		int  m_nAttackMin;              //!<  최소공격력
		int  m_nAttackMax;
		int  m_nMagicAttackMin;
		int  m_nMagicAttackMax;
		BYTE m_byHit;
		BYTE m_byLimit;
		BYTE m_byLimitLevel;

		BYTE m_byStr;                   //!<  근력(힘)
		BYTE m_byHth;
		BYTE m_byInt;
		BYTE m_byWis;
		BYTE m_byDex;
		int	 m_nHp;
		int  m_nMp;
		int	 m_nCoolTime;               //!<  쿨타임(아래와 뭐가 다른가?)
		int	 m_nUseCoolTime;            //!<  사용 쿨타임!
		BYTE m_byCode[4];

		//--// 새로운 cham
		BYTE m_byLimitWear;
		int  m_nChangeprefixName[2];
		int	 m_nChangeprefixPre[2];
		int	 m_nChamDestroy;
		BYTE m_byProtect;
		BYTE m_byRevivalPer;
		//--//

		int	m_nCocoonAbility[5];

		BYTE m_byCharming;

		WORD m_wRange;

		int m_nBigClass;
		int m_nSmallClass;

		DWORD m_dwInfo;

		int m_nBuy;
		int m_nSell;

		float m_fDelayTimer;            //!<  현재 쿨타임!

		float m_fWeaponDelay;
		BYTE m_byMaxprotect;
		BYTE m_byCountry;

		int m_nTaskQuestGuoup;

		//#0004 1-3 유료아이템 유무 속성(Attribute)을 아이템 클래스 멤버 추가
		BOOL m_bPay;

		enum ITEM_INFO {
			ITEMINFO_WEARABLE	= ( 1 << 0),    //!<  장착성
			ITEMINFO_USEABLE	= ( 1 << 1),    //!<  소모성
			ITEMINFO_PLURAL		= ( 1 << 2)     //!<  겹치는 성질
		};

		enum ITEM_COUNTRY {
			KOR = 0,
			CHI = 1,
			ENG = 2
		};

		BOOL IsWearable() { return m_dwInfo & ITEMINFO_WEARABLE;}
		BOOL IsUseable() { return m_dwInfo & ITEMINFO_USEABLE;}
		BOOL IsPlural() { return m_dwInfo & ITEMINFO_PLURAL;}
		LPCTSTR GetItemName();

		CItem()
			: m_stParamWear{0, 0}
			, m_nName( 0)
			, m_nTaskQuestGuoup(0)
			, m_nDesc( -1)
			, m_nLevel( 0)
			, m_byDodge( 0)
			, m_byDefense( 0)
			, m_byAbsorb( 0)
			, m_byResistFire( 0)
			, m_byResistIce( 0)
			, m_byResistLitning( 0)
			, m_byResistCurse( 0)
			, m_byResistPalsy( 0)
			, m_nAttackMin( 0)
			, m_nAttackMax( 0)
			, m_nMagicAttackMin( 0)
			, m_nMagicAttackMax( 0)
			, m_byCharming(0)
			, m_wRange( 0)
			, m_byHit( 0)
			, m_byLimit( 100)	
			, m_byLimitLevel( 0)
			, m_byLimitWear( 100)
			, m_byStr( 0)
			, m_byHth( 0)
			, m_byInt( 0)
			, m_byWis( 0)
			, m_byDex( 0)
			, m_nHp( 0)
			, m_nMp( 0)	
			, m_nCoolTime( 0)
			, m_nUseCoolTime( 0)
			, m_nBigClass( INVALID_PROPERTY)
			, m_nSmallClass( INVALID_PROPERTY)
			, m_dwInfo( 0)
			, m_nBuy( 0) 
			, m_nSell( 0) 
			, m_fDelayTimer( 0.0f)
			, m_fWeaponDelay( 0.7f)
			, m_byProtect( 0)
			, m_byRevivalPer( 0)
			, m_byMaxprotect( 0)
			, m_byCountry( 0)
			, m_bPay(FALSE)
		{
			m_nChangeprefixName[0] = m_nChangeprefixName[1] = 0;
			m_nChangeprefixPre[0] = m_nChangeprefixPre[1] = 0;
			m_nChamDestroy = 0;
			m_nCocoonAbility[0] = m_nCocoonAbility[1] = m_nCocoonAbility[2] = m_nCocoonAbility[3] = m_nCocoonAbility[4] = 0;
			m_byCode[0] = m_byCode[1] = m_byCode[2] = m_byCode[3] = 0;
		}

		static void BeginBatch( CGameUser* pUser);
		static void EndBatch();

		void WearItem( CGameUser* pUser, BOOL bForce = TRUE);
		void SetCoolTime( int nCoolTime);
		void BeginDelayTimer();
		BOOL WantShowTimer();
		float GetDelayAmount();

	private: 
		void Wear( int nPart, int nClass, int nIndex);
		void SetWeapon( int nClass, int nIndex);
		void SetShield( int nClass, int nIndex);
		void SetFlag( int nClass, int nIndex);

		void MakeShieldTip( std::strstream& s, CItemInfo& rInfo, char *scolor);

		void MakeDefenceTip( std::strstream& s, CItemInfo& rInfo, char *scolor);

		void MakeWeaponTip( std::strstream& s, CItemInfo& rInfo, char *scolor);
		void MakeOrnamentTip( std::strstream& s, CItemInfo& rInfo, char *scolor);
	private:
		static CGameUser* m_pDestCreature;
		static BOOL m_bBatch;
		static BOOL m_bForce;
	};

	class CPrefix : public CMacroBase
	{
	public:
		BYTE m_byLevel;

		BYTE m_byStr;
		BYTE m_byHth;
		BYTE m_byInt;
		BYTE m_byWis;
		BYTE m_byDex;

		int  m_nAttackMin;
		int  m_nAttackMax;
		int  m_nMagicAttackMin;
		int  m_nMagicAttackMax;

		BYTE m_byDefense;
		BYTE m_byHit;

		int m_nMp;
		int m_nHp;
		int m_nSell;

		CPrefix()
			: m_byStr( 0)
			, m_byHth( 0)
			, m_byInt( 0)
			, m_byWis( 0)
			, m_byDex( 0)
			, m_nAttackMin( 0)
			, m_nAttackMax( 0)
			, m_nMagicAttackMin( 0)
			, m_nMagicAttackMax( 0)
			, m_byLevel( 0) 
			, m_nMp( 0)
			, m_nHp( 0)
			, m_byDefense( 0)
			, m_byHit( 0)
			, m_nSell( 0){}

			BOOL Set( int attribute, lisp::var param);
	};

	class CSkill : public CMacroBase
	{
	public:
		enum
		{
			MAXPARAM = 3,
			MAXCOMPARE = 5,
		};
		enum { TARGET_USE = 1, TARGET_MONSTER = 2};
		enum {	DAMAGETYPE_SELF = 0,
			DAMAGETYPE_NORMALATTACK = 1,
			DAMAGETYPE_BUFF = 2,
			DAMAGETYPE_DBUFF = 3};

		// #0010
		enum SKILL_CLASS
		{
			SKILL_CLASS_USER           = 0,    // 스킬속성 분류 사용자
			SKILL_CLASS_DETAIL_USER    = 1,    // 스킬속성 분류 세부 사용자
			SKILL_CLASS_DAMAGE         = 2,    // 스킬속성 분류 데미지유무
			SKILL_CLASS_USAGE          = 3,    // 스킬속성 분류 사용방법
			SKILL_CLASS_FEATURE        = 4,    // 스킬속성 분류 속성(특징)
			SKILL_CLASS_EMPTY1         = 5,    // 스킬속성 분류 여분1(향후 추가되면 사용하세요)
			SKILL_CLASS_TARGET         = 6,    // 스킬속성 분류 스킬대상자
			SKILL_CLASS_EMPTY2         = 7,    // 스킬속성 분류 여분2(향후 추가되면 사용하세요)
		};

		enum SKILL_PROPERTY
		{
			SKILL_PROPERTY_USER_COMMON                  = 0,     // 스킬속성 공통
			SKILL_PROPERTY_USER_MUSA                    = 1,     // 스킬속성 무사
			SKILL_PROPERTY_USER_ARCHER                  = 2,     // 스킬속성 궁수
			SKILL_PROPERTY_USER_MAGE                    = 3,     // 스킬속성 주술사
			SKILL_PROPERTY_USER_SINSU                   = 4,     // 스킬속성 신수

			SKILL_PROPERTY_DETAIL_USER_MUSA_NORMAL      = 1,     // 스킬속성 무사 일반
			SKILL_PROPERTY_DETAIL_USER_MUSA_GENERAL     = 2,     // 스킬속성 무사 장군
			SKILL_PROPERTY_DETAIL_USER_MUSA_SWORDMAN    = 3,     // 스킬속성 무사 유랑검객
			SKILL_PROPERTY_DETAIL_USER_ARCHER_NORMAL    = 1,     // 스킬속성 궁수 일반
			SKILL_PROPERTY_DETAIL_USER_ARCHER_GENERAL   = 2,     // 스킬속성 궁수 달궁
			SKILL_PROPERTY_DETAIL_USER_ARCHER_SWORDMAN  = 3,     // 스킬속성 궁수 견룡군장군
			SKILL_PROPERTY_DETAIL_USER_MAGE_NORMAL      = 1,     // 스킬속성 주술사 일반
			SKILL_PROPERTY_DETAIL_USER_MAGE_GENERAL     = 2,     // 스킬속성 주술사 도인
			SKILL_PROPERTY_DETAIL_USER_MAGE_SWORDMAN    = 3,     // 스킬속성 주술사 중방의장
			SKILL_PROPERTY_DETAIL_USER_SINSU_NORMAL     = 1,     // 스킬속성 신수 건치현령황선
			SKILL_PROPERTY_DETAIL_USER_SINSU_GENERAL    = 2,     // 스킬속성 신수 융상개군제
			SKILL_PROPERTY_DETAIL_USER_SINSU_SWORDMAN   = 3,     // 스킬속성 신수 투극

			SKILL_PROPERTY_DAMAGE_ENABLE                = 0,     // 스킬속성 공격속성
			SKILL_PROPERTY_DAMAGE_DIABLE                = 1,     // 스킬속성 비공격속성

			SKILL_PROPERTY_USAGE_ACTIVE                 = 1,     // 스킬속성 발동식
			SKILL_PROPERTY_USAGE_PASSIVE                = 2,     // 스킬속성 패시브식

			SKILL_PROPERTY_FEATURE_PHYSICAL             = 0,     // 스킬속성 물리
			SKILL_PROPERTY_FEATURE_MAGIC                = 1,     // 스킬속성 마법
			SKILL_PROPERTY_FEATURE_DEBUF                = 2,     // 스킬속성 디버프
			SKILL_PROPERTY_FEATURE_BUFF                 = 3,     // 스킬속성 순버프
			SKILL_PROPERTY_FEATURE_PHYSICALBUFF         = 4,     // 스킬속성 물리버프
			SKILL_PROPERTY_FEATURE_ETC                  = 9,     // 스킬속성 기타

			SKILL_PROPERTY_TARGET_SELF                  = 0,     // 스킬속성 자신
			SKILL_PROPERTY_TARGET_NO_SELF_USER          = 1,     // 스킬속성 유저(자기제외)
			SKILL_PROPERTY_TARGET_SELF_USER             = 2,     // 스킬속성 유저(자기포함)
			SKILL_PROPERTY_TARGET_NO_SELF_GROUP         = 3,     // 스킬속성 그룹원(자기제외)
			SKILL_PROPERTY_TARGET_SELF_GROUP            = 4,     // 스킬속성 그룹원(자기포함)
			SKILL_PROPERTY_TARGET_MONSTER               = 5,     // 스킬속성 몬스터
			SKILL_PROPERTY_TARGET_ALL                   = 6,     // 스킬속성 모두(자기포함)
		};

		/**
		*  입력된 숫자만큼의 자릿수를 만들어 리턴하는 함수
		* \param number_ 
		* \return 양수
		*/
		inline unsigned int ciphers(unsigned int number_) 
		{ 
			unsigned int z = 1;

			while (number_--) z *= 10;

			return z;
		}

		/**
		*  분류(class)와 속성 값을 받아 그에 응하는 수를 생성 리턴한다.
		* \param class_ 스킬 분류
		* \param value_ 스킬 속성 값
		* \return 양수
		*/
		inline unsigned int skill_property_insert(SKILL_CLASS class_, unsigned int value_)
		{
			// 분류의 자릿수를 구한다.
			unsigned int temp = ciphers(class_);

			// 자리수에 곱하기 value를 통해 값 계산
			return (temp * value_);
		}

		/**
		*  분류(class)와 속성 값을 받아 내부의 속성값을 비교 참거짓을 리턴한다
		* \param class_ 스킬 분류
		* \param value_ 스킬 속성 값
		* \return 참 or 거짓
		*/
		inline BOOL isProperty(SKILL_CLASS class_, SKILL_PROPERTY property_)
		{
			// 자릿수 변수, 임시 속성 변수
			unsigned int cipher = 1, tempProperty = 0;

			// 자릿수를 구한다.
			cipher = ciphers(class_);

			// 자릿수를 이용해서 상위 자리를 0으로 만든다
			tempProperty = m_nProperty % (cipher * 10);

			// 최종적으로 값을 비교한다.
			if ((tempProperty / cipher) == (property_))
			{
				return TRUE;
			}

			return FALSE;            
		}

		CSkill() : 
		m_nSkillAction( -1),
			m_nType( -1),
			m_nUsage( -1),
			m_byJobLimit( 0xFF),
			m_byGradeLimit( 0),
			m_fDelayTimer( 0.0f),
			m_fDelayTimer_Ex( 0.0f),
			m_byBasicSkill( 1),
			m_bDelay_Combo( 0),            
			m_nProperty(0)              // #0010 스킬속성 초기화
		{
			m_byMotion[0] = m_byMotion[1] = m_byMotion[2] =0;
			//m_fDelayTime[0] = m_fDelayTime[1] = 0;
			m_szEffectName[0] = m_szEffectName[1] = m_szEffectName[2] = "";
			m_szSound[0]=m_szSound[1]=m_szSound[2]="";
			m_byExplosionNo[0] = m_byExplosionNo[1] = m_byExplosionNo[2]=0;
			m_byCondition[0] = m_byCondition[1] = 0;
			m_byCombo[0] = m_byCombo[1] = m_byCombo[2] = m_byCombo[3] = m_byCombo[4] = 0;
			m_maxParamValue[0] = m_maxParamValue[1] = m_maxParamValue[2] = 0;
			m_nPileCount = m_byPileSkill = m_nMaxPileCount = 0 ;
			m_byDamageType = m_byTargetKind = 0;

			for( int i=0; i< MAXSKILLLEVEL; i++)				
			{
				m_byLastLevel[i] = 20;
				m_byLevelLimit[i] = 0;	
				m_szBMPName[i] = "";
			}
		}

		virtual ~CSkill();

		enum TYPE {
			ST_UNKNOWN,
			ST_ACTIVE,
			ST_CHANT,
			ST_PASSIVE,
		};

		enum USAGE{
			SU_UNKNOWN,
			SU_USE,
			SU_ONCE,
			SU_ETC,
		};

		enum DISTANCE{
			SD_NONE,
			SD_WEAPON,
			SD_RANGE,
			SD_RANGEWEAPON,
			SD_SKILL,
		};

		enum ATTACKAUTO{
			SA_ATTACKAUTO = 1,
		};

		enum EVALUATE_OP {
			OP_PLUS,
			OP_MINUS,
			OP_MUL,
			OP_DIV,
		};

		enum EVALUATE_VALUE {
			V_SKILL_LEVEL,
			V_CHAR_LEVEL,
			V_CHAR_INT,
			V_CHAR_HTH,
			V_CHAR_WIS,
			V_CHAR_DEX,
			V_CHAR_STR,
			V_WEAPON_RANGE,			
			V_LIGHTNING_MASTERY,
			V_ICE_MASTERY,
			V_FIRE_MASTERY,
			V_WEAPON_SPEED,
			V_SHIELD_APPLICATION,
			V_EVADE,

		};

		int		m_nSkillAction;
		int		m_nType;
		int		m_nUsage;	

		BYTE	m_byLastLevel[MAXSKILLLEVEL];
		BYTE	m_byJobLimit;
		BYTE	m_byLevelLimit[MAXSKILLLEVEL];
		BYTE	m_byGradeLimit;
		BYTE	m_byCondition[2];
		BYTE	m_byBasicSkill;
		BYTE	m_byCombo[5];

		float	m_fDelayTimer;
		float	m_fDelayTimer_Ex;

		BOOL	m_bDelay_Combo;
		BYTE	m_byPileSkill;		
		int		m_nPileCount;
		int		m_nMaxPileCount;

		BYTE	m_byDamageType;
		BYTE	m_byTargetKind;

		unsigned int m_nProperty;       // #0010 스킬 속성

		// operations
		void GetToolTipString( std::string& rString);
		void GetToolTipString( std::string& rString, int nSkillLevel);
		void GetAbilityString( std::string& rString);
		void OnLButtonClk();
		void BeginDelayTimer();


		BYTE GetPileSkillType();
		float GetPileCount();
		void SetPileCount( int nCount);

		BOOL OnAction() { return SendSkill();}
		BOOL Set( int attribute, lisp::var param);
		BOOL SendSkill();
		BOOL WantShowTimer();

		float GetDelayTime();
		void SetComboDelay( float fDelay);

        /// 쿨타임의 현재 남은 량을 100분율로 넘긴다. 예를들면 전체 1 이란 쿨타임 중에 0.5가 지났다면 0.5를 리턴한다.
		float GetDelayAmount();
		LPCTSTR GetName();
		float EvaluateParameter( lisp::var param);
		void SetIcon( BYTE byIndex);

	public:
		std::string m_szName;
		std::string m_szNameTin;
		std::string m_szDesc;
		std::string m_szDescTin;
		std::string m_szAbility;
		std::string m_szKey;
		std::string m_szBMPName[MAXSKILLLEVEL];
	public:
		BYTE	m_byMotion[3];
		//float	m_fDelayTime[2];
		std::string m_szEffectName[3];
		std::string m_szSound[3];
		BYTE	m_byExplosionNo[3];
		lisp::var	m_vParam[ MAXPARAM];
		lisp::var	m_vCompare[MAXCOMPARE];
		int			m_maxParamValue[ MAXPARAM];

		static int m_n_EVALREF_SKILLLEVEL;
	};

	class CSkillBuff : public CMacroBase
	{
	public:

        // 버프 설정 타입!!!
		enum
		{
			// 기본적으로 시간을 출력하는 타입
			TYPE_TIME,
			// 매 패킷 마다 남은 횟수의 값을 인자로 넘겨주는 타입
			// ex) xxxx 남은 횟수 : xx
			TYPE_NUMBER,


		};

		BYTE m_byIndex;     //@ 스킬버프 인덱스
		LPCTSTR	m_pName;    //@ 스킬버프 네임명


		std::string m_szBMPName[MAXSKILLLEVEL];

		int		m_nOnOffTime;
		__int64	m_n64SkillTime;
		BOOL	m_bDrawBuff;
		BOOL	m_bMouseOn;
		BYTE	m_byTimeType;

		CSkillBuff()
			: m_byIndex( 0), m_nOnOffTime( 0), m_n64SkillTime( 0), m_pName(NULL)
		{
			m_bDrawBuff = TRUE;
			m_bMouseOn = FALSE;
			m_byTimeType = TYPE_TIME;
			for( int i=0; i< MAXSKILLLEVEL; i++)				
			{		
				m_szBMPName[i] = "";
			}
		}

		/**
		* 스킬 버프의 기본 값을 설정
		* \date 2008-05-18
		* \author oen
		* \param attribute 
		* \param param 
		* \return 
		*/
		BOOL Set(int attribute, lisp::var param);

		/**
		* 현재 버프의 툴팁의 글짜를 얻어 온다.
		* \param rString 출력할 스트링
		*/
		void GetToolTipString(std::string& rString);


		void SetIcon(BYTE byIndex);
		void SetName(int nNameMsg);

		/**
		* 스킬 버프의 시간을 설정한다.!
		* \date 2008-05-18
		* \author oen
		* \param n64Time 설정 시간
		* \param byType 설정 타입!
		* \param bFlag TRUE : 현재 시간 갱신, FALSE 일 경우 -2 ( 무한대 시간 )
		*/
		void SetSkillBuffTime(__int64 n64Time, BYTE byType, BOOL bFlag = FALSE);

		/**
		* 스킬 버프의 점멸(깜빡임) 여부를 체크한다.
		* \date 2008-05-18
		* \author oen
		* \return TRUE 시 점멸 FALSE 시 보통 드로윙
		*/
		BOOL ChkDrawSkillBuff();
		BOOL IsDrawSkillBuff();
		void MouseLeave( BOOL bFlag);
		BOOL IsDrawToolTip();
		void OnLButtonClk();
	};

	class CTipSystemBMP : public CMacroBase
	{
	public:
		BYTE m_byIndex;
		BOOL Set( int attribute, lisp::var param);
		void SetIcon( LPCTSTR rString);
	};

	class CTipSystem
	{
	public:		
		BYTE m_byRank;
		BYTE m_byTipIndex;
		BYTE m_byLevelLimit[2];
		int  m_nTimeLimit;
		BYTE m_byColor;
		DWORD  m_dwKey;

		std::string m_szDesc;
		std::string m_szBmpFile;

		CTipSystem()
			: m_byRank( 0), m_byTipIndex( 0), m_nTimeLimit( 0), m_dwKey( 0), m_byColor( 1)
		{
			m_byLevelLimit[0] = m_byLevelLimit[1] = 0;
			m_szDesc = "";
			m_szBmpFile = "";
		}		
	};

	class CStore
	{
	public:
		typedef std::vector< WORD> t_itemv;
		t_itemv m_vItemList;
	};

	class CMiniMapSize
	{
	public:
		CMiniMapSize():m_nSizeX( 0), m_nSizeY( 0), m_nTileWidht( 0), m_nTileHeight( 0)
		{
			strMapName = "";
		}

		int m_nSizeX;
		int m_nSizeY;
		int m_nTileWidht;
		int m_nTileHeight;
		int m_nMap_left;
		int m_nMap_bottom;
		int m_nCorrection;
		std::string strMapName;
	};	

	class CCastleList
	{
	public:
		CCastleList()
		{
			m_nKey = 0;
			m_nNameIndex = 0;			
		}

		int m_nKey;
		int m_nNameIndex;
		int m_nGateIndex[10];
	};

	class CShinsu_Ability
	{
	public:
		CShinsu_Ability()
		{
			m_nRange = 0;
			strName = "";
		}

		int m_nRange;
		std::string strName;
	};


	//********************************************************************************************
	//  EXPL: MACRO 인터페이스
	//********************************************************************************************

	CItem* FindItem( DWORD dwIndex);
	CSystem* FindSystem( DWORD dwIndex);
	CSkill* FindSkill( DWORD dwIndex);
	CSkill* FindSkill( DWORD dwIndex, DWORD dwJob );
	CSkill* FindShinsuSkill( int nmetamoType, DWORD dwIndex);
	CSkill* FindMonsterSkill( DWORD dwIndex);
	CSkillBuff* FindSkillBuff( DWORD dwIndex);

	CMacroBase* FindMacro( DWORD dwIndex);
	CMacroBase* FindMacro( BYTE byClass, DWORD dwIndex);

	CodeInfo* FindMonsterInfo( DWORD dwKey);
	BoneInfo* FindMonsterBoneInfo( DWORD dwKey);

	CodeInfo* FindNpcInfo( DWORD dwKey);
	BoneInfo* FindNpcBoneInfo( DWORD dwKey);

	CodeInfo* FindCharacterInfo( DWORD dwKey);
	BoneInfo* FindCharacterBoneInfo( DWORD dwKey);

	CodeInfo* FindShinsuInfo( int type, int level);
	BoneInfo* FindShinsuBoneInfo( int type, int level);

	CameraInfo* FindCameraInfo( DWORD dwKey);

	CShinsu_Ability* FindShinsu_Ability( int key);

	CStore* FindStore( int key);	

	CTipSystem* FindTipSystem( BYTE byLevel);
	int FindCastleName( int nKey);	
	int FindCastleGateName( int nKey, int nGate);
	CMiniMapSize* FindMiniMapSize( int key);
	CMiniMapSize* FindMiniMapSize( LPCTSTR lpMapName);

	LPCTSTR SystemName( int index);

	class ServerListItem
	{
	public:
		ServerListItem()
		{
			byNB =0;			
		}

		std::string name;
		std::string ip;
		int port;
		BYTE byNB;		
	};

	typedef std::vector< ServerListItem> t_ServerVec;
	extern t_ServerVec m_ServerVec;

	class MapInfo
	{
	public:
		DWORD dwKey;
		int index;
		POINT org;
		POINT orgPatch;
		std::string mapname;
		float fogEnd;
		float fogDensity;
		float fogColor[3];

		static DWORD MakeKey( int x, int y) {
			return ( x << 16 | y);
		}
	};

	typedef std::vector< MapInfo> t_MapInfoVec;
	extern t_MapInfoVec m_MapInfoVec;

	MapInfo* FindMapInfo( int x, int y);

#ifdef _DEBUG
	typedef std::map< int, CameraInfo> t_CameraInfoMap;
	typedef std::pair< int, CameraInfo> t_CameraInfoItem;
	extern t_CameraInfoMap m_CameraInfoMap;

	typedef std::map< std::string, CSkill*> t_SkillMap;
	extern t_SkillMap m_SkillMap;
#endif
}

namespace KMsg
{
	enum TYPE
	{
		T_UNKNOWN,
		T_SYS,
		T_ITEMNAME,
		T_ITEMDESC,
		T_PREFIX,
		T_NPCNAME,
		T_MONSTERNAME,
		T_SHINSUNAME,
		T_REVIVAL,
	};

	static DWORD MakeKey( BYTE byClass, DWORD dwIndex)
	{
		ASSERT( ( dwIndex & 0xFF000000) == 0);
		DWORD dwKey = byClass;
		dwKey <<= 24;
		dwKey |= dwIndex;
		return dwKey;
	}

	BOOL CreateSysMessageDB( lisp::var param);
	BOOL CreateItemNameDB( lisp::var param);
	BOOL CreateItemDescDB( lisp::var param);
	BOOL CreatePrefixNameDB( lisp::var param);
	BOOL CreateNpcNameDB( lisp::var param);
	BOOL CreateMonsterNameDB( lisp::var param);
	BOOL CreateShinsuNameDB( lisp::var param);
	BOOL CreateRevivalNameDB( lisp::var param);

	const char* Get( int id);

	const char* Get( BYTE byType, int index);

	/**
	*  해당 인덱스의 메시지를 교체한다.
	* \date 2008-05-16
	* \author oen
	* \param index_ 수정 메시지 인덱스
	* \param str_ 수정 내용
	*/
	BOOL ChangeMsg(int index_, std::string str_);

	/**
	*  아이템 이름을 통해 해당 아이템 번호를 출력한다.
	* \param byType 매크로 타입
	* \param name 아이템 이름
	* \return 아이템 인덱스
	*/
	int GetItemIndex(BYTE byType, LPCSTR name);    

	/**
	*  아이템 인덱스를 통해 아이템 이름 출력
	* \param itemIndex_ 아이템 인덱스
	* \return 이름 문자열
	*/
	const char* GetItemNameFromItemIndex(int itemIndex_);    

	/**
	*  아이템 고유아이디를 통해 아이템 이름 출력
	* \param iid_ 아이템 iid(고유아이디)
	* \return 이름 문자열
	*/
	const char* GetItemNameFromItemIID(int iid_);

	const char* Get_EX( int index);
	std::string Make( int id, ...);
	std::string Make( LPCSTR pString, ...);

	const char* SkillName( int index);
	void BitChangeInfo( __int64 before, __int64 after, DWORD flag, LPCTSTR pMsg, int nColor = RGB( 255, 255, 255) );
}

namespace KConfigEncode
{
	void EncodeFile( char* src, char* dest);
}

template< typename t>
typename KMacro::CBaseDB<t>::t_map KMacro::CBaseDB<t>::s_map;