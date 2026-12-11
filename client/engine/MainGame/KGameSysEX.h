#ifndef __KGAMESYSEX_H__INCLUDED_
#define __KGAMESYSEX_H__INCLUDED_

#pragma once

#include "Utility.h"
#include "HyperView.h"

class CGameTarget;

#define VALIDATESETTING( value, count) \
	value = max( 0, min( count-1, value))

namespace KSetting
{
	struct t_op {
		t_op() 
			: m_nTextureLOD( 0)
			, m_nWaterEffect( 0)
			, m_nGrassRendering( 0)
			, m_nShadow( 3)
			, m_nTerrain( 0)
			, m_nGamma( 0)
			, m_nCharFOV( 1)
			, m_nEffect( 0)
			, m_nPostProcess( 1)
			, m_nPostProcessBrightness( 30)
			, m_nEffectVolume( 5)
			, m_nBgmVolume( 5)
			, m_nTip( 0)
			, m_nShowName( 1)
			, m_nObjectLoadtype( 0)
			, m_nSoundType( 0) 
			, m_nHigh_Effect( 0)
			, m_nHigh_Effect2( 0)
			, m_nChattingType( 0)
			, m_nFilterOnOff( 0)
			, m_nTrade_Refusal( 1)
			, m_nParty_Refusal( 1)
			, m_nPVP_Refusal( 1)
			, m_nResolutionWidth( 1024)
			, m_nResolutionHeight( 768)
			, m_ShowHelmet( 0)
			, m_nGuide(0)		// sea 2006-02-09 초보자 가이드 기타 게임 설정에 추가분 
			, m_nShow_hpNum(1) 	// sea 2006-04-21 체력, 마나 게이지바 숫자 표기 	
			, m_nRenewallUI(1) // 새 UI적용 여부
			, m_nShow_honorGrade( 0) {}  // 명예 계급 보여주기 설정

		bool operator!=( const t_op& r) { return memcmp( &r, this, sizeof( t_op)) != 0; }

		void Validate(){
			// Visual
			VALIDATESETTING( m_nTextureLOD, 3);
			VALIDATESETTING( m_nWaterEffect, 2);
			VALIDATESETTING( m_nGrassRendering, 2);
			VALIDATESETTING( m_nShadow, 4);
			VALIDATESETTING( m_nTerrain, 3);
			VALIDATESETTING( m_nGamma, 5);
			VALIDATESETTING( m_nCharFOV, 4);
			VALIDATESETTING( m_nEffect, 3);	
				
			VALIDATESETTING( m_nPostProcess, 2);
			
			VALIDATESETTING( m_nPostProcessBrightness, 100);		
			VALIDATESETTING( m_nShowName, 2);
			VALIDATESETTING( m_nObjectLoadtype, 2);
			VALIDATESETTING( m_nHigh_Effect, 2);
			VALIDATESETTING( m_nHigh_Effect2, 2);
			
			// Sound
			VALIDATESETTING( m_nEffectVolume, 6);
			VALIDATESETTING( m_nBgmVolume, 6);
			VALIDATESETTING( m_nSoundType, 2);

			// ETC
			VALIDATESETTING( m_nTip, 2);
			VALIDATESETTING( m_nGuide, 2);	// sea 2006-02-09 초보자 가이드 기타 게임 설정에 추가분 
			VALIDATESETTING( m_nChattingType, 2);
			VALIDATESETTING( m_nFilterOnOff, 2);
			VALIDATESETTING( m_nTrade_Refusal, 2);
			VALIDATESETTING( m_nParty_Refusal, 2);
			VALIDATESETTING( m_nPVP_Refusal, 2);
			VALIDATESETTING( m_ShowHelmet, 3);
			VALIDATESETTING( m_nRenewallUI, 2);
		}

		// Visual
		int m_nTextureLOD;
		int m_nWaterEffect;
		int m_nGrassRendering;
		int m_nShadow;
		int m_nTerrain;
		int m_nGamma;
		int m_nCharFOV;
		int m_nEffect;		
		int m_nPostProcess;
		int m_nPostProcessBrightness;
		int m_nShowName;
		int m_nObjectLoadtype;
		int m_nHigh_Effect;
		int m_nHigh_Effect2;

		int m_nResolutionWidth;
		int m_nResolutionHeight;

		int m_nRenewallUI;			// 0 = 새UI, 1 = 구UI

		// Sound
		int m_nEffectVolume;
		int m_nBgmVolume;
		int m_nSoundType;

		// ETC
		int m_nTip;
		int m_nGuide;	// sea 2006-02-09 초보자 가이드 기타 게임 설정에 추가분 
		int m_nShow_hpNum;		// sea 2006-04-21 체력, 마나 게이지바 숫자 표기 
		int m_nChattingType;
		int m_nFilterOnOff;
		int m_nTrade_Refusal;
		int m_nParty_Refusal;
		int m_nPVP_Refusal;
		int m_ShowHelmet;
		int m_nShow_honorGrade;
	};

	extern t_op op;
	extern bool m_bShowGroundEquipment;
	extern int m_nCharCount;
	extern int m_nMonsterCodeChangeSrc;
	extern int m_nMonsterCodeChangeDest;	

	BOOL WaterReflect();

	void SetGammaTable( int nSetting = KSetting::op.m_nGamma);
	void RestoreGammaTable();
	void Load();
	void Save();
	void SetLowest();
	void OnChangeOp( KSetting::t_op& rop);
};

namespace KCommand
{
	enum
	{
		CMD_SHOWFRAME,
	};
	
	extern BOOL m_bShowHP;
	extern BOOL m_bShowFrame;
	extern BOOL m_bHideUI;
	extern BOOL m_bHideMe;
	extern BOOL m_bHideTerrain;
	extern BOOL m_bHideModel;
	extern BOOL m_bHideFog;
	extern BOOL m_bForcedFog;
	extern float m_fFogEnd;
	extern float m_fFogDensity;
	extern float m_fFogColor[3];
	extern BOOL m_bHideWater;
	extern BOOL m_bNoParticle;
	extern BOOL m_bShowWorldMap;

	extern BOOL m_bTest;

	BOOL ProcessCommand( char* p);
	BOOL ProcessCommand_Ani(char *p);


};


namespace KPartySystem
{
	class PartyMember
	{
	public:
		PartyMember( int _id, std::string _name, int _job, int _level, float _hp )
			: id( _id), job( _job), level( _level), name( _name), hp( _hp), x( 0xFFFFFFFF), y( 0xFFFFFFFF){}
		int			id;
		int			job;
		int			level;
		int			x, y;
		std::string name;
		std::string szhp;
		float		hp;

		operator int(){ return id;}
	};

	typedef std::vector<PartyMember> t_party;
	extern t_party m_vParty;


    /***********************************************************************************************************************
    * 
    * 파티 정보 인터페이스
    *
    ***********************************************************************************************************************/

    /// 현재 파티원 자체 정보를 갱신한다.
	char*			UpdatePartyMember( char* p, BOOL bMessage = FALSE);
    /// 현재 파티원의 위치 정보를 갱신한다.
	char*			UpdatePartyMemberPosition( char* p);
    /// 현재 파티원의 정보만 갱신한다.
	char*			UpdatePartyMemberInfo( char* p);

    /// 멤버 정보를 얻는다.
	PartyMember*	GetPartyMemberInfo( int id);

    /***********************************************************************************************************************
    * 
    * 패킷 과의 인터페이스
    *
    ***********************************************************************************************************************/
    
    /// 파티 메시지를 처리한다. (S2C_MESSAGE 로 온것 처리)
	BOOL			ProcessPartyMessage( BYTE byType, char* p);
    /// 파티 메시지를 처리한다. (S2C_MESSAGEV 로 온것 처리)
	BOOL			ProcessPartyMessageV( BYTE byType, char* p);

    /***********************************************************************************************************************
    * 
    * 기타
    *
    ***********************************************************************************************************************/

    /// 파티원이 있는지 조사한다.
	BOOL			IsParty();

    /// 입력 이름이 파티원인지 체크한다.
	BOOL			Chk_PartyMember( char* szName);
    /// 파티창을 로드한다. ( 아마 로드시 갱신 할 듯 싶다. )
	void			OnChangeCount();

}

namespace KGuildSystem
{
	class CGuildInfo
	{
	public:
		CGuildInfo()
		{
			m_byPenaltyLevel = m_nPoint = m_nExp = m_nMoney = 0;
			m_nSubLeaderAble = m_nCenturionAble = 0;
			m_nTenAble = m_nRegularAble = m_nTempAble = 0;
			m_nAllianceDate = 0;
			m_dwGuildflag = 0;
			m_bAlliance = FALSE;
			m_strGuildName.clear();

			for ( int i = 0; i < 6; ++i )
			{
				m_strClass[ i ].clear();
			}

			m_strGuildNotice.clear();

		}	
	

		void SetClass( BYTE byVersion, BYTE byClass, LPCTSTR lpStr)
		{
			if( byVersion == 0)
			{		
				if( byClass == 0) m_strClass[byClass] = KMsg::Get( 470);
				else if( byClass == 1) m_strClass[byClass] = KMsg::Get( 471);
				else if( byClass == 2) m_strClass[byClass] = KMsg::Get( 472);
				else if( byClass == 3) m_strClass[byClass] = KMsg::Get( 473);
				else if( byClass == 4) m_strClass[byClass] = KMsg::Get( 474);
				else if( byClass == 5) m_strClass[byClass] = KMsg::Get( 475);
			}
			else 
			{
				m_strClass[byClass] = lpStr;
			}
		}
	public:
		BYTE m_byPenaltyLevel;			// 길드 레벨
		int	m_nPoint;					// 공헌도
		int m_nExp;						// 경험치
		int m_nMoney;					// 총수입금
		int	m_nMemberNumber;			// 총인원

		int	m_nSubLeaderAble;			// 부군주(권한위임 셋팅)
		int m_nCenturionAble;			// 백부장
		int m_nTenAble;					// 십부장
		int	m_nRegularAble;				// 정식
		int m_nTempAble;				// 임시

		int m_nAllianceDate;			// 동맹날짜
		BOOL m_bAlliance;				// 동맹여부

		DWORD m_dwGuildflag;			// 부 깃발정보
		
		std::string m_strGuildName;
		std::string m_strClass[6];
		std::string m_strGuildNotice;

	};	

	class CGuildMember
	{
	public:
		CGuildMember()
		{
			m_strName = "";
			m_byClass = 0;
			m_byLevel = 0;
			m_bSel = 0;
		}
	public:
		std::string m_strName;
		BYTE		m_byClass;
		BYTE		m_byLevel;
		BOOL		m_bSel;
	};

	class CGuildAlliance
	{
	public:
		CGuildAlliance()
		{
			m_strGuildName = "";
			m_strMasterName = "";
			m_nGID = 0;			
		}
	public:
		std::string m_strGuildName;
		std::string m_strMasterName;

		int m_nGID;
	};

	typedef std::vector< CGuildMember> v_GuildMember;
	typedef std::vector< CGuildAlliance> v_GuildAlliance;
	typedef std::vector< int> v_GuildWarGID;
	extern v_GuildMember m_GuildMember;
	extern v_GuildMember m_GuildMemberTemp;
	extern v_GuildAlliance m_GuildAlliance;
	extern v_GuildWarGID m_GuildWarGID;

	extern CGuildInfo m_GuildInfo;
	extern BOOL		  m_bIsGuild;
	
	char* SetAdminGuildInfo( char* p);
	char* SetBasicGuildInfo( char* p);
	char* InsertGuildMember( char* p);
	char* Conflux_InGuild( char* p);
	char* ClassChange_InGuild( char* p);
	char* Banish_InGuild( char* p);
	char* Secession_InGuild( char* p);
	void Secession_IsMe_InGuild();
	char* TitleChange_InGuild( char* p);
	char* Connect_InGuild( char* p);
	char* DisConnect_InGuild( char* p);
	char* LevelUp_InGuild( char* p);
	char* SetGuildNotice( char* p);
	void Sort_InGuildMember( BYTE byType);
	void SetMemberNumber();
	void GuildDissolution();
	char* GetMyGuildClass();
	char* AddGuildWarGID( char* p);
	char* InsertAllianceGuild( char* p);
	char* AddAllianceGuild( char* p);
	char* ChangeGuildName( char*p);
	void AllianceGuild_Clear();
	BOOL Chk_GuildMember( char* szName);
	int  Chk_GuildMember_Case( char* szName, BYTE byClass);
	BOOL Chk_AllianceGuildMember( char* szName);
	BOOL Chk_AllianceGuildMember_ID( int nGID);
	BOOL Chk_GuildWarGID( int nGID);
	DWORD Get_GuildFlagInfo();
	int Get_GuildMemberClass( char* szName);
	BOOL SetSelect_GuildMember( LPCTSTR pName);
	void SetSelectAll_GuildMember( BOOL bFlag);	
	BOOL Chk_GuildSort_Level( CGuildMember s, CGuildMember e);
	BOOL Chk_GuildSort_Class( CGuildMember s, CGuildMember e);
	BOOL Chk_GuildSort_Login( CGuildMember s, CGuildMember e);
	
	void LinkPage( POINT pt, int nIndex);	
}

namespace KMasterSystem
{
	class CMasterList
	{
	public:
		CMasterList(){
			m_strName = "";
			m_nPID = 0;
			m_byType = 0;
			m_byConnect = 0;
			m_byJob = 0;
			m_byLevel = 0;
		}
		~CMasterList() {}

		std::string m_strName;
		int			m_nPID;
		BYTE		m_byConnect;
		BYTE		m_byType;
		BYTE		m_byJob;
		BYTE		m_byLevel;
	};

	typedef std::vector< CMasterList> v_MasterList;
	extern v_MasterList m_MasterList;
	extern v_MasterList m_MasterListTemp;

	extern std::string m_strMaterNoticeA;
	extern std::string m_strMaterNoticeB;

	char* Insert_MasterList( char* p);
	BOOL Chk_MasterList_ID( int nPID);
	BOOL Chk_MasterList_Name( char* szName);
	BOOL Chk_MasterList_Type( BYTE byType);
	int Find_MasterList_PID( char* szName);
	void Sort_InMasterMember( BYTE byType);
	CMasterList* Find_MasterMember( char* szName);
	char* SetMasterNotice( char* p);
	void Delete_MasterMember( char* szName);
	int Get_MasterMemberCount();
	void GetMasterList();

	void LinkPage( POINT pt, int nIndex);
}

namespace KMiniMapSystem
{
	void InitMiniMap();
	void InitMiniMapEX( LPCTSTR lpMapName);
	void MiniMapTexturClear();
	void MiniMapEXTexturClear();
	void DrawMiniMap( RECT rcViewr, int x, int y, BYTE byZoom);
	void SetMiniMapInfo( LPCTSTR lpMapName);

	extern std::string m_strMapName;
	extern int m_nSizeX;
	extern int m_nSizeY;
	extern int m_nTileWidht;
	extern int m_nTileHeight;
	extern int m_nMap_left;
	extern int m_nMap_bottom;
	extern int m_nCorrection;
	extern BOOL m_bDungeon;
}

namespace KWorldMapSystem
{
	void InitWorldMap();
	void WorldMapTexturClear();
	void DrawWorldMap();
	
	extern CTexture*	m_pTexture;

	extern int nX;
	extern int nY;
}

namespace KChattingSystem
{
	class CListString // : public CListElement
	{
	public:
		enum { MAXLEN = 255};

		CListString( LPCTSTR pString, int nColor) 
			: m_nColor( nColor)
		{
			strncpy( m_vString, pString, MAXLEN);
			m_vString[ MAXLEN] = '\0';
		}

		char* GetText() { return m_vString;}
		int GetColor() { return m_nColor;}

	private:
		char m_vString[ MAXLEN + 1];
		int m_nColor;
	};

	enum
	{
		MAX_CHATTING_OPTION = 48,
		MAX_MESSAGE_OPTION = 9,
		CHATTING_TYPE_COUNT = 6,
		CHATTING_TYPE_NUM = 8
	};
	typedef struct {
		char*	name;
		bool	check;
	} t_table;

	void LoadSetting();
	void DefaultSetting( BYTE byType);
	BOOL AddLine( int nPage, int offset, LPCSTR pChatting, int nColor);
	void GetLastLine( int nPage, LPCTSTR &szText, int &nColor);
	int  GetLineCount( int nPage);
	void AddChattingString( int nPage);
	void AddMessage( LPCSTR pChatting, int nColor);
	void AddMessageString();
	void GetLastLine_Msg( LPCTSTR &szText, int &nColor);

	void ChattingClear();
	void MessageClear();

	extern t_table	m_vTable[MAX_CHATTING_OPTION];
	extern t_table	m_vMessageTable[MAX_MESSAGE_OPTION];

	extern t_table	m_vTable_default[MAX_CHATTING_OPTION];
	extern t_table	m_vMessageTable_default[MAX_MESSAGE_OPTION];

	typedef std::vector< CListString> t_chattinglist;
	extern t_chattinglist m_chattinglist[CHATTING_TYPE_COUNT];	
	extern t_chattinglist m_Messagelist;

}

//!  칼 버프 관리 시스템 
//!  KAL BUFF STATE SYSTEM
namespace KBStateSystem
{
	enum
	{		
		CHARINFO = 0,   // 캐릭터 정보용!!! (단축키 c를 누르면 아랫쪽 영역)
		SCREEN = 1      // 스크린 표시용!!! (스크린표시)
	};


/*
#ifndef DEF_S34_DIOB_080424
	enum
	{
        CBS_BUFF_INDEX_HAPPY_ALLSTATE       = 194,          // 해피 타임 버프 - 올텟
        CBS_BUFF_INDEX_HAPPY_HPUP           = 189,          // 해피 타임 버프 - 체업
        CBS_BUFF_INDEX_HAPPY_STRINTUP       = 186,          // 해피 타임 버프 - 공격1
        CBS_BUFF_INDEX_HAPPY_FATALNHIT      = 188,          // 해피 타임 버프 - 명크
	};

	enum
	{
		CBS_BUFF_SVR_INDEX_HAPPY_POWER_UP       = 171,      // 해피 타임 버프 - 공격2
		CBS_BUFF_SVR_INDEX_HAPPY_MOVESPEED      = 172,      // 해피 타임 버프 - 이속업
		CBS_BUFF_SVR_INDEX_HAPPY_DEFENSE        = 173,      // 해피 타임 버프 - 방업
		CBS_BUFF_SVR_INDEX_HAPPY_DROPUP         = 174,      // 해피 타임 버프 - 드롭업
	};
#endif
*/

	/**
	 * 기본 버프 정보 클래스
	 *
	 * \date 2008-05-18
	 * \write 
	 * \author oen
	 */
	class CBStateInfo
	{
		public:
			CBStateInfo()
			{
				m_n64BState = 0;
				m_n64Time = 0;
				m_byType = 0;
				m_bMsg_ChageMode = 0;
			}

			__int64	m_n64BState;
			__int64	m_n64Time;
			BYTE	m_byType;
			BYTE	m_bMsg_ChageMode;
	};


    //!  캐릭터 버프 정보 묶음 변수 타입
	typedef std::vector< CBStateInfo> t_BStateInfo;

    //!  공유 변수
	extern t_BStateInfo m_BStateInfo;

    //!  버프 관리 함수들
	void Insert_BState(__int64 n64BState, int sec);
	void Delete_BState(__int64 n64BState);
	int GetBuffIndex( __int64 n64BState, BYTE byGetType=0, __int64 extension_ = 0);
	BOOL Chk_BState( __int64 n64BState);
	__int64 GetTime_BState( __int64 n64BState);



	/**
	 *  CBS 버프의 타입을 얻어 온다.
	 * \param n64BState 타입을 얻을 버프 상태값
	 * \return 해당 타입 0 : 시간을 나타내는 타입, 1 : 횟수를 나타내는 타입
	 */
	BYTE GetType_BState( __int64 n64BState);	


    /**
     *  인덱스를 통해 강제로 버프의 시간을 설정해 줄수 있다.
     *
     * \date 2008-04-30
     * \author oen
     * \param nBuffIndex_ 버프 인덱스
     * \param extension_ 서버에서 넘겨준 시간
     * \return 실제 출력할 시간
     */
    __int64 GetTime2BuffIndex(int nBuffIndex_, __int64 extension_);

    int GetBuffMsg(int nBuffIndex_);


	// sea 20061226 자객 시스템 디 버프 ( 메세지를 단계별루 다르게 뿌리기 위해서 ) 
	void Set_MsgChangeMode( __int64 n64BState, int sec, int nCount);	
	BYTE Get_MsgChangeMode( __int64 n64BState);	

}

namespace KSavePosSystem // 위치 저장 // 관련 검색어( saveposition, View_SavePosition, C2S_SETMYTELPT )
{
	enum
	{
        MAX_LIST = 10 // 위치 저장 개수 제한
	};

	class CSavePos
	{
		public:	
			int			m_nIndex;
			std::string m_strName;
	};

	typedef std::vector< CSavePos> t_SavePos;
	extern t_SavePos	m_SavePos;
	extern std::string	m_strTempName;

	char* Insert_SavePos( char *p);
	char* Add_SavePos( char *p);
	void Delete_SavePos( LPCTSTR pName);

	void ChangeName_SavePos( LPCTSTR pName);
	void SetSelIndex_SavePos( LPCTSTR pName);
	BOOL ChkName_SavePos( LPCTSTR pName);
}

namespace KWeaponUpgradeSystem
{
	enum
	{
		LEVEL_COUNT = 20,
		ITEM_LEVEL_COUNT = 21,
		WEAPONENCHANTLEVEL_COUNT = 20,
		DEFENSECHANTLEVEL_COUNT = 10,		
	};

	typedef struct {
		BYTE	byLevel;
		BYTE	byNum;
	} t_table;

	extern int m_nSuccessPer[LEVEL_COUNT];
	extern int m_nPerToCorrectionNum[LEVEL_COUNT];
	extern int m_nActivityPer[LEVEL_COUNT];
	extern int m_nGradeAddPer[LEVEL_COUNT];

	extern t_table	m_vCor_WeaponLevel_Table[ITEM_LEVEL_COUNT];
	extern t_table	m_vCor_WeaponEnchantLevel_Table[WEAPONENCHANTLEVEL_COUNT];
	extern t_table	m_vCor_DefenseLevel_Table[ITEM_LEVEL_COUNT];
	extern t_table	m_vCor_DefenseEnchantLevel_Table[DEFENSECHANTLEVEL_COUNT];
	extern t_table	m_vCor_ShieldLevel_Table[ITEM_LEVEL_COUNT];

	void Init();
	int GetSuccessPer( BYTE byLevel);
	int GetPerToCorrectionNum( BYTE byLevel);
	int GetActivityPer( BYTE byLevel);
	int GetGradeAddPer( BYTE byLevel);
	int GetCorrectionNum( KMacro::CItem* pItem, CItemInfo* pItemInfo);
}

namespace KFriendSystem
{
	class CFriendInfo
	{
		public:
			CFriendInfo()
			{
				m_strName = "";
				m_nPID=-1;
				m_bSel = FALSE;
				m_byState = 0;

			}

			std::string m_strName;
			int			m_nPID;
			BOOL		m_bSel;
			BYTE		m_byState;

	};

	typedef std::vector< CFriendInfo> t_FriendInfo;
	extern t_FriendInfo	m_FriendList;

	char* Insert_Friend( char* p);
	char* Add_Friend( char* p);
	char* Del_Friend( char* p);
	char* RefreshList_Friend( char* p);	
	BOOL Chk_Friend( LPCTSTR pName);
	BOOL SetSelect_Friend( LPCTSTR pName);
	void SetSelectAll_Friend( BOOL bFlag);
	int  Get_ListSize_Friend();
	int Get_FriendPID( LPCTSTR pName);
}

namespace KMailSystem
{
	enum TypeColor
	{
		TYPECOLOR00	= RGB( 110, 90, 230),
		TYPECOLOR01	= RGB( 50, 210, 50),
		TYPECOLOR02	= RGB( 210, 0, 0),
		TYPECOLOR03	= RGB( 210, 210, 0),
		TYPECOLOR04	= RGB( 255, 130, 60),
	};

	class CMailinfo 
	{
		public:
			CMailinfo()
			{
				m_byType =0;
				m_strSName ="";
				m_strRName ="";
				m_dwSendTime =0;
				m_dwDelTime =0;
				m_nIID =0;
				m_nPay =0;
				m_nIndex = 0;
				m_byStatus = 0;
				m_byPrity=0;
				m_nSPID=0;
				m_nRPID=0;
				m_wItemIndex=0;
				m_byPrefix=0;
				m_nNum=0;
			}
		public:
			BYTE m_byType;
			std::string m_strSName;
			std::string m_strRName;
			int m_dwSendTime;
			int m_dwDelTime;
			int m_nIID;
			int m_nPay;
			int m_nIndex;
			BYTE m_byStatus;
			BYTE m_byPrity;
			int m_nSPID;
			int m_nRPID;
			WORD m_wItemIndex;
			BYTE m_byPrefix;
			int m_nNum;
	};

	class CRecvName
	{
		public:
			CRecvName()
			{
				m_strName="";
			}
		public:
			std::string m_strName;
	};	

	typedef std::vector< CMailinfo> t_Mailinfo;
	typedef std::vector< CRecvName> t_RecvName;
	extern t_Mailinfo	m_MailList;
	extern t_Mailinfo	m_MailListTemp;
	extern t_RecvName	m_RecvNameList;
	extern BYTE			m_bySortType;
	extern BYTE			m_bySortName;
	extern BYTE			m_bySortTime;

	void ResetMailSession(int recipientId = 0);
	void ClearMailList();
	void RequestMailList();
	void SetMailList(char* payload, int size);
	char* UpdateInfo_Mail( char* p);
	char* Del_Mail( char* p);	
	void  ChangeState_Mail( int nIndex);
	void  SortMail( BYTE byType);
	BOOL  Chk_MailSort_Name( CMailinfo s, CMailinfo e);
	BOOL  Chk_MailSort_Time( CMailinfo s, CMailinfo e);
	BOOL  ChkNoReadMail();
	BOOL  ChkParcelMail( int nIndex);
	WORD  GetItemIndex( int nIndex);
	int   GetItemNum( int nIndex);
}

namespace KLoadingSystem
{
	/// 텍스처를 로딩한다.
    void InitLoadingTexture();
    /// 로딩한 텍스처를 삭제한다.
	void LoadingTextureClear();
    /// 로딩한 텍스처를 출력한다.
	void DrawLoadingTexture();

	extern CTexture*	m_pTexture_BG;				//@ 로딩 텍스처
	extern CTexture*	m_pTexture_Text;
}

namespace ReactBattleSystem
{
	void InitReactBattle();
	void SetTarget( int nID);
	void SetTarget();
	void TargetUnLock();
	void SetReactBattle( BYTE byFlag);

	extern BOOL m_bLock;
	extern BYTE m_byStart;	
	extern int  m_nTickCount;
}

namespace CharSelSystem
{
	enum { MAXCOUNT = 5};

	typedef struct
	{
		std::string name;
		int nPID;
		BYTE byJob;
        BYTE byStr;
        BYTE byHth;
        BYTE byInt;
        BYTE byWis;
        BYTE byDex;

		BYTE byLevel;
		int	 nGID;
		BYTE byFace;
		BYTE byHair;


	} t_info;

	extern t_info m_vInfo[ MAXCOUNT];
	extern int m_nCount;
	extern BOOL m_bLogin;

	char* ProcessPacket( char* p);	
}

namespace CharDelSystem {
	enum { MAX_COUNT = 5};

	typedef struct {
		std::string name;
		int nPID;
		BYTE byLevel;
		BYTE byJob;
		BYTE byRemainDays;
	} deletedCharInfo_t;

	extern deletedCharInfo_t	m_deletedCharInfo[MAX_COUNT];
	extern int					m_numDeletedCharInfo;

	char *ProcessPacket(char* p);
}

namespace KBoxMonsterSystem
{
	extern int m_nPID;
	extern BOOL m_bUse;

	int Get_BoxPID();
	BOOL IsUseBox();		
	void Set_UseBox( int nPID);
}

// sea 2006-01-09----------------------------------------------------------------------------------
// 공성포 추가
namespace KSiegeGunSystem
{
	extern int m_nPID;
	extern BOOL m_bUse;

	int Get_SiegeGunPID();
	BOOL IsUseSiegeGun();		
	void Set_UseSiegeGun( int nPID);
}

namespace KCommaSeting
{
	char* Set( INT64 n64Number);
}

namespace KGameSystemChk
{
	enum SystemKey
	{
		GUILD			= 0x00000001,
		PVP				= 0x00000002,
		PK				= 0x00000004,
		CUTEXPHALF		= 0x00000008,
		FISH			= 0x00000010,
		STALL			= 0x00000020,
		ENCHANT			= 0x00000040,
		FRIEND			= 0x00000080,
		MASTER			= 0x00000100,
		TRANSFORM		= 0x00000200,
		CASTLE			= 0x00000400,
		FLAG			= 0x00000800,
		EXPLOSIVE_BLOW  = 0x00001000,
		SAVEPOSTION		= 0x00002000
	};

	extern int m_nSystemKey;
	extern BYTE m_byVer;
	void InitSystemKey();
	BOOL ChkSystemKey( int nKey);
}

namespace KSkillChkSystem
{
	char* ReadSkillPacket( char* p);

	BOOL ChkReviveSkill( int nJob, BYTE bySkill);
}

namespace KWorldEffectSystem
{
	extern BYTE m_byState;

	char* SetStateKey( char* p);
	void  ChkStateKey( BYTE byKey, BYTE byMsg);
}

namespace KFileLogSystem
{
	extern FILE* fp;
	extern BOOL bStart;
	void BeginFileLog();
	void EndFileLog();
	void WriteFileLog( char* p);
}

namespace KNoticeSystem
{
	extern BOOL m_bShowNotice;
	extern int  m_nVer;

	void ReadNoticeVer();
	BOOL ChkShowNotice();
	void OpenNoticeWindow();
}

namespace KDebugingSystem
{
	extern BOOL m_bShowMonsterName;
	void SetShowMonsterName();
	void ChkShowMonsterName( CGameTarget* pTarget);


}

namespace KMyBillingInfo
{
	extern int m_nDay;
	extern int m_nHour;
	extern int m_nMin;

	extern BYTE m_byType;
}

#endif //__KGAMESYSEX_H__INCLUDED_
