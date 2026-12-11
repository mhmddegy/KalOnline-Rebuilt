
#include "../StdAfx.h"

#if defined(DEF_COSMO_DEVELOPER_VER) && defined(DEF_KAL_IDE_081114)

#include "../include/CXPacketDialogWnd.h"
#include "../Resource_Kal_IDE.h"

MAP_PACKET_NAME CXPacketDialogWnd::m_mapS2CPacketName;
MAP_PACKET_NAME CXPacketDialogWnd::m_mapC2SPacketName;

CXPacketDialogWnd::CXPacketDialogWnd()
{
}

CXPacketDialogWnd::~CXPacketDialogWnd()
{
}

VOID_ CXPacketDialogWnd::_postCreate()
{   
    sendDlgItemMessage(IDC_EDIT1, EM_LIMITTEXT, (WPARAM)32000, 0);

    CXDialogFrameWnd::_postCreate();
}

VOID_ CXPacketDialogWnd::deleteWindow()
{
    UINT_ message = 0;
    WPARAM lParam = 0;
    LPARAM wParam = 0;

    ON_WM_MESSAGE(WM_DESTROY, message, lParam, wParam);

    CXDialogFrameWnd::deleteWindow();
}

LRESULT CXPacketDialogWnd::wndProc(HWND hWnd_, UINT_ message_, WPARAM wParam_, LPARAM lParam_)
{
    switch(message_)
    {
    case WM_USER_1:
        return ON_WM_MESSAGE(WM_USER_1, message_, wParam_, lParam_);        
    }

    return CXDialogFrameWnd::wndProc(hWnd_, message_, wParam_, lParam_);;
}


DEFINE_FUNCTION_WM_MSG(CXPacketDialogWnd, WM_COMMAND, message_, wParam_, lParam_)
{
    SIZE_T_ id = GET_COMMAND_ID(wParam_);
    SIZE_T_ msg = GET_COMMAND_MSG(wParam_);
    HWND hWnd = GET_COMMAND_HWND(lParam_);

    switch(id)
    {
    case IDCANCEL:
        destroyWindow();
        break;
    case IDC_EDIT1:
        switch(msg)
        {
        case EN_MAXTEXT:
            //if (m_buf[0])
            //{    
            //    file->write((char*)m_buf, strlen(m_buf));
            //    memset(m_buf, 0, strlen(m_buf));
            //}
            
            sendDlgItemMessage(IDC_EDIT1, EM_SETSEL, 0, 32000);
            sendDlgItemMessage(IDC_EDIT1, WM_CLEAR, 0, 0);
            break;
        }
        break;
    }

    return END_FAIL_MSG_PROCESS;
}

DEFINE_FUNCTION_WM_MSG(CXPacketDialogWnd, WM_INITDIALOG, message_, wParam_, lParam_)
{
    // 타이머 온
    m_timer.createTimer(getHWnd(), 1, 500);

    // 버퍼 초기화
    memset(m_buf, 0, sizeof(m_buf));

    // common 파일 로드
    loadCommon();

    // 패킷 로그 파일 오픈
    file = new CCppFileIO("packetlog.txt", CFileIO::NewWrite);

    // 기본 로그 상태 설정
    m_log = FALSE_;

    // 레지 생성        
    POINT pos;    
    DWORD_ defaultValue = 0;
    m_reg.createRegister(HKEY_CURRENT_USER, PACKET_DLG_REG_SUB_KEY);
    m_reg.getValue("left", &pos.x, sizeof(pos.x), &defaultValue);
    m_reg.getValue("right", &pos.y, sizeof(pos.x), &defaultValue);
    setWindowPos(NULL, pos.x, pos.y, 0, 0, SWP_NOSIZE);    

    // 버퍼 할당
    m_strBuf.reserve(1000);

    return END_FAIL_MSG_PROCESS;
}

DEFINE_FUNCTION_WM_MSG(CXPacketDialogWnd, WM_TIMER, message_, wParam_, lParam_) 
{
    // 버퍼의 내용을 로그로 남긴다.
    if (m_buf[0])
    {    
        *(m_buf + m_bufFocus) = 0;
        sendDlgItemMessage(IDC_EDIT1, EM_REPLACESEL, 0, (LPARAM)m_buf);
        file->write((char*)m_buf, strlen(m_buf));
        memset(m_buf, 0, sizeof(m_buf));
        m_bufFocus = 0;
    }

    return END_FAIL_MSG_PROCESS;
}

DEFINE_FUNCTION_WM_MSG(CXPacketDialogWnd, WM_DESTROY, message_, wParam_, lParam_)
{
    // 타이머와 파일을 닫아준다.
    xWin32SendMessage(getHWnd(), WM_TIMER, 0, 0);

    file->fileClose();
    MY_SAFE_RELEASE(file);

    // 레지 삭제 및 현재 위치 저장    
    RECT rt;
    getWindowRect(&rt);
    m_reg.setValue("left", REG_DWORD, &rt.left, sizeof(rt.left));
    m_reg.setValue("right", REG_DWORD, &rt.top, sizeof(rt.top));
    m_reg.deleteRegister();

    m_timer.killTimer();

    return CXDialogFrameWnd::on_WM_DESTROY(message_, wParam_, lParam_);
}

DEFINE_FUNCTION_WM_MSG(CXPacketDialogWnd, WM_USER_1, message_, wParam_, lParam_)
{
    // WM_USER_1 유저 메시지1
    m_log = !m_log;

    return END_FAIL_MSG_PROCESS;
}

void CXPacketDialogWnd::write()
{
    if (!m_log) return;

    // 커먼이 없다면 로그를 남기지 않는다.
    if (m_mapS2CPacketName.empty() || m_mapC2SPacketName.empty()) return;

    static char tempBuf[256] = {0};
    static int nSize = 0;
    static char * data = NULL;
    static MAP_PACKET_NAME::iterator it;

#ifdef DEF_PACKET_TIME_DIOB_090302
	char Mes[255] = "";
	SYSTEMTIME st;
#endif

    nSize = 0;
    data = NULL_;
    m_strBuf.clear();
       
    if (m_nWrite)
    {
        // 패킷 초기 부분
        if (m_nWrite < 3)
        {
            m_strBuf += "\r\n";

            if (m_nWrite == 1)
            {
				m_strBuf += "SEND type : ";

#ifdef DEF_PACKET_TIME_DIOB_090302
				GetLocalTime( &st);
				wsprintf( Mes, "(%2d:%2d:%3d) ", st.wMinute, st.wSecond, st.wMilliseconds);
				m_strBuf += Mes;
#endif

                it = m_mapC2SPacketName.find(m_packetBuf.nType);
                if (it != m_mapC2SPacketName.end())                
                    m_strBuf += (*it).second;
                else
                    m_strBuf += itoa(m_packetBuf.nType, tempBuf, 10);
            }

            if (m_nWrite == 2)
            {
				m_strBuf += "READ type : ";

#ifdef DEF_PACKET_TIME_DIOB_090302
				GetLocalTime( &st);
				wsprintf( Mes, "(%2d:%2d:%3d) ", st.wMinute, st.wSecond, st.wMilliseconds);
				m_strBuf += Mes;
#endif

                it = m_mapS2CPacketName.find(m_packetBuf.nType);

                if (it != m_mapS2CPacketName.end())                
                    m_strBuf += (*it).second;
                else
					m_strBuf += itoa(m_packetBuf.nType, tempBuf, 10);
            }                     

            m_strBuf += " data : ";

            data = m_packetBuf.data;
        }
        else
        {                        
            data = m_pData;
        }

        // 패킷 분석
        while (m_packetDataFormat[nSize])
        {
            m_strBuf += "\"";
            m_strBuf += m_packetDataFormat[nSize];
            m_strBuf += "\"";
            m_strBuf += " ";

            memset(tempBuf, 0, sizeof(tempBuf));

            switch (m_packetDataFormat[nSize++])
            {
            case 'd':
            case 'D':                
                m_strBuf += ltoa((*((DWORD*)data)), tempBuf, 10);
                data += sizeof(DWORD);
                break;
            case 'b':
            case 'B':
                m_strBuf += itoa((*((char*)data)), tempBuf, 10);
                data += sizeof(char);
                break;
            case 'w':
            case 'W':                
                m_strBuf += itoa((*((WORD*)data)), tempBuf, 10);
                data += sizeof(WORD);
                break;
            case 'U':
                m_strBuf += ltoa((*((UINT*)data)), tempBuf, 10);
                data += sizeof(UINT);
                break;
            case 'I':	//	__int64
                m_strBuf += _i64tot((*((__int64*)data)), tempBuf, 10);
                data += sizeof(__int64);
                break;
            case 's':
            case 'S':
                for (int i = 0 ; ; i++)
                {
                    if (*data)
                    {
                        m_strBuf += (*data++);
                    }
                    else
                    {
                        if (i == 0)
                            m_strBuf += "Not Data";
                        data++;
                        break;
                    }
                }
                break;
                //case 'm':
                //case 'M':
                //    {
                //        char *ptr = va_arg(va, char *);
                //        int	size = va_arg(va, int);
                //        memcpy(packet, ptr, size);
                //        packet += size;
                //    }
                //    break;
            default:
                m_strBuf += "?";
                break;
            }

            m_strBuf += " ";
        }

        if (m_bufFocus > sizeof(m_buf))
            m_bufFocus = 0;

        strcpy(m_buf + m_bufFocus, m_strBuf.c_str());
        m_bufFocus += m_strBuf.size();

        m_nWrite = 0; 
    }
}

//! common 의 mainProtocol 을 분석
void CXPacketDialogWnd::loadCommon()
{
    char line[256] = {0};
    char word[256] = {0};

    int s2cLine = -1, c2sLine = -1;

    if (m_mapS2CPacketName.empty())
    {
        memset(line, 0, sizeof(line));

        // common.h 파일로 부터
        // 토큰을 읽어 맵에 삽입 한다.
        CCppFileIO pCommonFile;
        if (!pCommonFile.fileOpen("../common/mainprotocol.h")) return;

        // 라인을 읽어 들인다.
        while (pCommonFile.getLine(line) != EOF)
        {            
            // S2C_PROTOCOL 을 찾고 시작을 알린다.
            // 다음 라인부터 S2C_ 를 찾아 스트링으로 맵에 삽입한다.
            // 순서대로 키를 입력한다.
            if (s2cLine == -1 && strstr(line, "S2C_PROTOCOL")) 
                s2cLine = 0;
            else
            {
                if (s2cLine >= 0 && strstr(line, "S2C_"))
                {
                    // 라인에서 단어 추출
                    pCommonFile.getWord(line, "S2C_", word);

                    // 맵에 키, 단어 삽입
                    m_mapS2CPacketName.insert(std::make_pair(s2cLine, std::string(word)));

                    s2cLine++;
                }
            }

            memset(word, 0, sizeof(word));

            // C2S_PROTOCOL 을 찾고 시작을 알린다.
            // 다음 라인부터 C2S_ 를 찾아 스트링으로 맵에 삽입한다.
            // 순대로 키를 입력한다.
            if (c2sLine == -1 && strstr(line, "C2S_PROTOCOL")) 
                c2sLine = 0;
            else
            {
                if (c2sLine >= 0 && strstr(line, "C2S_"))
                {
                    // 라인에서 단어 추출
                    pCommonFile.getWord(line, "C2S_", word);

                    // 맵에 키, 단어 삽입
                    m_mapC2SPacketName.insert(std::make_pair(c2sLine, std::string(word)));

                    c2sLine++;
                }
            }

            memset(word, 0, sizeof(word));
            memset(line, 0, sizeof(line));
        }
    }
}

#endif




#ifdef DEF_PACKET_LOG_OEN_080229

#include "../include/CXPacketDialogWnd.h"

// 패킷 스니핑 변수
PACKETBUFFER    m_packetBuf;                // 출력 패킷정보
char*           m_pData;                    // 데이터 주소
int             m_nWrite;                   // 출력 유무 및 센드 라이트 정보 0: 없음 1: 센드 2: 리드
char            m_packetDataFormat[30];     // 출력 패킷 포맷 타입
char            m_buf[20000];

//! 패킷 정보
MAP_PACKET_NAME m_mapS2CPacketName;
MAP_PACKET_NAME m_mapC2SPacketName;

//! common 의 mainProtocol 을 분석
void loadCommon()
{
    char line[256] = {0};
    char word[256] = {0};

    int s2cLine = -1, c2sLine = -1;
    CCppFileIO pCommonFile;
    if (m_mapS2CPacketName.empty())
    {
        memset(line, 0, sizeof(line));

        // common.h 파일로 부터
        // 토큰을 읽어 맵에 삽입 한다.
        if (!pCommonFile.fileOpen("../common/mainprotocol.h")) return;

        // 라인을 읽어 들인다.
        while (pCommonFile.getLine(line) != EOF)
        {            
            // S2C_PROTOCOL 을 찾고 시작을 알린다.
            // 다음 라인부터 S2C_ 를 찾아 스트링으로 맵에 삽입한다.
            // 순서대로 키를 입력한다.
            if (s2cLine == -1 && strstr(line, "S2C_PROTOCOL")) 
                s2cLine = 0;
            else
            {
                if (s2cLine >= 0 && strstr(line, "S2C_"))
                {
                    // 라인에서 단어 추출
                    pCommonFile.getWord(line, "S2C_", word);

                    // 맵에 키, 단어 삽입
                    m_mapS2CPacketName.insert(std::make_pair(s2cLine, std::string(word)));

                    s2cLine++;
                }
            }

            memset(word, 0, sizeof(word));

            // C2S_PROTOCOL 을 찾고 시작을 알린다.
            // 다음 라인부터 C2S_ 를 찾아 스트링으로 맵에 삽입한다.
            // 순대로 키를 입력한다.
            if (c2sLine == -1 && strstr(line, "C2S_PROTOCOL")) 
                c2sLine = 0;
            else
            {
                if (c2sLine >= 0 && strstr(line, "C2S_"))
                {
                    // 라인에서 단어 추출
                    pCommonFile.getWord(line, "C2S_", word);

                    // 맵에 키, 단어 삽입
                    m_mapC2SPacketName.insert(std::make_pair(c2sLine, std::string(word)));

                    c2sLine++;
                }
            }

            memset(word, 0, sizeof(word));
            memset(line, 0, sizeof(line));
        }        
    }
}

CCppFileIO g_file;

void write()
{
    static load = true;

    if (load)
    {
        loadCommon();
        load = false;
    }

    // 커먼이 없다면 로그를 남기지 않는다.
    if (m_mapS2CPacketName.empty() ||
        m_mapC2SPacketName.empty())
    {
        return;
    }

    static char tempBuf[256] = {0};
    static int nSize = 0;
    static char * data = NULL;    
    static std::string strtemp;
    static MAP_PACKET_NAME::iterator it;

    g_file.fileOpen("packetlog2.txt", CCppFileIO::ReadWriteAs);

    nSize = 0;
    data = NULL;
    strtemp.erase();

    if (m_nWrite)
    {
        // 패킷 초기 부분
        if (m_nWrite < 3)
        {
            strtemp += "\r\n";

            if (m_nWrite == 1)
            {
                strtemp += "SEND type : ";

                it = m_mapC2SPacketName.find(m_packetBuf.nType);
                if (it != m_mapC2SPacketName.end())                
                    strtemp += (*it).second;
                else

                    strtemp += itoa(m_packetBuf.nType, tempBuf, 10);
            }

            if (m_nWrite == 2)
            {
                strtemp += "READ type : ";      

                it = m_mapS2CPacketName.find(m_packetBuf.nType);

                if (it != m_mapS2CPacketName.end())                
                    strtemp += (*it).second;                
                else

                    strtemp += itoa(m_packetBuf.nType, tempBuf, 10);
            }                     

            strtemp += " data : ";

            data = m_packetBuf.data;
        }
        else
        {                        
            data = m_pData;
        }

        // 패킷 분석
        while (m_packetDataFormat[nSize])
        {
            strtemp += "\"";
            strtemp += m_packetDataFormat[nSize];
            strtemp += "\"";
            strtemp += " ";

            memset(tempBuf, 0, sizeof(tempBuf));

            switch (m_packetDataFormat[nSize++])
            {
            case 'd':
            case 'D':                
                strtemp += ltoa((*((DWORD*)data)), tempBuf, 10);
                data += sizeof(DWORD);
                break;
            case 'b':
            case 'B':
                strtemp += itoa((*((char*)data)), tempBuf, 10);
                data += sizeof(char);   
                break;
            case 'w':
            case 'W':                
                strtemp += itoa((*((WORD*)data)), tempBuf, 10);
                data += sizeof(WORD);
                break;
            case 'U':
                strtemp += ltoa((*((UINT*)data)), tempBuf, 10);
                data += sizeof(UINT);
                break;
            case 'I':	//	__int64
                strtemp += _i64tot((*((__int64*)data)), tempBuf, 10);
                data += sizeof(__int64);
                break;
            case 's':
            case 'S':
                for (int i = 0 ; ; i++)
                {
                    if (*data)
                    {
                        strtemp += (*data++);
                    }
                    else
                    {
                        if (i == 0)
                            strtemp += "Not Data";
                        data++;
                        break;
                    }
                }
                break;
                //case 'm':
                //case 'M':
                //    {
                //        char *ptr = va_arg(va, char *);
                //        int	size = va_arg(va, int);
                //        memcpy(packet, ptr, size);
                //        packet += size;
                //    }
                //    break;
            default:
                strtemp += "?";
                break;
            }

            strtemp += " ";
        }

        g_file.write((char*)strtemp.c_str(), strtemp.size());

        m_nWrite = 0; 
    }

    g_file.fileClose();
}
#endif
