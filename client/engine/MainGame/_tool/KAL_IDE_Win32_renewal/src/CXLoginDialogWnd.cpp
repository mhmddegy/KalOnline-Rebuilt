#include "../StdAfx.h"

#if defined(DEF_COSMO_DEVELOPER_VER) && defined(DEF_KAL_IDE_081114)

#ifdef DEF_HSHIELD_KENSHIN_2006_02_01 //헥쉴드
#include "AntiCpSvrFunc.h"
#include "HShield.h"
#include "hscryptlib.h"
#endif

#include "../Resource_Kal_IDE.h"
#include "../include/CXLoginDialogWnd.h"
#include "../../../ksocket.h"

CXLoginDialogWnd::CXLoginDialogWnd()
{    
    
}

CXLoginDialogWnd::~CXLoginDialogWnd()
{
    
}

LRESULT CXLoginDialogWnd::wndProc(HWND hWnd_, UINT_ message_, WPARAM wParam_, LPARAM lParam_)
{
    switch(message_)
    {
    case WM_LBUTTONDOWN:
        return ON_WM_MESSAGE(WM_LBUTTONDOWN, message_, wParam_, lParam_);        
    }

    return CXDialogFrameWnd::wndProc(hWnd_, message_, wParam_, lParam_);;
}

//! 단순히 상속 받아 구현하기 싫으면 아래 같이 자식들을 맵에 삽입하여 해당 함수에서 처리
VOID_ CXLoginDialogWnd::initControl()
{
    // 자식 컨트롤 정보 삽입
    insertControl(IDC_BUTTON1, BUTTON);
    insertControl(IDC_BUTTON2, BUTTON);
    insertControl(IDC_BUTTON3, BUTTON);
    insertControl(IDC_BUTTON4, BUTTON);
    insertControl(IDC_BUTTON5, BUTTON);
    insertControl(IDC_BUTTON6, BUTTON);
    insertControl(IDC_MOB_GENERATOR, BUTTON);    
    insertControl(IDC_PLOG_ONOFF, BUTTON);
    insertControl(IDC_MOVET, BUTTON);
    insertControl(IDC_NPC_GENERATOR, BUTTON);
    insertControl(IDC_OBJ_GENERATOR, BUTTON);

    insertControl(IDC_EDIT1, EDIT);
    insertControl(IDC_EDIT2, EDIT);
    insertControl(IDC_EDIT3, EDIT);
    insertControl(IDC_EDIT4, EDIT);
    insertControl(IDC_EDIT5, EDIT);
    insertControl(IDC_EDIT6, EDIT);
    insertControl(IDC_EDIT_NPC_INDEX, EDIT);    

    insertControl(IDC_COMBO1, COMBO);
    insertControl(IDC_COMBO2, COMBO);
    insertControl(IDC_COMBO3, COMBO);
    insertControl(IDC_COMBO_MOBMOVE, COMBO);
}

VOID_ CXLoginDialogWnd::deleteWindow()
{
    UINT_ message = 0;
    WPARAM lParam = 0;
    LPARAM wParam = 0;

    for ( size_t i = 0; i < m_pObj.size(); i++)
    {
        m_pObj[i]->FreeModel();
    }    

    ON_WM_MESSAGE(WM_DESTROY, message, lParam, wParam);

    CXDialogFrameWnd::deleteWindow();
}

DEFINE_FUNCTION_WM_MSG(CXLoginDialogWnd, WM_COMMAND, message_, wParam_, lParam_)
{
    // 파람 처리
    SIZE_T_ id = GET_COMMAND_ID(wParam_);
    SIZE_T_ msg = GET_COMMAND_MSG(wParam_);
    HWND hWnd = GET_COMMAND_HWND(lParam_);

    // 삽인 안된 컨트롤이 있는지 체크한다.
    //chkControl(id);
    
    return CXDialogFrameWnd::on_WM_COMMAND(message_, wParam_, lParam_);
}

DEFINE_FUNCTION_WM_MSG(CXLoginDialogWnd, WM_INITDIALOG, message_, wParam_, lParam_)
{    
    // ini 파일 생성
    m_logInifile.createIniFile(".\\login.ini");

    // 상수
    const char svrList[][15] = {"newcosmo", "host"};
    const char pzAutoLogin[][15] = {"on", "off"};
    const char pzMobMoveTest[][15] = {"WALK", "RUN"};

    // ini 정보 로드
    int bAutologin;
    std::string strSvrName;
    std::string strID;
    std::string strPass;
    std::string strCharName;
    std::string strPackName;
    std::string strPackFormat;
    std::string strPackContents;

    m_logInifile.getInt("login", "autologin", bAutologin);
    m_logInifile.getString("login", "svr", strSvrName);
    m_logInifile.getString("login", "id", strID);
    m_logInifile.getString("login", "pass", strPass);
    m_logInifile.getString("login", "charname", strCharName);
    m_logInifile.getString("login", "packet_name", strPackName);
    m_logInifile.getString("login", "packet_format", strPackFormat);
    m_logInifile.getString("login", "packet_contents", strPackContents);

    // 레지 생성
    POINT pos;        
    DWORD_ defaultValue = 0;
    m_reg.createRegister(HKEY_CURRENT_USER, LOGIN_DLG_REG_SUB_KEY);
    m_reg.getValue("left", &pos.x, sizeof(pos.x), &defaultValue);
    m_reg.getValue("right", &pos.y, sizeof(pos.y), &defaultValue);
    setWindowPos(NULL, pos.x, pos.y, 0, 0, SWP_NOSIZE);

    // 에디트 박스 초기화
    sendDlgItemMessage(IDC_EDIT1, EM_REPLACESEL, wParam_, (LPARAM)strID.c_str());

    setDlgItemText(IDC_EDIT1, (PCHAR_)strID.c_str());
    setDlgItemText(IDC_EDIT2, (PCHAR_)strPass.c_str());
    setDlgItemText(IDC_EDIT3, (PCHAR_)strCharName.c_str());
    setDlgItemText(IDC_EDIT5, (PCHAR_)strPackFormat.c_str());
    setDlgItemText(IDC_EDIT6, (PCHAR_)strPackContents.c_str());

    // 콤보 박스1 초기화
    sendDlgItemMessage(IDC_COMBO1, CB_RESETCONTENT, 0, 0);

    for (int i = 0; i < (sizeof(svrList) / sizeof(svrList[0])); i++)
    {
        sendDlgItemMessage(IDC_COMBO1, CB_ADDSTRING, 0, (LPARAM)svrList[i]);
        if (!strSvrName.find(svrList[i]))
            sendDlgItemMessage(IDC_COMBO1, CB_SETCURSEL, i, 0);
    }

    // 콤보 박스2 초기화
    MakePackInfo();
    sendDlgItemMessage(IDC_COMBO2, CB_RESETCONTENT, 0, 0);
    setDlgItemText(IDC_COMBO2, (char *)strPackName.c_str());

    PACKET_INFO::iterator it = g_packInfo.begin();

    for (size_t i = 0; i < g_packInfo.size(); i++, it++)
        sendDlgItemMessage(IDC_COMBO2, CB_ADDSTRING, 0, (LPARAM)it->second.m_packName.c_str());

    // 콤보 박스3 초기화
    sendDlgItemMessage(IDC_COMBO3, CB_RESETCONTENT, 0, 0);
    for (int i = 0; i < (sizeof(pzAutoLogin) / sizeof(pzAutoLogin[0])); i++)
        sendDlgItemMessage(IDC_COMBO3, CB_ADDSTRING, 0, (LPARAM)pzAutoLogin[i]);            
    sendDlgItemMessage(IDC_COMBO3, CB_SETCURSEL, bAutologin, 0);

    // 콤보 박스4 초기화
    m_nMobMoveTest = 0;
    sendDlgItemMessage(IDC_COMBO_MOBMOVE, CB_RESETCONTENT, 0, 0);
    for (int i = 0; i < (sizeof(pzMobMoveTest) / sizeof(pzMobMoveTest[0])); i++)
        sendDlgItemMessage(IDC_COMBO_MOBMOVE, CB_ADDSTRING, 0, (LPARAM)pzMobMoveTest[i]);
    sendDlgItemMessage(IDC_COMBO_MOBMOVE, CB_SETCURSEL, m_nMobMoveTest, 0);

    // 라디오 버튼 초기화
    sendDlgItemMessage(IDC_PLOG_ONOFF, BM_SETCHECK, BST_UNCHECKED, 0);

    // 체크 버튼 초기화
    m_bMob = FALSE_;
    sendDlgItemMessage(IDC_EDIT_MOB_INDEX, WM_SETTEXT, 0, (LPARAM)"1");
    sendDlgItemMessage(IDC_MOB_GENERATOR, BM_SETCHECK, BST_UNCHECKED, 0);
    enableDlgItem(m_bMob, IDC_EDIT_MOB_INDEX);
    m_bNpc = FALSE_;
    sendDlgItemMessage(IDC_EDIT_NPC_INDEX, WM_SETTEXT, 0, (LPARAM)"1");
    sendDlgItemMessage(IDC_NPC_GENERATOR, BM_SETCHECK, BST_UNCHECKED, 0);
    enableDlgItem(m_bNpc, IDC_EDIT_NPC_INDEX);
    m_bObj = FALSE_;
    sendDlgItemMessage(IDC_EDIT_OBJ_PATH, WM_SETTEXT, 0, (LPARAM)"");
    sendDlgItemMessage(IDC_OBJ_GENERATOR, BM_SETCHECK, BST_UNCHECKED, 0);
    enableDlgItem(m_bObj, IDC_EDIT_OBJ_PATH);
    m_bMoveT = FALSE_;
    sendDlgItemMessage(IDC_MOVET, BM_SETCHECK, BST_UNCHECKED, 0);

    m_bestTime = 0;
    
    return END_FAIL_MSG_PROCESS;
}

DEFINE_FUNCTION_WM_MSG(CXLoginDialogWnd, WM_TIMER, message_, wParam_, lParam_)
{

    return END_FAIL_MSG_PROCESS;
} 

DEFINE_FUNCTION_WM_MSG(CXLoginDialogWnd, WM_DESTROY, message_, wParam_, lParam_)
{
    // ini 파일 삭제
    m_logInifile.deleteIniFile();

    // 레지 삭제 및 현재 위치 저장
    RECT rt;
    getWindowRect(&rt);
    m_reg.setValue("left", REG_DWORD, &rt.left, sizeof(rt.left));
    m_reg.setValue("right", REG_DWORD, &rt.top, sizeof(rt.top));
    m_reg.deleteRegister();    

    // 하위 파괴 호출
    return CXDialogFrameWnd::on_WM_DESTROY(message_, wParam_, lParam_);
}

DEFINE_FUNCTION_WM_MSG(CXLoginDialogWnd, WM_LBUTTONDOWN, message_, wParam_, lParam_)
{   
    if (!m_bMob && !m_bNpc && !m_bObj && !m_bMoveT) return END_SUCCESS_MSG_PROCESS;

    POINT pt;  
    GetCursorPos(&pt);
    ScreenToClient(Control::CContext::m_hWnd, &pt);
    D3DXVECTOR2 vec2((pt.x * 2 + 1) / (float) g_pMyD3DApp->m_d3dpp.BackBufferWidth - 1.0f, -(pt.y * 2 + 1) / (float) g_pMyD3DApp->m_d3dpp.BackBufferHeight + 1.0f);
    D3DXVECTOR3 vFrom(vec2.x * XSystem::m_vNear.x, vec2.y * XSystem::m_vNear.y, XSystem::m_vNear.z);
    D3DXVECTOR3 vTo(vec2.x * XSystem::m_vFar.x, vec2.y * XSystem::m_vFar.y, XSystem::m_vFar.z);
    D3DXVECTOR3 vPick;
    D3DXVec3TransformCoord(&vFrom, &vFrom, &XSystem::m_mViewInv);
    D3DXVec3TransformCoord(&vTo, &vTo, &XSystem::m_mViewInv);

    // 충돌 처리
    XEngine::Pick(&vPick, vFrom, vTo, XEngine::CAMERA);    
    vPick.x = floorf(vPick.x);
    vPick.y = floorf(vPick.y);
    vPick.z = floorf(vPick.z);

    // 몹 생성
    if (m_bMob)
    {
        static int nMobPID = 1;
        createMonster(vPick, getDlgItemInt(IDC_EDIT_MOB_INDEX), nMobPID++);
    }

    // npc 생성
    if (m_bNpc)
    {        
        static int nNpcPID = 100;        
        createNPC(vPick, 9000, getDlgItemInt(IDC_EDIT_NPC_INDEX), nNpcPID++);
    }

    // 오브젝트 생성
    if (m_bObj)
    {
        D3DMATRIX matrix;
        XBaseModel* pStaticModel = NULL;
        char str[MAX_PATH]= {0};
        matrix = CGame_Character::m_Master->m_matrix;
        *(D3DXVECTOR3 *)&matrix._41 = vPick;
        GetWindowText(getDlgItem(IDC_EDIT_OBJ_PATH), str, MAX_PATH);

        if (str[0]) pStaticModel = XBaseModel::Create(str, matrix);
        if (pStaticModel) m_pObj.push_back(pStaticModel);;
    }

    // 타켓 이동 테스트
    if (m_bMoveT)
    {
        PACKETBUFFER pPAcketBuf = {0};
        CGameTarget* pTarget = CGame_Character::FindCharacter(KGameSys::m_nSelUID);
        if (pTarget)
        {
            switch (m_nMobMoveTest)
            {
            // WALK
            case 0:
                {
                    D3DXVECTOR3 vMove = vPick - pTarget->m_vPosi;
                    pPAcketBuf = KSocket::makePacket(S2C_MOVEMONSTER_ON, "dbbb", pTarget->m_CharaterID, (BYTE)vMove.x, (BYTE)vMove.z, 0);
                    break;
                }
            // RUN
            case 1:
                {
                    D3DXVECTOR3 vMove = vPick - pTarget->m_vPosi;
                    pPAcketBuf = KSocket::makePacket(S2C_MOVEMONSTER_ON, "dbbb", pTarget->m_CharaterID, (BYTE)vMove.x, (BYTE)vMove.z, 1);
                    break;
                }
            }
            
            KSocket::OnRecv(&pPAcketBuf);
        }
    }

    return END_FAIL_MSG_PROCESS;
}

DEFINE_FUNCTION_DIALLOG_CONTROL(CXLoginDialogWnd, BUTTON, id_, msg_)
{
    static PACKETBUFFER pPAcketBuf = {0};

    char buff[256] = {0};
    static long id = 10001;
    static bool bStart = false;

    int npacketsize = 0;

    static DOUBLE nowtime = 0;
    static DOUBLE starttime = 0;
    static DOUBLE endtime = 0;

    switch(id_)
    {
    case IDC_BUTTON1:
    case IDC_BUTTON2:
        {
            //////////////////////////////////////////////////////////////////////////
            // 타입과 포멧 내용을 얻어 패킷을 생성하여 패킷을 보낸다.
            //////////////////////////////////////////////////////////////////////////

            memset(&pPAcketBuf, 0, sizeof(pPAcketBuf));
            char name[30] = {0}, format[256] = {0}, contents[10000] = {0};

            getDlgItemText(IDC_COMBO2, name, sizeof(name));
            getDlgItemText(IDC_EDIT5, format, sizeof(format));
            getDlgItemText(IDC_EDIT6, contents, sizeof(contents));

            int type = 0;
            bool bType = false;

            PACKET_INFO::iterator it = g_packInfo.begin();

            for (size_t i = 0; i < g_packInfo.size(); i++, it++)
            {
                if (it->second.m_packName == name)
                {
                    type = it->first;
                    bType = !bType;
                    break;
                }
            }

            if (!bType) type = atoi(name);
            int npackSize;       

            if (id_ == IDC_BUTTON1)
            {
                pPAcketBuf = _convertFormat(type, format, contents, npackSize, true);
                KSocket::OnRecv(&pPAcketBuf);     
            }
            if (id_ == IDC_BUTTON2 && (NULL != KSocket::g_lpClient))
            {
                memset(&pPAcketBuf, 0, sizeof(pPAcketBuf));
                pPAcketBuf = _convertFormat(type, format, contents, npackSize, false);

                KSocket::g_lpClient->SendPacket( ( LPBYTE)&pPAcketBuf, npackSize);
            }

        }
        break;
    case IDC_BUTTON3:
        // 테스트 버튼 1
        // 사용하고 싶을 때 기능을 써서 사용하라

        // 미니맵 정보를 새로 읽어온다!
        // 새로 읽어오면 메모리 렉이 발생한다. 크게 신경쓸일은 아니지만 알아두도록!
        //KMiniMapSystem::InitMiniMap();

        // 프로파일 초기화
        m_bestTime = 0;

        //bStart = !bStart;
        //starttime = GetTickCount();
        break;
    case IDC_BUTTON4:
        {
            // 테스트 버튼 2
            // 사용하고 싶을 때 기능을 써서 사용하라

            // 강제로 로그를 쓰게 한다.
            sendMessageID(IDD_DIALOG2, WM_TIMER, 0, 0);

            // npc 충돌 체크 테스트용
            //m_npc->m_vCenter += D3DXVECTOR3(10, 0, 0);
            //*(D3DXVECTOR3 *)&(m_npc->m_matrix._41) += D3DXVECTOR3(10, 0, 0);
            //D3DXMatrixInverse(&m_npc->m_inverse, NULL, &m_npc->m_matrix);
            //*(D3DXVECTOR3 *)&(m_npc->m_inverse._41) += D3DXVECTOR3(10, 0, 0);
            //m_pCollision->m_pModelFile->m_vMinimum += D3DXVECTOR3(10, 0, 10);
            //m_pCollision->m_pModelFile->m_vMinimum += D3DXVECTOR3(10, 0, 10);

            // 비정상 지역 테스트
            //if (CGame_Character::m_Master != NULL &&
            //    !CGame_Character::m_Master->isMap())
            //{
            //    MessageBox(NULL, _T("비정상지역"), NULL, NULL);
            //}

            // 컨피그 정보를 새로 로딩한다.
            KMacro::Reload();

            // 이펙트 테스트
            //static D3DXVECTOR3 offset(0, 30, 0);
            //g_fxEntityManager.AddFx("davi_dd09", CGame_Character::m_Master->m_vPosi + offset);
            //offset += D3DXVECTOR3(0, 10, 0);
        }
        break;
    case IDC_BUTTON5:
        {
            int parma = KDebugingSystem::GetParam();
            KDebugingSystem::SetParam(parma + 1);
        }
        break;
    case IDC_BUTTON6:
        {
            int parma = KDebugingSystem::GetParam();
            KDebugingSystem::SetParam(parma - 1);
        }
        break;
    case IDC_PLOG_ONOFF:
            // 패킷 로그 ON OFF
            sendMessageID(IDD_DIALOG2, WM_USER_1, 0, 0);
        break;
    case IDC_MOB_GENERATOR:
    case IDC_NPC_GENERATOR:
    case IDC_OBJ_GENERATOR:
    case IDC_MOVET:
        {
            BOOL_ result = FALSE_;
            SIZE_T_ id = 0;

            // 체크 상태에 따라 체크 박스 활성화 설정
            switch(sendDlgItemMessage(id_, BM_GETCHECK, 0, 0))
            {
            case BST_CHECKED:
                result = TRUE_;
        	    break;
            case BST_UNCHECKED:
                result = FALSE_;
                break;
            }

            if (id_ == IDC_MOB_GENERATOR) 
            {
                m_bMob = result;
                id = IDC_EDIT_MOB_INDEX;
            }
            if (id_ == IDC_NPC_GENERATOR) 
            {
                m_bNpc = result;
                id = IDC_EDIT_NPC_INDEX;
            }
            if (id_ == IDC_OBJ_GENERATOR) 
            {
                m_bObj = result;
                id = IDC_EDIT_OBJ_PATH;
            }
            if (id_ == IDC_MOVET) 
            {
                m_bMoveT = result;
                break;
            }

            enableDlgItem(result, id);
        }
        break;
    }

    return END_FAIL_MSG_PROCESS;
}

DEFINE_FUNCTION_DIALLOG_CONTROL(CXLoginDialogWnd, EDIT, id_, msg_)
{
    // 상태가 변경 되면 바로바로 ini 파일에 저장한다.
    switch (msg_)
    {
    case EN_UPDATE:
    {
        char key[20] = {0}, str[256] = {0};

        if (id_ == IDC_EDIT1) strcpy(key, "id");
        if (id_ == IDC_EDIT2) strcpy(key, "pass");
        if (id_ == IDC_EDIT3) strcpy(key, "charname");
        //if (LOWORD(wParam) == IDC_EDIT4) strcpy(key, "packet_name");
        if (id_ == IDC_EDIT5) strcpy(key, "packet_format");
        if (id_ == IDC_EDIT6) strcpy(key, "packet_contents");

        getDlgItemText(id_, str, sizeof(str));

        m_logInifile.setString("login", key, STDSTR_(str));
    }
        break;
    }

    return END_FAIL_MSG_PROCESS;
}

DEFINE_FUNCTION_DIALLOG_CONTROL(CXLoginDialogWnd, COMBO, id_, msg_)
{
    const char svrList[][15] = {"newcosmo", "host"};
    const char pzAutoLogin[][15] = {"on", "off"};

    switch(id_)
    {
    case IDC_COMBO1:
        switch (msg_)
        {
        case CBN_EDITUPDATE:            
            int sel = sendDlgItemMessage(id_, CB_GETCURSEL, 0, 0);
            m_logInifile.setString("login", "svr", STDSTR_(svrList[sel]));
            break;
        }
        break;
    case IDC_COMBO2:
        switch (msg_)
        {
        case CBN_EDITUPDATE:
        {
            char str[256] = {0};
            getDlgItemText(IDC_COMBO2, str, sizeof(str));
            m_logInifile.setString("login", "packet_name", STDSTR_(str));
        }
            break;
        case CBN_SELCHANGE:
        {
            int sel = sendDlgItemMessage(id_, CB_GETCURSEL, 0, 0);

            PACKET_INFO::iterator it = g_packInfo.begin();

            for (int i = 0; i < sel; i++, it++);

            setDlgItemText(IDC_EDIT5, (char*)it->second.m_packFormat.c_str());
            setDlgItemText(IDC_EDIT6, (char*)it->second.m_packContents.c_str());

            m_logInifile.setString("login", "packet_name", it->second.m_packName);
            m_logInifile.setString("login", "packet_format", it->second.m_packFormat);
            m_logInifile.setString("login", "packet_contents", it->second.m_packContents);
        }
            break;
        }
        break;
    case IDC_COMBO3:
        switch (msg_)
        {
        case CBN_SELCHANGE:
            int sel = sendDlgItemMessage(IDC_COMBO3, CB_GETCURSEL, 0, 0);
            m_logInifile.setInt("login", "autologin", sel);
            break;
        }
        break;
    case IDC_COMBO_MOBMOVE:
        switch (msg_)
        {
        case CBN_SELCHANGE:
            int sel = sendDlgItemMessage(IDC_COMBO_MOBMOVE, CB_GETCURSEL, 0, 0);
            m_nMobMoveTest = sel;
            break;
        }
        break;
    }

    return END_FAIL_MSG_PROCESS;
}

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////

PACKETBUFFER CXLoginDialogWnd::_convertFormat(const BYTE type_, char* format_, char* converting_, int& packSize_, bool bInverseEncode_)
{    
    static PACKETBUFFER pPAcketBuf = {0};       // 패킷
    int nAllSize = strlen(format_);             // 총 문자열
    int nNowSize = 0;                           // 체크중인 문자열의 카운트
    int nTotalFocus = 0;                        // 토탈 포커스?
    char* data = pPAcketBuf.data;               // 삽입 데이터

    char tempToken[50] = {0};       
    pPAcketBuf.nSize = 0;    

#ifdef DEF_HSHIELD_KENSHIN_2006_02_01 
#ifdef DEF_HSHIELDPACKET_KENSHIN_2006_03_02 	
    std::string tempStr = format_;
    std::string tempStr2 = converting_;

    // 패킷의 data 첫머리에 미리 U를 써놓는다!!!
    if (KGameSys::g_bIsGetHSKeyInfo == TRUE)
    {

        tempStr.insert(0, "U");        

        char szTemp[20] = {0};

        _snprintf(szTemp, sizeof(szTemp), "%d,", (KGameSys::m_unPacketCrc));
        tempStr2.insert(0, szTemp);

        format_ = (char *)tempStr.c_str();
        converting_ = (char *)tempStr2.c_str();

        nAllSize = strlen(format_);
    }
#endif
#endif

    // 타입 삽입
    pPAcketBuf.nType = type_;

    // 분석
    while (nNowSize != nAllSize)
    {        
        // 임시 토큰        
        int nFocus = 0;
        int nTSize = 0;
        bool bString = false;

        // 임시 토큰 저장소 초기화
        memset(tempToken, 0, sizeof(tempToken));

        // 토큰 분리
        while(converting_[nTotalFocus])
        {
            // 무시문자
            if (converting_[nTotalFocus] != 13 &&
                converting_[nTotalFocus] != 10)
            {
                // 쉼표 경우 종료
                if (converting_[nTotalFocus] == ',')
                {
                    nTotalFocus++;
                    break;
                }

                if (converting_[nTotalFocus] != '"')
                {
                    // 공백은 스트링일 때는 삽입한다.
                    if (!((converting_[nTotalFocus] == ' ') && format_[nNowSize] != 's'))
                    {
                        // 삽입
                        tempToken[nFocus] = converting_[nTotalFocus];                
                        nFocus++;
                    }
                }

                if (converting_[nTotalFocus] == '"')
                    bString = !bString;
            }

            nTotalFocus++;
        }

        // 널문자 삽입
        if (tempToken[nFocus + 1] != '\0') tempToken[nFocus + 1] = '\0';

        // 16진수를 지원한다.
        //if (tempToken[0] == '0' && tempToken[1] == '0')
        //{
        //}

        tempToken;

        // 토큰 분석
        switch (format_[nNowSize])
        {
        case 'b':
        case 'B':
            *data = atoi(tempToken);
            nTSize++;
            break;
        case 'w':
        case 'W':
            *(WORD *)data = atoi(tempToken);
            nTSize += sizeof(WORD);            
            break;
        case 'd':            
            *(DWORD *)data = atol(tempToken);
            nTSize += sizeof(DWORD);
            break;
        case 'U':
            *(UINT *)data = atoi(tempToken);
            nTSize += sizeof(UINT);
            break;
        case 'I':	//	__int64

            __int64  tdata;
            tdata = _tstoi64(tempToken);

            *(__int64 *)data = _tstoi64(tempToken);
            nTSize += sizeof(__int64);
            break;
        case 's':
        case 'S':
            {
                int i = 0;

                for ( ; tempToken[i] != 0 ; i++)
                    *data++ = tempToken[i];

                if (tempToken[i] == 0) {
                    *data++ = 0;
                    // 스트링으로 패킷을 보낼 때 널문자까지 합쳐서 보내야 한다!
                    nTSize = (strlen(tempToken) + 1);                    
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
        }


        if (!(format_[nNowSize] == 's' || format_[nNowSize] == 'S'))
            data+= nTSize;

        pPAcketBuf.nSize += nTSize;
        nNowSize++;
    }

    pPAcketBuf.nSize += PACKET_RESERVED_LENGTH;
    int nSize = packSize_ = pPAcketBuf.nSize;    

#ifdef DEF_COSMO_DEVELOPER_VER
    // packetsniffing
    int size = 0;
    ((CXPacketDialogWnd*)CXCore::GetXWnd(CXCore::GetHWnd(IDD_DIALOG2)) )->m_nWrite = 1;
    ((CXPacketDialogWnd*)CXCore::GetXWnd(CXCore::GetHWnd(IDD_DIALOG2)) )->m_packetBuf = pPAcketBuf;

    memset(((CXPacketDialogWnd*)CXCore::GetXWnd(CXCore::GetHWnd(IDD_DIALOG2)))->m_packetDataFormat, 0, sizeof(((CXPacketDialogWnd*)CXCore::GetXWnd(CXCore::GetHWnd(IDD_DIALOG2)))->m_packetDataFormat));

    while (*format_)
    {
        ((CXPacketDialogWnd*)CXCore::GetXWnd(CXCore::GetHWnd(IDD_DIALOG2)))->m_packetDataFormat[size++] = *format_++;
    }    

    ((CXPacketDialogWnd*)CXCore::GetXWnd(CXCore::GetHWnd(IDD_DIALOG2)))->write();
#endif

#ifdef DEF_PACKET_LOG_OEN_080229
    // packetsniffing
    int size2 = 0;
    m_nWrite = 1;
    memset(m_packetDataFormat, 0, sizeof(m_packetDataFormat));    
    m_packetBuf = pPAcketBuf;

    while (*format_)
    {
        m_packetDataFormat[size2++] = *format_++;
    }
    write();
#endif

#ifdef DEF_HSHIELD_KENSHIN_2006_02_01 //헥쉴드
#ifdef DEF_HSHIELDPACKET_KENSHIN_2006_03_02  //헥쉴드 패킷 암호화
    if (KGameSys::g_bIsGetHSKeyInfo!=FALSE && (nSize - PACKET_RESERVED_LENGTH) !=0) // HackShield핵실드 암호화
    {
#ifdef DEF_NEWCRC_DIOB_20070627
        DWORD dwRet = _HsCrypt_GetEncMsg(
            pPAcketBuf.sStr,
            nSize - PACKET_RESERVED_LENGTH,
            KSocket::g_HSKeyInfo.AesEncKey,
            pPAcketBuf.sStr);
#else
        DWORD dwRet = _HsCrypt_GetEncMsg(
            pPAcketBuf.sStr,
            nSize - PACKET_RESERVED_LENGTH,
            KSocket::g_HSKeyInfo.AesEncKey,
            pPAcketBuf.sStr,
            nSize - PACKET_RESERVED_LENGTH);
#endif
    }
#endif
#endif    

    if (bInverseEncode_)
        Encode((KSocket::g_chDecodeNum) & 63, &(pPAcketBuf.nType), 1 + nSize - PACKET_RESERVED_LENGTH);    
    else
    {
        Encode( KSocket::g_chEncodeNum++ & 63, &(pPAcketBuf.nType), 1 + nSize - PACKET_RESERVED_LENGTH);
        KSocket::m_fWriteTime = g_fCurrentTime;
    }

    return pPAcketBuf;
}

VOID_ CXLoginDialogWnd::writePacketProceeTime(int type_, float time_, bool started_)
{
    static float startTime = 0.f;
    static float endTime = 0.f;    
    static std::string str;
    static std::string bestStr;
    static char text[MAX_PATH] = {0};
    static MAP_PACKET_NAME::iterator it;

    // 몇몇 패킷은 무시한다.
    switch(type_)
    {
    case S2C_CODE:
    case S2C_MOVEMONSTER_END:
    case S2C_MOVEMONSTER_ON:
    case S2C_SKILLINFO:
    case S2C_DELPLAYERINFO:    
    case S2C_SHORTCUT:
    case S2C_HACKSHEILDCRC:
    case S2C_ANS_HONOR_INFO:
    case S2C_ANS_START:
    	return;
    }

    if (started_)
        startTime = time_;
    else
        endTime = time_;

    if (endTime != 0.f)
    {
        it = CXPacketDialogWnd::m_mapS2CPacketName.find(type_);

        if (it != CXPacketDialogWnd::m_mapS2CPacketName.end())
            str = (*it).second;

        _snprintf(text, MAX_PATH, "%s %f", str.c_str(), endTime - startTime);
        str = text;

        if (endTime - startTime > m_bestTime)
        {
            m_bestTime = endTime - startTime;            
            bestStr = str;
            bestStr.insert(0, "\r\n");
        }
        
        str += bestStr;
        endTime = 0.f;
    }

    setDlgItemText(IDC_EDIT4, (char*)str.c_str());
}

VOID_ CXLoginDialogWnd::createMonster(D3DXVECTOR3 pos_, SIZE_T_ index_, SIZE_T_ id_) // DEF_S34_DIOB_080424_20
{
    // 몬스터 생성 정보 삽입
    MONSTERDESC desc;
        
    WORD wDir = 0;
    int nGID = 0;
    int nHp = 1, nHpMax = 1;
    __int64 dwGState = 0;
    WORD  wCodeNo = index_;
    BYTE  byRace = 0;
    char* szGuildName = NULL;
    char* szUserName = NULL;
    __int64 n64MState = 0;

    desc.byKind = CK_MONSTER;
    desc.nPID = id_;
    desc.nCodeNo= wCodeNo;
    desc.dwGState= dwGState;
    desc.n64MState= n64MState;		

    BYTE byAdventMotion = (byRace & 0x80);

    // 몬스터 생성
    CGameTarget* pTarget = CGame_Character::CreateMonster(&desc, pos_);

    if (!pTarget) return;

    // 방향과 체력 기타 기본적인 설정을 한다.
    pTarget->m_Rotate = CGame_Character::CalcRotateYawDir(wDir);
    pTarget->ModelPosition_Init();

    // 체력 설정
    pTarget->m_nCurHP = nHp;
    pTarget->m_nMaxHP = nHpMax;

    // 몬스터 인덱스(코드) 종족 설정
    ((CGameMonster*)pTarget)->m_nCodeNo = wCodeNo;
    ((CGameMonster*)pTarget)->m_byRace = byRace;

    // 기타 설정 (나중에 사용 하도록 현재는 필요없어 막아 둔다)
    //if (szGuildName && strlen( szGuildName) > 0)
    //    strcpy( pTarget->m_pCharaterGuildName, szGuildName);
    //if (nGID != NULL)
    //    pTarget->m_dwGID = nGID;
    //if (szUserName && strlen( szUserName) > 0)
    //    strcpy( pTarget->m_pCharaterGuildClassName, szUserName);
    //if(byAdventMotion)
    //    ((CGameMonster*)pTarget)->m_bAdventMotion = TRUE;

    pTarget->OnChangeGState();
}

VOID_ CXLoginDialogWnd::createNPC(D3DXVECTOR3 pos_, SIZE_T_ index_,SIZE_T_ shape_, SIZE_T_ id_)
{
    // 몬스터 생성 정보 삽입
    MONSTERDESC desc;
    WORD wDir = 0;

    // 몬스터 새성
    CGameTarget* pTarget = CGame_Character::CreateNpc(id_, shape_, index_, pos_);

    if (!pTarget) return;

    // 방향과 체력 기타 기본적인 설정을 한다.
    pTarget->m_Rotate = CGame_Character::CalcRotateYawDir(wDir);
        
    pTarget->ModelPosition();    
    pTarget->m_dwGState = 0;
    pTarget->OnChangeGState();

    m_npc = (CGameNpc*)pTarget;
}

VOID_ CXLoginDialogWnd::moveSvrCoord()
{
    //// 지역 생성 테스트
    int nPatchX = 0;
    int nPatchZ = 0;
    int svx = 0;
    int svy = 0;

    //for (int i = 1; i < 6; i++)
    //{
    //    std::string s = token(i);
    //    if (strcmp(s.data(), ""))
    //    {
    //        if (i == 1) svx = atoi(s.data());
    //        if (i == 2) svy = atoi(s.data());
    //        if (i == 3) nPatchX = atoi(s.data());
    //        if (i == 4) nPatchZ = atoi(s.data());
    //    }
    //}

    // 맵 정보 추출
    KMacro::MapInfo *mapInfo = mapInfo = KMacro::FindMapInfo(nPatchX, nPatchZ);

    // 맵 로드
    if (mapInfo->index == 0)
    {
        // 던전맵 제거
        if (MMap::IsLoaded())
            MMap::Unload();

        // 필드 맵 로드
        if (!Terrain::IsLoaded())
#ifdef DEF_TEMP_MAP_OEN_080609
            Terrain::LoadMap(MAPS_FOLDER);
#else
            Terrain::LoadMap("DATA\\MAPS\\n");
#endif
    }
    // 전체 맵과 관계없이 새로운 패치내의 맵 로드
    else
    {
        // 필드맵 제거
        if (Terrain::IsLoaded())
            Terrain::UnloadMap();

        // 던전 맵 로드
        MMap::Load(va("Map\\%s", mapInfo->mapname.c_str()), mapInfo->org.x, mapInfo->org.y);
    }	

    // 맵의 초기 시작 위치를 설정(패치로 설정?)
    XSystem::m_originPatchX = mapInfo->orgPatch.x;
    XSystem::m_originPatchY = mapInfo->orgPatch.y;

    // 위치 중앙으로 조정 맵크기 256 셀크기 32
    svx += nPatchX * (MAP_SIZE * CELL_SIZE) + ((MAP_SIZE * CELL_SIZE) / 2);
    svy += nPatchZ * (MAP_SIZE * CELL_SIZE) + ((MAP_SIZE * CELL_SIZE) / 2);

    // 서버 위치 및 캐릭터 위치 갱신
    //CGame_Character::m_Master->m_vPosi.x = ToClient(svx, XSystem::m_originPatchX);
    //CGame_Character::m_Master->m_vPosi.z = ToClient(svy, XSystem::m_originPatchY);

    CGame_Character::m_Master->m_vPosi.x = ToClient(svx, XSystem::m_originPatchX);
    CGame_Character::m_Master->m_vPosi.z = ToClient(svy, XSystem::m_originPatchY);

    CGame_Character::m_Master->m_vPosi.y = 0;
    CGame_Character::m_Master->m_vAttack = CGame_Character::m_Master->m_vPosi;

    XSystem::SetCenter(CGame_Character::m_Master->m_vPosi);
    XSystem::WaitLoading();

    CGame_Character::m_Master->m_vPosi.x = ToClient(svx, XSystem::m_originPatchX);
    CGame_Character::m_Master->m_vPosi.z = ToClient(svy, XSystem::m_originPatchY);
    CGame_Character::m_Master->m_vPosi.y = XEngine::GetFloor(ToClient(svx, XSystem::m_originPatchX), ToClient(svy, XSystem::m_originPatchY));
    CGame_Character::m_Master->ModelChange(0);
    CGame_Character::m_Master->ModelPosition();
    XSystem::SetCenter(CGame_Character::m_Master->m_vPosi);
    XSystem::WaitLoading();

    CGame_Character::m_Master->m_vServerPt[0] = svx;
    CGame_Character::m_Master->m_vServerPt[2] = svy;
    CGame_Character::m_Master->m_vServerPt[1] = ToServerY(CGame_Character::m_Master->m_vPosi.y);	
}

#endif