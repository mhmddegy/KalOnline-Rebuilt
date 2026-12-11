//---------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------

/**
 *	지옥도 로비 UI 스크립트 연동 클래스 (hell_lobby.txt)
 *	
 * \date 2009-02-26
 * \developer oen 
 */
class View_Hell_Lobby
    : public KHyperView
{
public:

    class CList;
    class CButton;
    class CCheckButton;

    View_Hell_Lobby() { OnCreate();}
    ~View_Hell_Lobby() { OnDelete();}
    static KHyperView* CreateObject() { return new View_Hell_Lobby(); }    

    /// 로비 UI 정보 구조체
    typedef struct 
    {
        int nID;                //@ 캐릭터 ID        
        int nJob;               //@ 종족
        int nLevel;             //@ 레벨
        int nTotal;             //@ 총 시도 횟수
        int nSuccess;           //@ 성공 횟수
        std::string strName;    //@ 이름

    }HELL_LOBBY_INFO;

    /// 스크립트 UI 리스트 상수
    enum
    {
        LIST_NAME,              //@ 캐릭터 이름
        LIST_LEVEL,             //@ 캐릭터 레벨
        LIST_CLASS,             //@ 캐릭터 종족
        LIST_SCORE,             //@ 캐릭터 전적
        LIST_MANAGER,           //@ 캐릭터 관리

        LIST_QUANTITY,
    };

    /// 스크립트 UI 일반 버튼 상수
    enum
    {        
        BTN_START,              //@ 출발 -> 레디로 변경
        BTN_BREAKUP,            //@ 해산
        BTN_SECESSION,          //@ 탈퇴
        BTN_READY_CANCEL,       //@ 레디 취소
        BTN_BANISH,             //@ 추방

        BTN_QUANTITY,
    };

    /// 스크립트 UI 체크 버튼 상수
    enum
    {
        CHKBTN_LIFT_DEVIDE,     //@ 생명 나눔
        CHKBTN_GRADE1,          //@ 도전 등급 1
        CHKBTN_GRADE2,          //@ 도전 등급 2
        CHKBTN_GRADE3,          //@ 도전 등급 3

        CHKBTN_QUANTITY,
    };

    /// 출력 메시지 상수
    enum
    {
        MSG_LIFT_DEVIDE = 2225, //@ 소생부 변경 확인 메시지
        MSG_GRADE       = 2226, //@ 도전 등급 변경 확인 메시지
    };

    /// 상태 상수
    enum
    {
        STATE_DEFAULT   = 0x0000,
        STATE_READY     = 0x0001,        
    };

    /// 클래스 초기화
    void OnInit();

    //-------------------------------------------------------------------------
    // 스크립트 닫기 관련 설정
    //-------------------------------------------------------------------------

    /// 클로즈탑을 할지 설정 한다.
    bool IsCloseTop() { return false; }
    /// 클로즈탑이 아닌 포커스를 가질 때도 닫히지 않게 한다.
    void OnCancel() {}

    //-------------------------------------------------------------------------
    // 도전 등급 관련
    //-------------------------------------------------------------------------

    /// 도전 등급 설정
    void SetGrade(int nGrade, bool bOnOff);
    /// 레벨을 통해 등급을 얻는다.
    int GetGrade(int nLevel);
    /// 자신이 속한 파티의 평균 레벨을 구한다.
    int GetPartyLevel();
    /// 현재 설정된 등급을 얻는다.
    int GetFocusGrade();

    /// 기본 등급 설정
    void SetDefaultGrade(int nDefaultGrade);
    /// 등급으로 부터 버튼을 얻는다.
    int GetChkBtnGrade(int nGrade);

    //-------------------------------------------------------------------------
    // 파티원 리스트 관련
    //-------------------------------------------------------------------------
    
    /// 파티원 정보를 출력 한다.
    void DrawPartyInfo();
    /// 클래스 등급을 통해 이름을 얻는다.
    LPCTSTR GetJob(int nJob);

    /// 파티원 관리 함수
    void InitPartyList();
    void InsertPartyInfo(HELL_LOBBY_INFO& rhinfo);
    void DeletePartyInfo(int nID);
    HELL_LOBBY_INFO* GetPartyInfo(int nID);
    HELL_LOBBY_INFO* GetPartyInfo();

    /// 파티원 정보를 갱신 한다.
    void UpdataPartyInfo();

    //-------------------------------------------------------------------------
    // Element ( 요소 ) 관련
    //-------------------------------------------------------------------------

    /// 등급 체크 버튼을 초기화 한다. ( 모두 끈다. )
    void InitGradeChkBtn();

    /// 현재 눌러진 체크 버튼을 얻는다.
    int GetFocusChkBtn(CControl* pFrom);
    /// 이전 눌러진 체크 버튼을 얻는다.
    int GetBackFocusGradeChkBtn(CControl* pFrom);

    /// 현재 눌러진 버튼을 얻는다.
    int GetFocusGradeBtn(CControl* pFrom);

    /// 체크 버튼의 상태를 OnOff 한다.
    void SetChkBtn(int nChkBtn, bool bCheck);    
    bool GetChkBtn(int nChkBtn);
    /// 버튼을 활성화, 비활성화 시킨다.
    void SetBtn(int nBtn, bool bEnable);
    bool GetBtn(int nBtn);
    /// 버튼을 비주얼을 설정한다.
    void SetShowBtn(int nBtn, bool bEnable);

    /// 리스트 문자열 추가 설정
    void AddString(int nList, LPCTSTR pStr);

    //-------------------------------------------------------------------------
    // 메시지 관련
    //-------------------------------------------------------------------------

    /// 스크립트로 부터 메시지를 전달 받아 처리 할 수 있다.
    void OnMessage(int nType, CControl* pFrom);
    /// 버튼 클릭시 호출 된다.
    void OnLink(LPCSTR szName, lisp::var varParameter);

    /// 각 버튼 클릭 시 호출 된다.
    void OnClickStart();            // 레디
    void OnClickBreakUp();          // 해산
    void OnClickSecession();        // 탈퇴
    void OnClickReadyCancel();      // 레디 취소
    void OnClickDevideLife();       // 생명 나눔 변경
    void OnClickGrade();            // 등급 변경
    void OnClickBanish();           // 추방

    /// mboxex 콜백함수
    static void MBoxExCallBack(int nActType, bool nResult, char* pCaller);

    //-------------------------------------------------------------------------
    // 패킷 관련
    //-------------------------------------------------------------------------

    /// 패킷 처리
    char* ProcessPacket(char* p);

    /// 도전 설정 정보
    char* OnRecvInfo(char* p);

    /// 도전 정보 설정
    void OnSendConfig();
    /// 도전 정보 변경
    char* OnRecvConfig(char* p);

    /// 도전 준비
    void OnSendReady();
    /// 도전 준비 알림
    char* OnRecvReady(char* p);

    /// 도전 준비 취소
    void OnSendReadyCancel();
    /// 도전 준비 취소 알림
    char* OnRecvReadyCancel(char* p);

    /// 해산
    void OnSendBreakUp();
    /// 탈퇴
    void OnSendSecession();

    /// 추방
    void OnSendBanish(int nID);

private:

    int m_nState;                               //@ 현재 상태
    std::vector<HELL_LOBBY_INFO> m_vInfo;       //@ 파티원 정보

    int m_nDefaultGrade;                        //@ 기본 등급
    CList* m_pList[LIST_QUANTITY];              //@ 파티원 정보 리스트
    CButton* m_pBtn[BTN_QUANTITY];              //@ 일반 버튼
    CCheckButton* m_pChkBtn[CHKBTN_QUANTITY];   //@ 체크 버튼
};

//---------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------

/**
 *	지옥도 결과 보상 UI 스크립트 클래스 (hell_result.txt)
 *	
 * \date 2009-03-10
 * \developer oen 
 */
class View_Hell_Result
    : public KHyperView
{
public:

    class CList;

    /// 결과 보상 정보 구조체
    typedef struct 
    {
        int nID;                //@ 캐릭터 ID        
        std::string strName;    //@ 이름
        int nMin, nSec;         //@ 소요 분 초
        int nGrade;             //@ 도전 등급
        int nLife;              //@ 소생부 사용
        int nExp;               //@ 보상 경험치
        int nMoney;             //@ 보상 자모전

    }RESULT_INFO;

    /// 스크립트 UI 리스트 상수
    enum
    {
        LIST_NAME,              //@ 캐릭터 이름
        LIST_TIME,              //@ 소요 시간
        LIST_GRADE,             //@ 도전 등급
        LIST_LIFE,              //@ 소생부 사용
        LIST_EXP,               //@ 보상 경험치
        LIST_MONEY,             //@ 보상 자모전

        LIST_QUANTITY,
    };

    View_Hell_Result() { OnCreate();}
    ~View_Hell_Result() { OnDelete();}
    static KHyperView* CreateObject() { return new View_Hell_Result(); }  

    /// 클래스 초기화
    void OnInit();

    //-------------------------------------------------------------------------
    // 파티원 리스트 관련
    //-------------------------------------------------------------------------

    /// 파티원 정보를 출력 한다.
    void DrawPartyInfo();
    /// 난이도 등급을 통해 이름을 얻는다.
    LPCTSTR GetGrade(int nGrade);
    LPCTSTR GetTime(int nMin, int nSec, char* pOutStr);

    /// 파티원 관리 함수
    void InitPartyList();
    void InsertPartyInfo(RESULT_INFO& rhinfo);
    void DeletePartyInfo(int nID);
    RESULT_INFO* GetPartyInfo(int nID);

    /// 파티원 정보를 갱신 한다.
    void UpdataPartyInfo();

    //-------------------------------------------------------------------------
    // Element ( 요소 ) 관련
    //-------------------------------------------------------------------------

    /// 리스트 문자열 추가 설정
    void AddString(int nList, LPCTSTR pStr);

    //-------------------------------------------------------------------------
    // 패킷 관련
    //-------------------------------------------------------------------------

    /// 패킷 처리
    char* ProcessPacket(char* p);

private:

    std::vector<RESULT_INFO> m_vInfo;           //@ 파티원 정보
    CList* m_pList[LIST_QUANTITY];              //@ 파티원 정보 리스트
};

//---------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------

/**
*	지옥도 시간 UI 스크립트 클래스 (hell_time.txt)
*	
* \date 2009-03-27
* \developer oen 
*/
class View_Hell_Time
    : public KHyperView
{
public:
    View_Hell_Time() { OnCreate();}
    ~View_Hell_Time() { OnDelete();}
    static KHyperView* CreateObject() { return new View_Hell_Time(); }  

    /// 클래스 초기화
    void OnInit();

    //-------------------------------------------------------------------------
    // 제어 관련
    //-------------------------------------------------------------------------

    /// 렌더 처리
    void OnPaint();

    /// 시간 설정
    void SetTime(int nTimeSec);

    /// 위치 고정
    void OnPosition();

    /// 탑클로즈가 되지 않도록 한다.
    bool IsCloseTop() { return false; }
    void OnCancel() {}

    //-------------------------------------------------------------------------
    // 패킷 관련
    //-------------------------------------------------------------------------

    /// 패킷 처리
    char* ProcessPacket(char* p);

private:
    int m_nTime;            //@ 서버 시간
    int m_nStartClientTime; //@ 시작 클라이언트 시간
};

//---------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------

/**
*	지옥도 생명 UI 스크립트 클래스 (hell_life.txt)
*	
* \date 2009-03-27
* \developer oen 
*/
class View_Hell_Life
    : public KHyperView
{
public:
    View_Hell_Life() { OnCreate();}
    ~View_Hell_Life() { OnDelete();}
    static KHyperView* CreateObject() { return new View_Hell_Life(); }  

    /// 클래스 초기화
    void OnInit();

    //-------------------------------------------------------------------------
    // 제어 관련
    //-------------------------------------------------------------------------

    /// 생셩 관련 설정
    void SetLife(int nDevide, int nID, int nRemain);
    
    /// 위치 고정
    void OnPosition();

    /// 탑클로즈가 되지 않도록 한다.
    bool IsCloseTop() { return false; }
    void OnCancel() {}

    //-------------------------------------------------------------------------
    // 패킷 관련
    //-------------------------------------------------------------------------

    /// 패킷 처리
    char* ProcessPacket(char* p);

private:

};
