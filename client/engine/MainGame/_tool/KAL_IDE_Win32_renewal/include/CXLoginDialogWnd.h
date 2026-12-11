#if defined(DEF_COSMO_DEVELOPER_VER) && defined(DEF_KAL_IDE_081114)

#include "../predeclare.h"

#ifndef _CXLOGINDIALOGWND_H_
#define _CXLOGINDIALOGWND_H_

#define LOGIN_DLG_REG_SUB_KEY "Software\\Inixsoft\\KalOnline\\ide\\logindlg5"

/**
 * 로그인 다이얼로그 윈도우 클래스
 *
 * \date 2008-04-28
 * \write 
 * \author oen
 * \bug 
 */
class CXLoginDialogWnd
    : public CXDialogFrameWnd
{
public:
    CXLoginDialogWnd();
    ~CXLoginDialogWnd();

    //! 컨트롤 초기화 함수
    virtual VOID_ initControl();

    //! 패킷 분석
    PACKETBUFFER _convertFormat(const BYTE type_, char* format_, char* converting_, int& packSize_,  bool bInverseEncode_ = true);

    //! 윈도우 삭제 함수
    virtual VOID_ deleteWindow();

    //! 메시지 처리 함수
    virtual LRESULT wndProc(HWND hWnd_, UINT_ message_, WPARAM wParam_, LPARAM lParam_);

    /**
    *  클라이언트 좌표로 몬스터 생성
    * \param pos_ 클라이언트 좌표
    * \param index_ 몬스터 인덱스
    * \param id_ 몬스터 고유 번호
    */
    VOID_ createMonster(D3DXVECTOR3 pos_, SIZE_T_ index_, SIZE_T_ id_);

    /**
    *  클라이언트 좌표로 NPC 생성
    * \param pos_ 클라이언트 좌표
    * \param index_ NPC 인덱스
    * \param shape_ NPC 형태 상수
    * \param id_ NPV 고유 번호
    */
    VOID_ createNPC(D3DXVECTOR3 pos_, SIZE_T_ index_, SIZE_T_ shape_, SIZE_T_ id_);

    /**
     *  서버 좌표로 클라이언트를 이동시킨다.
     */
    VOID_ moveSvrCoord();

    /**
     *  패킷의 처리 시간을 계산
     * \date 2008-04-19
     * \author oen
     * \param type_ 패킷 타입
     * \param time_ 패킷 시간(시작 or 끝)
     * \param started_ 시작시간인지 끝시간인지 표시(false : 시작시간 true : 끝시간)
     */
    VOID_ writePacketProceeTime(int type_, float time_, bool started_);

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 컨트롤 처리 함수들

    DECLARE_FUNCTION_DIALLOG_CONTROL(BUTTON);
    DECLARE_FUNCTION_DIALLOG_CONTROL(EDIT);
    DECLARE_FUNCTION_DIALLOG_CONTROL(COMBO);

    //////////////////////////////////////////////////////////////////////////
    // 윈도우 메시지 처리 가상 함수들
    
    DECLARE_FUNCTION_WM_MSG(WM_COMMAND)
    DECLARE_FUNCTION_WM_MSG(WM_INITDIALOG)
    DECLARE_FUNCTION_WM_MSG(WM_DESTROY)
    DECLARE_FUNCTION_WM_MSG(WM_TIMER)
    DECLARE_FUNCTION_WM_MSG(WM_LBUTTONDOWN)

private:
    //! best time
    float m_bestTime;

    //! 레지
    CXRegister m_reg;

    //! ini 파일
    CXIniFile m_logInifile;

    BOOL_ m_bMob;   //@ 몹 생성 onoff
    BOOL_ m_bNpc;   //@ NPC 생성 onoff
    BOOL_ m_bObj;   //@ obj 생성 onoff
    BOOL_ m_bMoveT; //@ 이동 테스트 onoff
    INT_ m_nMobMoveTest;

    VECTOR_<XBaseModel*> m_pObj;    //@ 오브젝트 보관소

    //! 생성 npc 
    CGameNpc* m_npc;

};

#endif

#endif