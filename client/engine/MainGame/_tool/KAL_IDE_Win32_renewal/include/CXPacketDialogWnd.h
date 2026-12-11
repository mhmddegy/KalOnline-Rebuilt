#if defined(DEF_COSMO_DEVELOPER_VER) && defined(DEF_KAL_IDE_081114)

#include "../predeclare.h"

#ifndef _CXPACKETDIALOGWND_H_
#define _CXPACKETDIALOGWND_H_

#define PACKET_DLG_REG_SUB_KEY "Software\\Inixsoft\\KalOnline\\ide\\packetdlg5"

typedef std::hash_map<int, std::string> MAP_PACKET_NAME;

/**
 * 패킷로그 다이얼로그 윈도우 클래스
 *
 * \date 2008-04-28
 * \write 
 * \author oen
 * \bug 
 */
class CXPacketDialogWnd
    : public CXDialogFrameWnd
{
public:
    CXPacketDialogWnd();
    ~CXPacketDialogWnd();

    enum PACKET_TYPE
    {
        NON,
        SEND,           // 보낼때
        READ,           // 받을때
        READ_CONTINUED, // 받을때 연속해서

        END,
    };

    //! 입력된 패킷을 쓰는 함수
    void write();
    
    //! 패킷 정보 읽는 함수
    void loadCommon();

    //! 윈도우 후처리 함수
    virtual VOID_ _postCreate();

    //! 삭제 함수
    virtual VOID_ deleteWindow();

    //! 메시지 처리 함수
    virtual LRESULT wndProc(HWND hWnd_, UINT_ message_, WPARAM wParam_, LPARAM lParam_);

    //////////////////////////////////////////////////////////////////////////
    // 윈도우 메시지 처리 가상 함수들
    
    DECLARE_FUNCTION_WM_MSG(WM_COMMAND)
    DECLARE_FUNCTION_WM_MSG(WM_INITDIALOG)
    DECLARE_FUNCTION_WM_MSG(WM_DESTROY)
    DECLARE_FUNCTION_WM_MSG(WM_TIMER)
    DECLARE_FUNCTION_WM_MSG(WM_USER_1)

    PACKETBUFFER    m_packetBuf;                // 출력 패킷정보
    char*           m_pData;                    // 데이터 주소
    int             m_nWrite;                   // 출력 유무 및 센드 라이트 정보 0: 없음 1: 센드 2: 리드
    char            m_packetDataFormat[30];     // 출력 패킷 포맷 타입

    //! 패킷 정보
    static MAP_PACKET_NAME m_mapS2CPacketName;
    static MAP_PACKET_NAME m_mapC2SPacketName;

private:

    //! 레지
    CXRegister m_reg;

    //! 타이머
    CXTimer m_timer;

    //! 로그를 남길 파일
    CCppFileIO* file;

    //! 버퍼
    CHAR_ m_buf[33000];
    
    //! 스트링 버퍼 테스트
    STDSTR_ m_strBuf;

    //! 버퍼 포커스
    INT_ m_bufFocus;

    //! 로그 온 오프
    BOOL_ m_log;

};

#endif

#endif

#ifdef DEF_PACKET_LOG_OEN_080229

    #include "../predeclare.h"

    typedef std::hash_map<int, std::string> MAP_PACKET_NAME;

    // 패킷 스니핑 변수
    extern PACKETBUFFER    m_packetBuf;                // 출력 패킷정보
    extern char*           m_pData;                    // 데이터 주소
    extern int             m_nWrite;                   // 출력 유무 및 센드 라이트 정보 0: 없음 1: 센드 2: 리드
    extern char            m_packetDataFormat[30];     // 출력 패킷 포맷 타입    
    extern char            m_buf[20000];
    //! 패킷 정보
    extern MAP_PACKET_NAME m_mapS2CPacketName;
    extern MAP_PACKET_NAME m_mapC2SPacketName;

    //! 입력된 패킷을 쓰는 함수
    void write();
    //! 패킷 정보 읽는 함수
    void loadCommon();

#endif