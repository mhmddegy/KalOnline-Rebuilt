
#include "..\GroupSystem\CGroupMgr.h"

using namespace GroupSystem;

/**
 *	공격대 뷰 스크립트 클래스 ( army_list_raiders.txt )
 *	
 * \date 2009-02-26
 * \developer oen 
 */
class View_ARMY_LIST_RAIDERS
    : public KHyperView
{
public:

    class CList;
    class CEdit;    

    /// 대원 정보 구조체
    struct MEMBER_INFO
    {
        int nId;				//@ 타켓 id
		LPCSTR strName;			//@ 타켓 닉네임
		byte btClass;			//@ 타켓 클래스
		byte btLevel;			//@ 타켓 레벨
        WORD wCurHp;			//@ 타켓 현재 피
        WORD wMaxHp;			//@ 타켓 최대 피
		byte btMemberIndex;		//@ 타켓 파티 내 멤버 순번
		byte btPartyIndex;		//@ 타켓 파티 인덱스      
        byte btRaiderIndex;     //@ 타켓 공대 인덱스
        byte btTeamIndex;       //@ 타켓 팀 인덱스
    };

    /// 서버 팀과 교환시 보내는 구조체!!!
    /// 이 값이 변경된다면 반드시 서버팀에 알려 같이 변경 해야 한다
    struct TempHuntGroupIndex
    {	
        int nId;
        int m_nPrivateIdx;
        int m_nPartyIdx;
        int m_nPlatoonIdx;

        TempHuntGroupIndex()
        {
            nId = 0;
            m_nPrivateIdx = 0;
            m_nPartyIdx = 0;
            m_nPlatoonIdx = 0;
        }
    };

    /// 공격대원 정보 상수
    enum
    {
        PARTY1,         //@ 1파티
        PARTY2,         //@ 2파티
        PARTY3,         //@ 3파티

        PARTY_QUANTITY,
    };

    /// 관리 메시지 박스 타입
    enum
    {
        CHAR_INVITE,    //@ 개인 초대
        PARTY_INVITE,   //@ 파티 초대
        POS_CHANGE,     //@ 위치 이동
        BANISH,         //@ 추방
        SECEDE,         //@ 탈퇴
        DISJOINT,       //@ 해체

        QUANTITY,
    };

    /// 정보 출력 플래그
    enum
    {
        FLAG_MEMBER_INDEX    = 0x00000001,
        FLAG_PARTY_INDEX     = 0x00000002,
        FLAG_RAIDER_INDEX    = 0x00000004,
    };

    /// 메시지 넘버 관리
    enum
    {
        RAIDER_MSG_ALREADY_RAIDER                   = 2044, // 공대 생성 - 이미 공대원일 경우
        RAIDER_MSG_NOT_FULL_RAIDER                  = 2046, // 공대 생성 - 파티원이 부족할 경우 처리
        RAIDER_MSG_NOT_FULL_POSTION                 = 2048, // 공대 생성 - 파티가 모두가 제탑 10층에 위치 하지 않을 때
        RAIDER_MSG_SUCCESS_RAIDER_MAKE              = 2050, // 공대 생성 - 공대로 전환 성공시

        RAIDER_MSG_INVATE_PARTY_OTHER_RAIDER        = 2052, // 파티 초대 - 이미 다른 공격대 일 경우
        RAIDER_MSG_INVATE_PARTY_NOT_FULL_MEMBER     = 2053, // 파티 초대 - 초대할 파티가 파티원이 부족할 경우 처리
        RAIDER_MSG_INVATE_PARTY_NOT_FULL_POSTION    = 2054, // 파티 초대 - 초대할 파티가 제탑 10층에 위치 하지 않을 때
        RAIDER_MSG_INVATE_PARTY_FULL_PARTY          = 2055, // 파티 초대 - 공격대에 자리는 있는가?
        RAIDER_MSG_INVATE_PARTY_NOT_LEADER          = 2056, // 파티 초대 - 파티장이 아닙니다.
        RAIDER_MSG_INVATE_PARTY_NOT_EXIST           = 2057, // 파티 초대 - 파티 초대가 아닐 경우
        RAIDER_MSG_INVATE_PARTY_SEND                = 2058, // 파티 초대 - 초대 메시지를 전송 하였습니다.
        RAIDER_MSG_INVATE_PARTY_SUCCESS             = 2059, // 파티 초대 - 초대에 합류하였습니다.    ( 초청자 )
        RAIDER_MSG_INVATE_PARTY_REJECT              = 2060, // 파티 초대 - 초대에 거절하였습니다.    ( 초청자 )
        RAIDER_MSG_INVATE_PARTY_OK                  = 2061, // 파티 초대 - 공격대로 합류 하였습니다. ( 당사자 )
        RAIDER_MSG_INVATE_PARTY                     = 2062, // 파티 초대 - 초대에 응하시겠습니까?    ( 당사자 )

        RAIDER_MSG_INVATE_MEMBER_OTHER_PARTY        = 2063, // 개인 초대 - 이미 다른 파티 일 경우
        RAIDER_MSG_INVATE_MEMBER_NOT_POSTION        = 2064, // 개인 초대 - 제탑 10층에 위치 하지 않을 때
        RAIDER_MSG_INVATE_MEMBER_FULL_PARTY         = 2065, // 개인 초대 - 추가 하려는 공대 파티가 풀 파티
        RAIDER_MSG_INVATE_MEMBER_SEND               = 2066, // 개인 초대 - 초대 메시지를 전송 하였습니다.
        RAIDER_MSG_INVATE_MEMBER_SUCCESS            = 2067, // 개인 초대 - 초대에 합류하였습니다.    ( 초청자 )
        RAIDER_MSG_INVATE_MEMBER_REJECT             = 2068, // 개인 초대 - 초대에 거절하였습니다.    ( 초청자 )
        RAIDER_MSG_INVATE_MEMBER_OK                 = 2069, // 개인 초대 - 공격대로 합류 하였습니다. ( 당사자 )
        RAIDER_MSG_INVATE_MEMBER                    = 2070, // 개인 초대 - 초대에 응하시겠습니까?    ( 당사자 )
        
        RAIDER_MSG_COMMON_FAIL                      = 2071, // 공통      - 초대 권한이 없습니다.
        RAIDER_MSG_COMMON_LEADER                    = 2072, // 공통      - 공대장이 되었습니다.
        RAIDER_MSG_COMMON_EVENT                     = 2073, // 공통      - 전장 중일 때 신청 불가
        RAIDER_MSG_COMMON_ASSASSIN                  = 2074, // 공통      - 자객 상태에서는 다른 사람에게 신청 불가
        RAIDER_MSG_COMMON_U_ASSASSIN                = 2075, // 공통      - 상대가 자객 상태
        RAIDER_MSG_COMMON_PVP                       = 2076, // 공통      - 대결 상태에서 신청 불가

        RAIDER_MSG_SWAP_EMPTY                       = 2077, // 위치 이동 - 아무것도 선택 안했을 때
        RAIDER_MSG_SWAP_3_SELECTION                 = 2078, // 위치 이동 - 0개 이상 2개가 아닐 때 ( 1:1만 지원 합니다. )
        RAIDER_MSG_SWAP_SAME_PARTY                  = 2079, // 위치 이동 - 동일 파티 ( 이런일은 없겠지만 혹시라도 해커에 대비해서 씀 )
        RAIDER_MSG_SWAP_EMPTY_2_SELECTION           = 2079, // 위치 이동 - 동일 파티 ( 이런일은 없겠지만 혹시라도 해커에 대비해서 씀 )

        RAIDER_MSG_SECEDE_SUCCESS                   = 2080, // 탈퇴      - 탈퇴 성공
        RAIDER_MSG_SECEDE_NOT_PERMISSION_LEADER     = 2081, // 탈퇴      - 대장은 탈퇴 할 수 없다.
        RAIDER_MSG_SECEDE_COMFIRM                   = 2082, // 탈퇴      - 정말 탈퇴 하시겠습니까?
		RAIDER_MSG_SECEDE_OK						= 2138, // 탈퇴      - 누가누가 탈퇴 하였습니다.

        RAIDER_MSG_DISJOINT_SUCCESS                 = 2083, // 해체      - 해체 성공
        RAIDER_MSG_DISJOINT_NOT_LEADER              = 2084, // 해체      - 대장이 아니다.
        RAIDER_MSG_DISJOINT_COMFIRM                 = 2085, // 해체      - 정말 해체 하시겠습니까?

        RAIDER_MSG_BANISH_SUCCESS                   = 2086, // 추방      - 추방 성공
        RAIDER_MSG_BANISH_COMFIRM                   = 2087, // 추방      - 정말 추방 하시겠습니까?
        RAIDER_MSG_BANISH_EMPTY                     = 2088, // 추방      - 추방자를 선택해 주십시오
        RAIDER_MSG_BANISH_ONLY_ONE                  = 2089, // 추방      - 추방자를 1명만 선택해 주십시오
        RAIDER_MSG_BANISH_U_OK                      = 2090, // 추방      - 추방 되었습니다. ( 당사자 )
        RAIDER_MSG_BANISH_NOT_PERMISSION            = 2091, // 추방      - 권한이 없습니다.
        RAIDER_MSG_BANISH_CAPTAIN                   = 2148, // 추방      - 대장은 추방 할 수 없습니다.
    };

    View_ARMY_LIST_RAIDERS() { OnCreate();}
    ~View_ARMY_LIST_RAIDERS() { OnDelete();}
    static KHyperView* CreateObject() { return new View_ARMY_LIST_RAIDERS(); }

    /// 초기화
    void OnInit();

    /// 상태를 갱신한다. ( 화면 갱신 )
    virtual void UpdateData();

    /// 링크 처리
    void OnLink(LPCSTR szName, lisp::var varParameter);

    /// mboxex 콜백함수
    static void MBoxExCallBack(int nActType, bool nResult, char* pCaller);

    /// 해당 인덱스의 파티원 정보를 얻는다.
    static PARTY_ELEMENT* getPartyMemberInfo(int nRaiderIndex, int nPartyIndex, int nPartyMember);

    /// 상태에 따른 처리
    void SetBtn();

    //---------------------------------------------------------------------------------
    // 외부 인터페이스
    //---------------------------------------------------------------------------------
    void OnPosChange();         // 이동
    static void OnBanish();     // 추방
    static void OnSecede();     // 탈퇴
    static void OnDisjoint();   // 해체

    //---------------------------------------------------------------------------------
    // 정적 외부 인터페이스
    //---------------------------------------------------------------------------------

    /// 결과 메시지 처리
    static char* OnMessage(char* p, int nMsg);
    static char* OnMessageV(char* p, int nMsg);
    static char* OnMessageEx(char* p, int nMsg);


    /// 공대 생성 요청 처리
    static void OnSendCreateRaiders();
	/// 공대 생성 후 처리
	static void OnPostCreateRaider();

    /// 현재 저장된 id를 리턴한다.
    static int getID(int nIndex);
    /// 현재 저장된 id를 리턴한다.
    static void setID(int nIndex, int nCharID);

	/// 패킷을 통해 파티원을 얻는다.
	static char* GetMemberInfo(char* pPacket, MEMBER_INFO* pRaiderInfo, DWORD dwFlags = FLAG_MEMBER_INDEX | FLAG_PARTY_INDEX);
	/// 멤버를 설정한다.
	static void SetMemberInfo(MEMBER_INFO* pRaiderInfo);

    /// 해당 멤버를 교체한다.
    static void SwapMember(TempHuntGroupIndex* p1, TempHuntGroupIndex* p2, int nType);

    /**
    *  매 프레임 호출된다.
    *  (영역 갱신 페인트(아래 페인트 함수)는 영역이 무효화 될때 호출되지만
    *  이 페인트 함수는 매 프레임 호출된다. rander라 생각하면 이해하기 쉬을것이다.
    * \date 2008-04-10
    */
    void OnPaint();

protected:

    /// 추가
    void Add(int nParty, MEMBER_INFO& rhPartInfo);
    /// 추방
    void Banish(int nParty, MEMBER_INFO& rhPartInfo);

    /**
     *	현재 선택된 리스트의 텍스트를 얻는다.
     * \param str 선택된 요소를 담을 그릇! ( 반드시 리스트 갯수 만큼의 배열을 요구한다. )
     * \param nSize 하나의 요소 크기
     * \param nOutSize 선택된 갯수
     * \param nOutPartyIndex 
     * \param nOutPartyMemeberIndex 
     * \return 선택 여부 
     */
    bool GetText(char OUT str[][MAX_PATH], int nSize, int& OUT nOutSize, int* OUT nOutPartyIndex, int* OUT nOutPartyMemeberIndex);

private:
    
    static int m_nFocusID[2]; //@ 현재 선택된 포커스 id
    CList* m_pList[MAX_RAIDER_ELEMENT];     //@ 파티 리스트
};

/**
 *	공격대에서 개인 추가 스크립트 클래스 ( army_add_char_raiders.txt )
 *	
 * \date 2009-02-26
 * \developer oen 
 */
class View_ARMY_ADD_CHAR_RAIDERS
    : public KHyperView
{
public:

    class CCheckButton;

    View_ARMY_ADD_CHAR_RAIDERS() { OnCreate();}
    ~View_ARMY_ADD_CHAR_RAIDERS() { OnDelete();}
    static KHyperView* CreateObject() { return new View_ARMY_ADD_CHAR_RAIDERS(); }
    
    /// 초기화
    void OnInit();

    /// OK 버튼 처리
    void OnOK();

    /// 상태를 갱신한다.
    void OnUpdateBtn();

    /// 렌더
    virtual void OnPaint();

    /// 포커스를 찾는다.
    void OnFocus();

private:

    int nFocusBtn;              //@ 현재 버튼 포커스
    int nOldFocusBtn;           //@ 이전 버튼 포커스
    
    CCheckButton* m_pBtn[View_ARMY_LIST_RAIDERS::PARTY_QUANTITY];   //@ 파티 체크 버튼
};

/**
 *	공격대에서 파티 추가 스크립트 클래스 ( army_add_party_raiders.txt )
 *	
 * \date 2009-02-26
 * \developer oen 
 */
class View_ARMY_ADD_PARTY_RAIDERS
    : public View_ARMY_ADD_CHAR_RAIDERS
{
public:

    View_ARMY_ADD_PARTY_RAIDERS() { OnCreate();}
    ~View_ARMY_ADD_PARTY_RAIDERS() { OnDelete();}
    static KHyperView* CreateObject() { return new View_ARMY_ADD_PARTY_RAIDERS(); }

    /// OK 버튼 처리
    void OnOK();
};


//--------------------------------------------------------------------------------------------------------------
//--------------------------------------------------------------------------------------------------------------


/**
 *	팀 뷰 스크립트 클래스 ( army_list_team.txt )
 *	
 * \date 2009-02-26
 * \developer oen 
 */
class View_ARMY_LIST_TEAM
    : public KHyperView
{
public:

    class CList;
    class CEdit;

    /// 팀원 정보 상수
    enum
    {
        TEAM1,          //@ 1팀
        TEAM2,          //@ 2팀
        TEAM3,          //@ 3팀
        TEAM4,          //@ 4팀
        TEAM5,          //@ 5팀

        TEAM_QUANTITY,
    };

    /// 관리 메시지 박스 타입
    enum
    {
        CHAR_INVITE,    //@ 개인 초대
        RAIDER_INVITE,  //@ 공대 초대
        POS_CHANGE,     //@ 위치 이동
        BANISH,         //@ 추방
        SECEDE,         //@ 탈퇴
        DISJOINT,       //@ 해체

        QUANTITY,
    };

    /// 메시지 넘버 관리
    enum
    {
        TEAM_MSG_ALREADY_TEAM                       = 2045, // 팀   생성 - 이미 팀 일 경우 처리
		TEAM_MSG_NOT_RAIDER							= 2137, // 팀   생성 - 공대 자체가 없을 때
        TEAM_MSG_NOT_FULL_RAIDER                    = 2047, // 팀   생성 - 공대원이 부족할 경우 처리
        TEAM_MSG_NOT_FULL_POSTION                   = 2049, // 팀   생성 - 팀 모두가 제탑 10층에 위치 하지 않을 때
        TEAM_MSG_SUCCESS_TEAM_MAKE                  = 2051, // 팀   생성 - 팀으로 전환 성공시

        TEAM_MSG_INVATE_RAIDER_OTHER_RAIDER         = 2105, // 공격대초대- 이미 다른 공격대 일 경우
        TEAM_MSG_INVATE_RAIDER_NOT_FULL_MEMBER      = 2106, // 공격대초대- 초대할 공대의 공대원이 부족할 경우 처리
        TEAM_MSG_INVATE_RAIDER_NOT_FULL_POSTION     = 2107, // 공격대초대- 초대할 파티가 제탑 10층에 위치 하지 않을 때
        TEAM_MSG_INVATE_RAIDER_FULL_PARTY           = 2108, // 공격대초대- 공격대에 자리는 있는가?
        TEAM_MSG_INVATE_RAIDER_NOT_LEADER           = 2109, // 공격대초대- 파티장이 아닙니다.
        TEAM_MSG_INVATE_RAIDER_NOT_EXIST            = 2110, // 공격대초대- 파티 초대가 아닐 경우
        TEAM_MSG_INVATE_RAIDER_SEND                 = 2111, // 공격대초대- 초대 메시지를 전송 하였습니다.
        TEAM_MSG_INVATE_RAIDER_SUCCESS              = 2112, // 공격대초대- 초대에 합류하였습니다.    ( 초청자 )
        TEAM_MSG_INVATE_RAIDER_REJECT               = 2113, // 공격대초대- 초대에 거절하였습니다.    ( 초청자 )
        TEAM_MSG_INVATE_RAIDER_OK                   = 2114, // 공격대초대- 공격대로 합류 하였습니다. ( 당사자 )
        TEAM_MSG_INVATE_RAIDER                      = 2115, // 공격대초대- 초대에 응하시겠습니까?    ( 당사자 )

        TEAM_MSG_INVATE_MEMBER_OTHER_PARTY          = 2092, // 개인 초대 - 이미 다른 파티 일 경우
        TEAM_MSG_INVATE_MEMBER_NOT_POSTION          = 2093, // 개인 초대 - 제탑 10층에 위치 하지 않을 때
        TEAM_MSG_INVATE_MEMBER_FULL_PARTY           = 2094, // 개인 초대 - 추가 하려는 공대 파티가 풀 파티
        TEAM_MSG_INVATE_MEMBER_SEND                 = 2095, // 개인 초대 - 초대 메시지를 전송 하였습니다.
        TEAM_MSG_INVATE_MEMBER_SUCCESS              = 2096, // 개인 초대 - 초대에 합류하였습니다.    ( 초청자 )
        TEAM_MSG_INVATE_MEMBER_REJECT               = 2097, // 개인 초대 - 초대에 거절하였습니다.    ( 초청자 )
        TEAM_MSG_INVATE_MEMBER_OK                   = 2098, // 개인 초대 - 팀로 합류 하였습니다.     ( 당사자 )
        TEAM_MSG_INVATE_MEMBER                      = 2099, // 개인 초대 - 초대에 응하시겠습니까?    ( 당사자 )

        TEAM_MSG_COMMON_FAIL                        = 2116, // 공통      - 초대 권한이 없습니다.
        TEAM_MSG_COMMON_LEADER                      = 2117, // 공통      - 팀장이 되었습니다.
        TEAM_MSG_COMMON_EVENT                       = 2118, // 공통      - 전장 중일 때 신청 불가
        TEAM_MSG_COMMON_ASSASSIN                    = 2119, // 공통      - 자객 상태에서는 다른 사람에게 신청 불가
        TEAM_MSG_COMMON_U_ASSASSIN                  = 2120, // 공통      - 상대가 자객 상태
        TEAM_MSG_COMMON_PVP                         = 2121, // 공통      - 대결 상태에서 신청 불가

        TEAM_MSG_SWAP_EMPTY                         = 2122, // 위치 이동 - 아무것도 선택 안했을 때
        TEAM_MSG_SWAP_3_SELECTION                   = 2123, // 위치 이동 - 3개 이상 선택시
        TEAM_MSG_SWAP_SAME_PARTY                    = 2124, // 위치 이동 - 동일 파티 ( 이런일은 없겠지만 혹시라도 해커에 대비해서 씀 )

        TEAM_MSG_SECEDE_SUCCESS                     = 2125, // 탈퇴      - 탈퇴 성공
        TEAM_MSG_SECEDE_NOT_PERMISSION_LEADER       = 2126, // 탈퇴      - 대장은 탈퇴 할 수 없다.
        TEAM_MSG_SECEDE_COMFIRM                     = 2127, // 탈퇴      - 정말 탈퇴 하시겠습니까?
		TEAM_MSG_SECEDE_OK							= 2139, // 탈퇴      - 누가누가 탈퇴 하였습니다.

        TEAM_MSG_DISJOINT_SUCCESS                   = 2128, // 해체      - 해체 성공
        TEAM_MSG_DISJOINT_NOT_LEADER                = 2129, // 해체      - 대장이 아니다.
        TEAM_MSG_DISJOINT_COMFIRM                   = 2130, // 해체      - 정말 해체 하시겠습니까?        

        TEAM_MSG_BANISH_SUCCESS                     = 2140, // 추방      - 추방 성공
        TEAM_MSG_BANISH_COMFIRM                     = 2131, // 추방      - 정말 추방 하시겠습니까?
        TEAM_MSG_BANISH_EMPTY                       = 2132, // 추방      - 추방자를 선택해 주십시오
        TEAM_MSG_BANISH_ONLY_ONE                    = 2133, // 추방      - 추방자를 1명만 선택해 주십시오
        TEAM_MSG_BANISH_U_OK                        = 2134, // 추방      - 추방 되었습니다. ( 당사자 )
        TEAM_MSG_BANISH_NOT_PERMISSION              = 2135, // 추방      - 권한이 없습니다.
        TEAM_MSG_BANISH_CAPTAIN                     = 2149, // 추방      - 대장은 추방 할 수 없습니다.

        TEAM_MSG_INVATE_PARTY_OTHER_RAIDER          = 2150, // 파티 초대 - 이미 다른 팀 일 경우
        TEAM_MSG_INVATE_PARTY_NOT_FULL_MEMBER       = 2151, // 파티 초대 - 초대할 파티가 파티원이 부족할 경우 처리
        TEAM_MSG_INVATE_PARTY_NOT_FULL_POSTION      = 2152, // 파티 초대 - 초대할 파티가 제탑 10층에 위치 하지 않을 때
        TEAM_MSG_INVATE_PARTY_FULL_PARTY            = 2153, // 파티 초대 - 팀에 자리는 있는가?
        TEAM_MSG_INVATE_PARTY_NOT_LEADER            = 2154, // 파티 초대 - 파티장이 아닙니다.
        TEAM_MSG_INVATE_PARTY_NOT_EXIST             = 2155, // 파티 초대 - 파티 초대가 아닐 경우
        TEAM_MSG_INVATE_PARTY_SEND                  = 2156, // 파티 초대 - 초대 메시지를 전송 하였습니다.
        TEAM_MSG_INVATE_PARTY_SUCCESS               = 2157, // 파티 초대 - 초대에 합류하였습니다.    ( 초청자 )
        TEAM_MSG_INVATE_PARTY_REJECT                = 2158, // 파티 초대 - 초대에 거절하였습니다.    ( 초청자 )
        TEAM_MSG_INVATE_PARTY_OK                    = 2159, // 파티 초대 - 공격대로 합류 하였습니다. ( 당사자 )
        TEAM_MSG_INVATE_PARTY                       = 2160, // 파티 초대 - 초대에 응하시겠습니까?    ( 당사자 )
    };

    View_ARMY_LIST_TEAM() { OnCreate();}
    ~View_ARMY_LIST_TEAM() { OnDelete();}
    static KHyperView* CreateObject() { return new View_ARMY_LIST_TEAM(); }

    /// 초기화
    void OnInit();

    /// 상태를 갱신한다. ( 화면 갱신 )
    virtual void UpdateData();

    /// 링크 처리
    void OnLink(LPCSTR szName, lisp::var varParameter);

    /// mboxex 콜백함수
    static void MBoxExCallBack(int nActType, bool nResult, char* pCaller);

    /// 상태에 따른 처리
    void SetBtn();

    //---------------------------------------------------------------------------------
    // 외부 인터페이스
    //---------------------------------------------------------------------------------
    void OnPosChange();         // 이동
    static void OnBanish();     // 추방
    static void OnSecede();     // 탈퇴
    static void OnDisjoint();   // 해체

    //---------------------------------------------------------------------------------
    // 정적 외부 인터페이스
    //---------------------------------------------------------------------------------

    /// 공격대대 메시지 처리
    static char* OnMessage(char* p, int nMsg);    
    static char* OnMessageV(char* p, int nMsg);
    static char* OnMessageEx(char* p, int nMsg);


    /// 팀 생성 요청 처리
    static void OnSendCreateTeam();
	/// 팀 생성 후 처리
	static void OnPostCreateTemm();

    /// 현재 저장된 id를 리턴한다.
    static int getID(int nIndex);
    /// 현재 저장된 id를 리턴한다.
    static void setID(int nIndex, int nCharID);

    void OnPaint();
    
protected:

    /**
     *	현재 선택된 리스트의 텍스트를 얻는다.
     * \param str 선택된 요소를 담을 그릇! ( 반드시 리스트 갯수 만큼의 배열을 요구한다. )
     * \param nSize 하나의 요소 크기
     * \param nOutSize 선택된 갯수
     * \param nOutPartyIndex 
     * \param nOutPartyMemeberIndex 
     * \return 선택 여부 
     */
    bool GetText(char OUT str[][MAX_PATH], int nSize, int& OUT nOutSize, int* OUT nOutRaiderIndex, int* OUT nOutPartyIndex, int* OUT nOutPartyMemeberIndex);

private:

    static int m_nFocusID[2];   //@ 현재 선택된 포커스 id
    CList* m_pList[MAX_TEAM_ELEMENT][MAX_RAIDER_ELEMENT];   //@ 파티 리스트
};

/**
 *	팀에서 개인 추가 스크립트 클래스 ( army_add_char_team.txt )
 *	
 * \date 2009-02-26
 * \developer oen 
 */
class View_ARMY_ADD_CHAR_TEAM
    : public KHyperView
{
public:

    class CCheckButton;

    View_ARMY_ADD_CHAR_TEAM() { OnCreate();}
    ~View_ARMY_ADD_CHAR_TEAM() { OnDelete();}
    static KHyperView* CreateObject() { return new View_ARMY_ADD_CHAR_TEAM(); }

    /// 초기화
    void OnInit();
    /// 파괴
    void OnDelete();

    /// 버튼 처리
    void OnOK();

    /// 상태를 갱신한다.
    void OnUpdateBtn();

    /// 렌더
    virtual void OnPaint();

    /// 포커스를 찾는다.
    void OnFocus();

private:

    int nFocusBtn;                                          //@ 현재 버튼 포커스
    int nOldFocusBtn;                                       //@ 이전 버튼 포커스

    CCheckButton* m_pBtn[View_ARMY_LIST_TEAM::TEAM_QUANTITY];   //@ 파티 체크 버튼

};

/**
 *	팀에서 공대 추가 스크립트 클래스 ( army_add_raider_team.txt )
 *	
 * \date 2009-02-26
 * \developer oen 
 */
class View_ARMY_ADD_RAIDER_TEAM
    : public KHyperView
{
public:

    class CList;

    /// 공대장 정보 구조체
    struct RAIDERS_MASTER_INFO
    {
        int nID;				//@ 공대장 id
        std::string strName;	//@ 공대장 닉네임
    };

    /// 스크립트 UI 리스트 상수
    enum
    {
        LIST_NAME,              //@ 캐릭터 이름

        LIST_QUANTITY,
    };

    View_ARMY_ADD_RAIDER_TEAM() { OnCreate();}
    ~View_ARMY_ADD_RAIDER_TEAM() { OnDelete();}
    static KHyperView* CreateObject() { return new View_ARMY_ADD_RAIDER_TEAM(); }

    /// 초기화
    void OnInit();

    /// OK 버튼 처리
    void OnOK();

    /// 공대장 리스트 패킷 처리
    char* ProcessPacket(char* p);

    //-------------------------------------------------------------------------
    // 파티원 리스트 관련
    //-------------------------------------------------------------------------

    /// 파티원 관리 함수
    void InsertPartyMasterInfo(RAIDERS_MASTER_INFO& rhinfo);
    void DeletePartyMasterInfo(LPCSTR pzName);
    void DeletePartyMasterInfo(int nID);
    RAIDERS_MASTER_INFO* GetPartyMasterInfo(int nList = LIST_NAME);

    /// 파티원 정보를 출력 한다.
    void DrawPartyMasterInfo();

    /// 파티원 정보를 갱신 한다.
    void UpdataPartyMasterInfo();

    //-------------------------------------------------------------------------
    // Element ( 요소 ) 관련
    //-------------------------------------------------------------------------

    /// 리스트 문자열 추가 설정
    void AddString(int nList, LPCTSTR pStr);

private:

    CList* m_pList[LIST_QUANTITY];                  //@ 공대장 정보 리스트
    std::vector<RAIDERS_MASTER_INFO> m_vMasterInfo; //@ 공대장 정보
};
