
/**
 *	소환 주문서 사용 스크립트 연동 클래스 (summon.txt)
 *	
 * \date 2009-02-26
 * \developer oen 
 */
class View_Summon 
    : public KHyperView
{
public:

    class CList;
    class CEdit;

    enum
    {
        MSG_TYPE_SUMMON_GUILD                   = 1755,  // 일행 소환 박스 메시지
        MSG_TYPE_SUMMON_GROUP                   = 1756,  // 부 소환 박스 메시지
        MSG_TYPE_SUMMON_RESPONSE                = 1764,  // 소환 응답 메시지
        MSG_TYPE_SUMMON_COMFIRM                 = 1765,  // 확실히 x를 소환할지 다시 묻는다. 유료템이니만큼.

        ERROR_MSG_TYPE_SUMMON_NOT_LOGIN         = 1757,  // 유저가 현재 없다
        ERROR_MSG_TYPE_SUMMON_NOT_PARTY         = 1758,  // 일행에 없다
        ERROR_MSG_TYPE_SUMMON_NOT_GUILD         = 1759,  // 부가 없다
        ERROR_MSG_TYPE_SUMMON_INVALID_STATE     = 1760,  // 불가능한 상태
        ERROR_MSG_TYPE_SUMMON_NOT_LEADER        = 1761,  // 군주나 부군주가 아니다
        ERROR_MSG_TYPE_SUMMON_NOT_ACCEPT        = 1762,  // 소환에 실패
        ERROR_MSG_TYPE_SUMMON_ALREADY_SUMMONED  = 1763,  // 다른 소환 중
    };

    enum
    {
        ITEM_TYPE_SUMMON_PERSON = 1472,         // 골드 개인 소환 itemindex
        ITEM_TYPE_SUMMON_GUILD  = 1473,         // 골드 일행 소환 itemindex
        ITEM_TYPE_SUMMON_GROUP  = 1474,         // 골드 부 소환 itemindex
        ITEM_TYPE_SUMMON_PERSON_SILVER = 1475,  // 실버, 포인트 개인 소환 itemindex
        ITEM_TYPE_SUMMON_GUILD_SILVER  = 1476,  // 실버, 포인트 일행 소환 itemindex
        ITEM_TYPE_SUMMON_GROUP_SILVER  = 1477,  // 실버, 포인트 부 소환 itemindex
    };

    enum
    {
        SUMMON_TYPE_PERSON,     // 개인 소환
        SUMMON_TYPE_GUILD,      // 일행 소환
        SUMMON_TYPE_GROUP,      // 부 소환
        SUMMON_TYPE_RESPONSE,   // 소환 응답
    };

    View_Summon() { OnCreate(); }
    ~View_Summon() { OnDelete(); }
    static KHyperView* CreateObject() { return new View_Summon(); }
    
    //!	리스트에 이름을 추가한다.
    void InsertList(char* pName);
    //!	현재 선택되어 있는 친구의 이름을 얻는다.
    char* GetSelFriendName();

    //!	소환자 명 설정
    void SetSummonName(char* pName) { m_strName = pName; }
    //!	현재 선택되어 있는 친구의 이름을 얻는다.
    char* GetSummonName() { return (char*)m_strName.c_str(); }

    //!	화면에 윈도우 출력유무를 설정한다.
    void SetDisplsy(bool bResult) { m_bDisplay = bResult; }    

    //! 에디터에 이름을 설정한다.
    void SetEditName(char* text);
    //!	에디터로 부터 이름을 얻는다.
    void GetEditName(std::string& text);

    //!	맵에 이름과 id를 추가한다.
    static void InsertMap(char* pName, int nID);
    //!	이름으로 id를 얻는다.
    static int GetIDFromName(char* pName);
    //!	id로 이름을 얻는다.
    static char* GetNameFromID(int nID);
    //!	이름으로 해당 맵 삭제
    static bool DeleteMapFromName(char* pName);
    //! id를 부여 받는다.
    static int GetID();

    //! 에디트의 내용을 처리한다.
    bool OnEdit();
    //! 리스트의 내용을 처리한다.
    bool OnList();

    //! 확실한 의사를 물어본다.
    void OnComfirm();

    void OnInit();
    void OnCreate();
    void OnDelete();
    void OnCancel();
    void OnOK();
    void OnLink(LPCTSTR szName, lisp::var var);
    void OnMessage( int nType, CControl* pFrom);

    void OnItemID(int nItemID, int nItemIndex);

    char* ProcessPacket(char* p);

    //! 리스트를 갱신한다.
    void ListUpdate();

    /**
    *  매 프레임 호출된다.
    *  (영역 갱신 페인트(아래 페인트 함수)는 영역이 무효화 될때 호출되지만
    *  이 페인트 함수는 매 프레임 호출된다. rander라 생각하면 이해하기 쉬을것이다.
    * \date 2008-04-10
    */
    void View_Summon::OnPaint();

    /**
    *	mboxex용 콜백함수
    * \param nActionType 
    * \param bYesNo 
    * \param pCalled 
    */
    static void SummonMBoxExCallBack(int nActionType, bool bYesNo, char* pCalled);        

private:

    CItemInfo* m_pItem;     //@ 쓴 아이템 정보
    int m_nItemID;          //@ 쓴 아이템 id
    int m_nItemIndex;       //@ 쓴 아이템 index
    int m_sel;              //@ 리스트 선택
    static POINT m_pt;      //@ 현재 윈도우 위치 저장
    CList* m_pFriendList;   //@ 친구 리스트
    CEdit* m_pEdit;         //@ 소환자 에디트
    bool m_bDisplay;        //@ 화면에 표시 유무    
    std::string m_strName;  //@ 소환한 사람명

    static std::hash_map<std::string, int> m_hashmapName;  //@ 이름과 id 해쉬맵
};