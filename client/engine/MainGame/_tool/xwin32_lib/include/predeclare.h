#ifndef _PREDECLARE_H_
#define _PREDECLARE_H_

// 클래스 미리 선언부
class CXHook;
class CXWnd;
class CHookTest;
class CMyDialog;
class CMyFrame;
class CXWin32App;
class CXDisplayDC;
class CXMemDC;
class CXBitmap;
class CXFont;
class CXControlWnd;
class CXDlgControlWnd;
class CXButton;
class CXEdit;
class CXListBox;
class CXComboBox;
class CXScrollBar;
class CXStatic;
class CXDialogWnd;
class CXChildWnd;
class CXParentWnd;
class CXTimer;
class CXIniFile;
class CXDialogFrameWnd;
class CXSubClassing;
class CXMDIClient;
class CXGDIObj;
class CXDC;
class CXFileDialogFrameWnd;
class CXColorDialogFrameWnd;
class CXFontDialogFrameWnd;
class CXSearchDialogFrameWnd;
class CXIME;
class CXRichEdit;
class CXScreenModeSetting;
class CXIcon;
class CXCursor;
class CXRegister;

// xwin32 함수
#define XWIN32_FUN static

// 윈도우 메시지 처리 함수 선언 매크로
#define DECLARE_FUNCTION_WM_MSG(x)                      \
virtual LRESULT on_##x(UINT_&, WPARAM&, LPARAM&);                                              

// 윈도우 메시지 처리 함수 정의 매크로
#define DEFINE_FUNCTION_WM_MSG(x, y, a, b, c)           \
LRESULT x::on_##y(UINT_& a, WPARAM& b, LPARAM& c)

// 다이얼로그 컨트로 처리 함수 선언 매크로
#define DECLARE_FUNCTION_DIALLOG_CONTROL(x)             \
virtual LRESULT on_##x(SIZE_T_&, SIZE_T_&);

// 다이얼로그 컨트롤 처리 함수 정의 매크로
#define DEFINE_FUNCTION_DIALLOG_CONTROL(x, y, a, b)     \
LRESULT x::on_##y(SIZE_T_& a, SIZE_T_& b)

// 윈도우 메시지 처리 함수
#define ON_WM_MESSAGE(y, a, b, c)                       \
on_##y(a, b, c);

// 기타 찌질한것
#define MAX_LOADSTRING      100

// 메시지 처리 함수 정상 및 비정상 처리 리턴값
#define END_FAIL_MSG_PROCESS            0
#define END_SUCCESS_MSG_PROCESS         1

// 부스트 스마트 포인트 선언
#define SHARED_PTR boost::shared_ptr
#define SHARED_ARPTR boost::shared_array

// xwin32 사용 개인 변수
#define SIZE_T_                     INT_        // xwin32 에서 쓰이는 기본 단위
#define TEXT_ALIGN_TYPE             UINT_       // 텍스트 출력시 정렬 타입 형식
#define DRAW_TEXT_FORMAT            UINT_       // drawText 호출시 포멧 형식
#define MESSAGEBOX_TYPE             UINT_       // 메시지박스 생성시 타입 형식
#define MESSAGEBOX_RETURN_TYPE      INT_        // 메시지박스 리턴 타입 형식
#define MESSAGE_BEEP_TYPE           UINT_       // 메시지 비프 음 타입 형식
#define STRING_TABLE_TYPE           UINT_       // 문자열 테이블 type 형식

// WM_CHAR, WM_KEYDOWN 메시지시 lparam 을 통해 정보를 얻는 매크로 page 75
#define GET_REPLAY_COUNT(lParam)    (USHORT_)(x)                    // 연속 카운트
#define GET_SCANCODE_COUNT(lParam)  (UCHAR_)((x >> 16) & 0xff)      // 스캔 코드
#define GET_101KEYEX_DOWN(lParam)   (UCHAR_)((x >> 24) & 0x01)      // 101키보드 확장키 눌림 여부
#define GET_ALT_DOWN(lParam)        (UCHAR_)((x >> 29) & 0x01)      // alt 눌림 여부
#define GET_PRE_KEY_DOWN(lParam)    (UCHAR_)((x >> 30) & 0x01)      // 이전 키 눌림 여부
#define GET_KEY_DOWN(lParam)        (UCHAR_)((x >> 31) & 0x01)      // 현재 키 다운 여부

// 마우스 관련 메시지(WM_MOUSE..) 시 매크로
#define GET_MOUSE_X(lParam)         (SIZE_T_)(SHORT_)LOWORD(lParam)
#define GET_MOUSE_Y(lParam)         (SIZE_T_)(SHORT_)HIWORD(lParam)

// WM_SIZE 관련 매크로
#define GET_WINDOW_WIDTH(lParam)    (USHORT_)LOWORD(lParam)
#define GET_WINDOW_HEIGHT(lParam)   (USHORT_)HIWORD(lParam)

// WM_COMMAND 관련 매크로
#define GET_COMMAND_ID(wParam)      (USHORT_)LOWORD(wParam)
#define GET_COMMAND_MSG(wParam)     (USHORT_)HIWORD(wParam)
#define GET_COMMAND_HWND(lParam)    (HWND)(lParam)

// 스크롤 관련 매크로
#define GET_SCROLL_MSG(wParam)      (USHORT_)LOWORD(wParam)
#define GET_SCROLL_POS(wParam)      (USHORT_)HIWORD(wParam)
#define GET_SCROLL_HWND(lParam)     (HWND)(lParam)

// 하이워드 로우워드 생성기
#define GET_DWORD(hi, low)          ((DWORD_)((DWORD_)hi << 16) + ((USHORT_)low))

// 마우스 훨 관련
#define GET_ZDELTA(wParam)          (wParam >> 31 & 1)          // 위로 돌리면 0 아래로 돌리면 1

// 비트 비교 및 대입 연산 매크로
#define IS_BIT(ori, bit)                (ori & bit)
#define SET_BIT(ori, bit)               ((ori) += ((ori) & (bit)))

// 유저 메시지 제공
#define WM_USER_1 WM_USER + 1
#define WM_USER_2 WM_USER + 2
#define WM_USER_3 WM_USER + 3
#define WM_USER_4 WM_USER + 4

// 핸들 과 윈도우 주소 맵과 페어 타입
typedef std::hash_map<HWND, CXWnd*> HWNDMap;
typedef std::pair<HWND, CXWnd*> HWNDMapPair;
typedef std::hash_map<SIZE_T_, HWND> IDMap;
typedef std::pair<SIZE_T_, HWND> IDMapPair;
typedef std::hash_map<SIZE_T_, SIZE_T_> ControlMap;
typedef std::pair<SIZE_T_, SIZE_T_>  ControlMapPair;
typedef std::hash_map<SIZE_T_, CXWnd*> ControlWndMap;
typedef std::pair<SIZE_T_, CXWnd*>  ControlWndMapPair;
typedef std::hash_map<SIZE_T_, STDSTR_> WindowMessageMap;
typedef std::pair<SIZE_T_, STDSTR_> WindowMessageMapPair;
typedef std::hash_map<STDSTR_, SIZE_T_> StringIntHashMap;
typedef std::pair<STDSTR_, SIZE_T_> StringIntHashMapPair;

// 윈도우 타입
#define WT_WINDOW                       0x00000001  // 노말 윈도우
#define WT_WINDOW_EX                    0x00000002  // 확장 윈도우

#define WT_DIALOG_MODAL                 0x00000004  // 모달 다이얼로그
#define WT_DIALOG_MODALLESS             0x00000008  // 모달리스 다이얼로그
#define WT_DIALOG_PARAM                 0x00000010  // 다이얼로그 파람 추가 형태

#define WT_DIALOG_FILE_OPEN             0x00000020  // 파일 오픈 다이얼로그
#define WT_DIALOG_FILE_SAVE             0x00000040  // 파일 저장 다이얼로그
#define WT_DIALOG_COLOR                 0x00000080  // 컬러 선택 다이얼로그
#define WT_DIALOG_FONT                  0x00000100  // 폰트 선택 다이얼로그
#define WT_DIALOG_SEARCH                0x00000100  // 찾기 다이얼로그
#define WT_DIALOG_REPLACE               0x00000100  // 바꾸기 다이얼로그

#define WT_CONTROL                      0x10000000  // 컨트롤
#define WT_CONTROL_EX                   0x20000000  // 확장 컨트롤
#define WT_CONTROL_XWIN32               0x40000000  // xwin32용 컨트롤

#define WT_CONTROL_NOT_DELETE           0x80000000  // xwin32용 컨트롤이면서 지우지 않아도 되는 컨트롤

// 파일 열기 저장 공용 다이얼로그 타입 상수
#define DT_FILE_OPEN                    TRUE_
#define DT_FILE_SAVE                    FALSE_

#define DT_MODALLESS                    TRUE_
#define DT_MODAL                        FALSE_

#define DT_SEARCH                       TRUE_
#define DT_REPLACE                      FALSE_

#define NOT_WM_MESSAGE_LOG

// 클래스 헤더 포함
#include "boost/shared_ptr.hpp"
#include "boost/shared_array.hpp"
#include "ISingleton.h"
#include "IUnCopyable.h"

#if !defined(NOT_WM_MESSAGE_LOG)
    #include "../../fileio/src/CFileIO.h"
    #include "../../fileio/src/CCppFileIO.h"
#endif

#include "xutil/CXIniFile.h"
#include "xutil/CXTimer.h"
#include "xutil/CXHook.h"
#include "xutil/CXIME.h"
#include "xutil/CXSubClassing.h"
#include "xutil/CXScreenModeSetting.h"
#include "xutil/CXRegister.h"

#include "xcore/CxCore.h"

#include "XGDIObj/CXGDIObj.h"
#include "XGDIObj/CXPen.h"
#include "XGDIObj/CXBrush.h"
#include "XGDIObj/CXBitmap.h"
#include "XGDIObj/CXIcon.h"
#include "XGDIObj/CXFont.h"
#include "XGDIObj/CXCursor.h"

#include "xdc/CXDC.h"
#include "xdc/CXMemDC.h"
#include "xdc/CXDisplayDC.h"

#include "xwnd/CXWnd.h"
#include "xwnd/CXFrameWnd.h"
#include "xwnd/CXDialogWnd.h"
#include "xwnd/CXControlWnd.h"
#include "xwnd/CXDialogFrameWnd.h"

#include "xwnd/xdialogs/CXFileDialogFrameWnd.h"
#include "xwnd/xdialogs/CXColorDialogFrameWnd.h"
#include "xwnd/xdialogs/CXFontDialogFrameWnd.h"
#include "xwnd/xdialogs/CXSearchDialogFrameWnd.h"

#include "xwnd/xcontrols/CXButton.h"
#include "xwnd/xcontrols/CXEdit.h"
#include "xwnd/xcontrols/CXRichEdit.h"
#include "xwnd/xcontrols/CXListBox.h"
#include "xwnd/xcontrols/CXComboBox.h"
#include "xwnd/xcontrols/CXScrollBar.h"
#include "xwnd/xcontrols/CXStatic.h"
#include "xwnd/xmdi/CXMDIClient.h"
#include "xapp/CXWin32App.h"

#endif