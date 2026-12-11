
/**
 *	이관 비 동의자 스크립트 연동 클래스 (agree_user.txt)
 *	
 * \date 2009-02-26
 * \developer oen 
 */
class View_Not_Agree_User
    : public KHyperView
{
public:

    View_Not_Agree_User() { OnCreate();}
    ~View_Not_Agree_User() { OnDelete();}
    static KHyperView* CreateObject() { return new View_Not_Agree_User(); }

    void OnOK();

};
