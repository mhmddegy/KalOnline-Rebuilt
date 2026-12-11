
/**
 *	복귀자 이벤트 스크립트 연동 클래스 (kevent_return_register.txt)
 *	
 * \date 2009-02-26
 * \developer oen 
 */
class View_Return_Register 
    : public KHyperView
{
public:

    View_Return_Register() { OnCreate();}
    ~View_Return_Register() { OnDelete();}
    static KHyperView* CreateObject() { return new View_Return_Register(); }

    void OnInit();
    void OnCancel() { Close();}
    void OnDelete();
    void OnOK();
    void UpdateData();

    /**
    *	mboxex용 콜백함수
    * \param nActionType 
    * \param bYesNo 
    * \param pCalled 
    */
    static void MBoxExCallBack(int nActionType, bool bYesNo, char* pCalled);  

    static std::string m_strName;   //@ 추천인 명을 저장해 놓는다.

};
