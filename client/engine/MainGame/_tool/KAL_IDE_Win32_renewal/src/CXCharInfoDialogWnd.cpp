
#include "../StdAfx.h"

#if defined(DEF_COSMO_DEVELOPER_VER) && defined(DEF_KAL_IDE_081114)

#include "include/CXCharInfoDialogWnd.h"
#include "Resource_Kal_IDE.h"

CXCharInfoDialogWnd::CXCharInfoDialogWnd()
{    
}

CXCharInfoDialogWnd::~CXCharInfoDialogWnd()
{
    
}

VOID_ CXCharInfoDialogWnd::deleteWindow()
{
    UINT_ message = 0;
    WPARAM lParam = 0;
    LPARAM wParam = 0;

    ON_WM_MESSAGE(WM_DESTROY, message, lParam, wParam);

    CXDialogFrameWnd::deleteWindow();
}

DEFINE_FUNCTION_WM_MSG(CXCharInfoDialogWnd, WM_COMMAND, message_, wParam_, lParam_)
{
    SIZE_T_ id = GET_COMMAND_ID(wParam_);
    SIZE_T_ msg = GET_COMMAND_MSG(wParam_);
    HWND hWnd = GET_COMMAND_HWND(lParam_);

    switch(id)
    {
    case IDCANCEL:
        destroyWindow();
        break;
    }
    
    return END_FAIL_MSG_PROCESS;
}

DEFINE_FUNCTION_WM_MSG(CXCharInfoDialogWnd, WM_INITDIALOG, message_, wParam_, lParam_)
{
    // 타이머 온
    m_timer.createTimer(getHWnd(), 3);

    // 레지 생성
    POINT pos;
    DWORD_ defaultValue = 0;
    m_reg.createRegister(HKEY_CURRENT_USER, CHAR_DLG_REG_SUB_KEY);
    m_reg.getValue("left", &pos.x, sizeof(pos.x), &defaultValue);
    m_reg.getValue("right", &pos.y, sizeof(pos.x), &defaultValue);
    setWindowPos(NULL, pos.x, pos.y, 0, 0, SWP_NOSIZE);

    return END_FAIL_MSG_PROCESS;
}

DEFINE_FUNCTION_WM_MSG(CXCharInfoDialogWnd, WM_TIMER, message_, wParam_, lParam_) 
{
    if (CGame_Character::m_Master != NULL)
    {
        char num[15] = {0};             
        char buf[100] = {0};

        static std::string str;
        str = "MasterName = ";

        str += CGame_Character::m_Master->m_pCharaterName;                
        str += "\r\n";

        str += "MasterID = ";
        str += (itoa(CGame_Character::m_Master->m_CharaterID, num, 10));
        str += "\r\n";

        //str += "Master64MState = ";                
        //num_2x.n = CGame_Character::m_Master->m_n64MState;
        //_snprintf(buf, 50, "%d%d%d%d%d%d%d%d %d%d%d%d%d%d%d%d %d%d%d%d%d%d%d%d %d%d%d%d%d%d%d%d", 
        //          num_2x.bit.bit32, num_2x.bit.bit31, num_2x.bit.bit30, num_2x.bit.bit29, num_2x.bit.bit28, num_2x.bit.bit27, num_2x.bit.bit26, num_2x.bit.bit25, 
        //          num_2x.bit.bit24, num_2x.bit.bit23, num_2x.bit.bit22, num_2x.bit.bit21, num_2x.bit.bit20, num_2x.bit.bit19, num_2x.bit.bit18, num_2x.bit.bit17,
        //          num_2x.bit.bit16, num_2x.bit.bit15, num_2x.bit.bit14, num_2x.bit.bit13, num_2x.bit.bit12, num_2x.bit.bit11, num_2x.bit.bit10, num_2x.bit.bit9,
        //          num_2x.bit.bit8, num_2x.bit.bit7, num_2x.bit.bit6, num_2x.bit.bit5, num_2x.bit.bit4, num_2x.bit.bit3, num_2x.bit.bit2, num_2x.bit.bit1);
        //str += buf;
        //str += "\r\n";

        //str += "Master64MStateEX = ";                
        //num_2x.n = CGame_Character::m_Master->m_n64MState_EX;
        //_snprintf(buf, 50, "%d%d%d%d%d%d%d%d %d%d%d%d%d%d%d%d %d%d%d%d%d%d%d%d %d%d%d%d%d%d%d%d", 
        //    num_2x.bit.bit32, num_2x.bit.bit31, num_2x.bit.bit30, num_2x.bit.bit29, num_2x.bit.bit28, num_2x.bit.bit27, num_2x.bit.bit26, num_2x.bit.bit25, 
        //    num_2x.bit.bit24, num_2x.bit.bit23, num_2x.bit.bit22, num_2x.bit.bit21, num_2x.bit.bit20, num_2x.bit.bit19, num_2x.bit.bit18, num_2x.bit.bit17,
        //    num_2x.bit.bit16, num_2x.bit.bit15, num_2x.bit.bit14, num_2x.bit.bit13, num_2x.bit.bit12, num_2x.bit.bit11, num_2x.bit.bit10, num_2x.bit.bit9,
        //    num_2x.bit.bit8, num_2x.bit.bit7, num_2x.bit.bit6, num_2x.bit.bit5, num_2x.bit.bit4, num_2x.bit.bit3, num_2x.bit.bit2, num_2x.bit.bit1);
        //str += buf;
        //str += "\r\n";

        _snprintf(buf, 100, "pos.x = %d",
            ToServer(CGame_Character::m_Master->m_vPosi.x, XSystem::m_originPatchX));

        str += buf;
        str += "\r\n";

        _snprintf(buf, 100, "pos.y = %d",                     
            ToServerY(CGame_Character::m_Master->m_vPosi.y));

        str += buf;
        str += "\r\n";

        _snprintf(buf, 100, "pos.z = %d",
            ToServer(CGame_Character::m_Master->m_vPosi.z, XSystem::m_originPatchY));

        str += buf;
        str += "\r\n";

/*        _snprintf(buf, 100, "camera.x = %f camera.y = %f camera.z = %f", 
            XSystem::m_vCamera.x,
            XSystem::m_vCamera.y,
            XSystem::m_vCamera.z
            );

        str += buf;
        str += "\r\n";      */          

        //_snprintf(buf, 100, "decal.x = %f decal.y = %f decal.z = %f", 
        //    XSystem::m_vDecalPos.x,
        //    XSystem::m_vDecalPos.y,
        //    XSystem::m_vDecalPos.z
        //    );
        //str += buf;
        //str += "\r\n";

        setDlgItemText(IDC_EDIT1, (char *)str.c_str());
    }
    else
    {                               
        setDlgItemText(IDC_EDIT1, "ready!\r\n");
    }    

    return END_FAIL_MSG_PROCESS;
} 

DEFINE_FUNCTION_WM_MSG(CXCharInfoDialogWnd, WM_DESTROY, message_, wParam_, lParam_)
{
    // 타이머 삭제
    m_timer.killTimer();

    // 위치 저장
    // 레지 삭제 및 현재 위치 저장    
    RECT rt;
    getWindowRect(&rt);
    m_reg.setValue("left", REG_DWORD, &rt.left, sizeof(rt.left));
    m_reg.setValue("right", REG_DWORD, &rt.top, sizeof(rt.top));
    m_reg.deleteRegister();

    return CXDialogFrameWnd::on_WM_DESTROY(message_, wParam_, lParam_);
}

#endif