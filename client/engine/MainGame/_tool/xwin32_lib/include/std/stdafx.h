
#pragma once

//////////////////////////////////////////////////////////////////////////
// windows 버전 설정

#ifndef VC_EXTRALEAN
#define VC_EXTRALEAN		// Windows 헤더에서 거의 사용되지 않는 내용을 제외시킵니다.
#endif

// 아래 지정된 플랫폼보다 우선하는 플랫폼을 대상으로 하는 경우 다음 정의를 수정하십시오.
// 다른 플랫폼에 사용되는 해당 값의 최신 정보는 MSDN을 참조하십시오.
#ifndef WINVER				// Windows 95 및 Windows NT 4 이후 버전에서만 기능을 사용할 수 있습니다.
#define WINVER 0x0501		// Windows 98과 Windows 2000 이후 버전에 맞도록 적합한 값으로 변경해 주십시오.
#endif

#ifndef _WIN32_WINNT		// Windows NT 4 이후 버전에서만 기능을 사용할 수 있습니다.
#define _WIN32_WINNT 0x0501		// Windows 98과 Windows 2000 이후 버전에 맞도록 적합한 값으로 변경해 주십시오.
#endif						

#ifndef _WIN32_WINDOWS		// Windows 98 이후 버전에서만 기능을 사용할 수 있습니다.
#define _WIN32_WINDOWS 0x0501 // Windows Me 이후 버전에 맞도록 적합한 값으로 변경해 주십시오.
#endif

#ifndef _WIN32_IE			// IE 4.0 이후 버전에서만 기능을 사용할 수 있습니다.
#define _WIN32_IE 0x0501	// IE 5.0 이후 버전에 맞도록 적합한 값으로 변경해 주십시오.
#endif

//////////////////////////////////////////////////////////////////////////
// MFC used

#ifdef MFC_

    #define _ATL_CSTRING_EXPLICIT_CONSTRUCTORS	// 일부 CString 생성자는 명시적으로 선언됩니다.

    // MFC의 공통 부분과 무시 가능한 경고 메시지에 대한 숨기기를 해제합니다.
    #define _AFX_ALL_WARNINGS

    #include <afxwin.h>         // MFC 핵심 및 표준 구성 요소
    #include <afxext.h>         // MFC 익스텐션
    #include <afxole.h>         // MFC OLE 클래스
    #include <afxodlgs.h>       // MFC OLE 대화 상자 클래스
    #include <afxdisp.h>        // MFC 자동화 클래스

    #include <afxdtctl.h>		// Internet Explorer 4 공용 컨트롤에 대한 MFC 지원
    #ifndef _AFX_NO_AFXCMN_SUPPORT
    #include <afxcmn.h>			// Windows 공용 컨트롤에 대한 MFC 지원
    #endif // _AFX_NO_AFXCMN_SUPPORT

    #include <afxrich.h>		// MFC rich edit 클래스

#endif

//////////////////////////////////////////////////////////////////////////
// personal stdafx header

// winos
#include <direct.h>
#include <windows.h>
#include <winuser.h>
#include <richedit.h>
#include <atlconv.h>

// standard area
#include <iostream>
#include <ctime>
#include <fstream>
#include <cassert>
#include <tchar.h>
#include <io.h>
#include <sys/stat.h>
#include <malloc.h>
#include <cmath>

// d3d include
#include <d3d9.h>
#include <d3dx9.h>
#include <dxerr.h>

// stl
#include <vector>
#include <hash_map>
#include <string>
#include <queue>
#include <set>

// rtti type_info used vs2003
namespace std
{
    typedef ::type_info type_info;
}

//my type
#define PCHAR_      char*
#define INT_        int
#define CPCHAR_     const char*
#define VOID_       void
#define BOOL_       bool
#define CINT_       const int
#define PVOID_      void*
#define DWORD_      DWORD
#define CHAR_       char
#define UINT_       unsigned int
#define ULONG_      unsigned long
#define USHORT_     unsigned short
#define SHORT_      short
#define LPTSTR_     PCHAR_
#define PTCHAR_     TCHAR*
#define TCHAR_      TCHAR
#define LPSTR_      PTCHAR_
#define LPCSTR_     CPCHAR_
#define LPCTSTR_    const PTCHAR_
#define BYTE_       unsigned char
#define CPBYTE_     const unsigned char*
#define UCHAR_      unsigned char
#define DOUBLE_     double
#define INT_PTR_    int*
#define LONG_       long
#define UINT_PTR_   UINT_*
#define DWORD_PTR_  DWORD_*
#define ULONG_PTR_  ULONG_*

#define MAX_STRING  256
#define IN_MAX_STRING  50

#define TRUE_       true
#define FALSE_      false
#define NULL_       0

#define STR_        std::vector<CHAR_>
#define STDSTR_     std::string
#define SET_        std::set

#define VECTOR_     std::vector
#define QUEUE_      std::queue

#define MYRGB           UINT_
#define RGB_(r, g, b)   (MYRGB) ( ((BYTE_)(r)) | ((USHORT_)((BYTE_)(g)) << 8) | ((UINT_)((BYTE_)(b)) << 16) )
#define RGB_GET_R(r)    ((BYTE_)(r))
#define RGB_GET_G(g)    ((BYTE_)(g >> 8))
#define RGB_GET_B(b)    ((BYTE_)(r >> 16))
#define RGB_BLACK       RGB_(0, 0, 0)
#define RGB_WHITE       RGB_(255, 255, 255)
#define RGB_RED         RGB_(255, 0, 0)
#define RGB_YELLOW      RGB_(255, 255, 0)
#define RGB_BLUE        RGB_(0, 0, 255)

// debuging helper
#ifdef _DEBUG    
    VOID_ ASSERT_EX(BOOL_ condition_, PCHAR_ p_, ...);
    VOID_ OutputDebugStrEx(PCHAR_ p_, ...);
#else
    VOID_ ASSERT_EX(BOOL_ condition_, PCHAR_ p_, ...) {}
    VOID_ OutputDebugStrEx(PCHAR_ p_, ...) {}
#endif

#define MY_SAFE_RELEASE(x) if (x) { delete x; x = 0; }

// byte alignment
#define BYTES_ALIGN(x, align)		(((x) + ((align)-1)) & ~((align)-1))
#define ALIGN(x)					BYTES_ALIGN(x, 8)

// hashmap type
typedef std::hash_map<STDSTR_, INT_>    STDSTR_INT_HASH_MAP;
typedef std::pair<STDSTR_, INT_>        STDSTR_INT_HASH_MAP_PAIR;

