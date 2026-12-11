// stdafx.h : 잘 변경되지 않고 자주 사용하는
// 표준 시스템 포함 파일 및 프로젝트 관련 포함 파일이 
// 들어 있는 포함 파일입니다.
//

#pragma once

#define WIN32_LEAN_AND_MEAN		// 거의 사용되지 않는 내용은 Windows 헤더에서 제외합니다.

#define GAME
#define STRICT

#ifndef IC_DATELIMIT
#define IC_DATELIMIT 1000
#endif
#ifndef ISC_FISH
#define ISC_FISH 1001
#endif
#ifndef PC_THIEF
#define PC_THIEF 3
#endif
    #define _WIN32_WINDOWS 0x0600
    #define _WIN32_WINNT 0x0600
    #define WINVER 0x0600

//#define _WIN32_WINNT 0x0400
// Windows 헤더 파일입니다.

#define	_HAS_EXCEPTIONS	0
#include <exception>
class exception {};
namespace std {
	inline void __cdecl _Throw(const exception&) {}
}

#define _CRTDBG_MAP_ALLOC

#pragma warning( disable : 4996 )


#include <windows.h>
#include <winuser.h>
// C의 런타임 헤더 파일입니다.
#include <stdlib.h>
#include <malloc.h>
#include <memory.h>
#include <tchar.h>
#include <stdio.h>
#include <stdarg.h>
#include <time.h>
#include <direct.h>
#include <io.h>
#include <windowsx.h>
#include <commdlg.h>
#include <vector>
#include <algorithm>
#include <string>
#include <map>
#include <process.h>
#include <commctrl.h>
#include <basetsd.h>
#include <math.h>
#include <stdio.h>
#include <D3DX9.h>
#include <mmsystem.h>
#include <dsound.h>
#include <tchar.h>
#include <atltypes.h>
#include <crtdbg.h>
#include "D3DFramework/dxutil.h"
#include "IOException.h"

#include "../Common/MainProtocol.h"

#include <fstream>
#include <atlcore.h>
#include <strstream>
#include <hash_map>
#include <unordered_map>
#include <functional>
#include <utility>
#include <set>

#ifndef   _UNICODE
#define   TSPRINTF  sprintf   
#define   TSTRLEN   strlen   
#else   
#define   TSPRINTF  swprintf   
#define   TSTRLEN   wcslen   
#endif //_UNICODE

#undef TRACE
#undef ASSERT

#ifdef	_DEBUG
void TRACE(LPCTSTR lpszFormat, ...);
void BREAK();
#define ASSERT(expr) if (!(expr)) BREAK()
#define assert( hres )	ASSERT( hres )
#else
#define TRACE	(1) ? 0 : _Trace
inline void _Trace(LPCTSTR lpszFormat, ...) {}
#define BREAK()	((void) 0)
#define ASSERT(condition) ((void)0)
#define assert(condition) ((void)0)
#endif //_DEBUG

#ifndef	WHEEL_DELTA
#define WHEEL_DELTA                     120
#endif //WHEEL_DELTA
/*
#define ASSERT_IF_FAILED( hres )	\
{									\
	if( FAILED(hres) )				\
		EBREAK();				\
}
*/

#ifdef	_DEBUG
#define ASSERT_IF_FAILED( hres )	\
{									\
	if( FAILED(hres) )				\
		DebugBreak();				\
}
#else
#define ASSERT_IF_FAILED( hres ) ((void) 0)
#endif //_DEBUG

// range random macro
#define RANDOM_FLOAT(low,high)		((low) + (((rand() & 0x7ffe) / ((float)0x7fff)) * ((high) - (low))))


#define RANDOM_INT(low,high)		((rand() % ( high - low + 1)) + low)
#define BYTES_ALIGN(x, align)		(((x) + ((align)-1)) & ~((align)-1))
#define ALIGN(x)					BYTES_ALIGN(x, 8)

//#define DEBUG_VS
//#define DEBUG_PS

//#define KAL_CONFIG_DECODE_NUMBER	36

extern int g_nVersion;
 
inline BOOL VERSION(int year, int month, int day, int hour=0)
{
	return ((year*1000000)+(month*10000)+(day*100)+hour) <= g_nVersion;
}

inline int ToServer(float fClient, int originPatch)
{
	const float c_half_scale = 262144.0f;

	fClient = c_half_scale + (originPatch - 32) * (256 * 32) + fClient;

	return (int)floorf(fClient);
}

inline int ToServerY(float fClient)
{
	fClient = (fClient * 10.0f);

	return (int)floorf(fClient);
}

inline float ToClient(int nServer, int originPatch)
{
	return (float)nServer - originPatch * (256 * 32);	
}

inline float ToClientY(int nServer)
{
	return (float)nServer * 0.1f;
}

inline D3DXVECTOR3 ToClientV(int vServer[], int originPatchX, int originPatchY)
{
	return D3DXVECTOR3(ToClient(vServer[0], originPatchX), ToClientY(vServer[1]), ToClient(vServer[2], originPatchY));
}


inline float DeltaToOffset( char delta) {
	return float( delta);
}

#define TO_RADIAN(degree) ((degree) * (D3DX_PI / 180.0f))
#define	SQRT_TWO	1.414213562f
#define METER		10   
#define FAR_Z		8000.0f
#define FAR_Z_INDOOR	3200.f
#define FAR_Z_INDOOR_OBJECT	1500.f
#define EDIT_FAR_Z	30000.f
#define NEAR_Z		5.0f
#define MIN_WINDOW_SIZE 512

// #define _CAPTURE_MODE
// #define _SHADER_DEBUG
// #define _MAP_TEST

#if defined( _SOCKET_TEST) || !defined( _DEBUG)

#ifndef _MAP_TEST
#define _SUN_LIGHT
#endif

#endif //defined( _SOCKET_TEST) || !defined( _DEBUG)

// Server Client Common 임시
// ->
#ifndef PACKET_RESERVED_LENGTH
#define PACKET_RESERVED_LENGTH 3
#endif //PACKET_RESERVED_LENGTH

#define	MAX_PACKET_LENGTH	8000
#include <winsock2.h>

#pragma pack( push, 1)
typedef struct PACKETBUFFER
{
	WORD	nSize;		//	길이.
	BYTE	nType;		//	TYPE.
	union {
		char data[MAX_PACKET_LENGTH];
		BYTE sStr[MAX_PACKET_LENGTH];
	};
} *LPPACKETBUFFER;
#pragma pack( pop)

#pragma pack( push, 1)
typedef struct _stCharShape
{
	int  nPID;
	BYTE byJob;
	BYTE bySpecies;
	BYTE byArmor;
	BYTE byPart;
	BYTE byMotion;
	BYTE byWeapon;
	BYTE byShield;
	BYTE byAction;
//	float fPosX;
//	float fPosY;
//	float fPosZ;
	BYTE byCloth;
	BYTE byHero;
	BOOL bVisible;
	BYTE byKind;
	
	__int64 dwGState;

	__int64 n64MState;
	BYTE byMetamoType;
	BYTE byMetamoLevel;


	BYTE byLevel;

	_stCharShape() {
		nPID = -1;
		byJob = 0;
		bySpecies = 0;
		byArmor = 0;
		byPart = 1;
		byMotion = 1;
		byWeapon = 0;
		byShield = 0;
		byAction = 0;
		
//		fPosX = ToClient( 265484);
//		fPosZ = ToClient( 285144);

		byCloth = 0;
		byAction = 0;
		byHero = 0;
		bVisible = TRUE;
		byKind = -1;
		dwGState = 0;
		n64MState = 0;
		byMetamoType = 15;//METAMO_ORIGIN;
		byMetamoLevel = 0;

		byLevel = 0;

	}
} CHARDESC, *PCHARDESC, stCharShape;

typedef struct _stMonsterShape
{
	int  nPID;
	int	 nCodeNo;
	BYTE byMotion;
	BYTE byAction;
//	float fPosX;
//	float fPosY;
//	float fPosZ;
	BYTE byCloth;
	BYTE byHero;
	BOOL bVisible;
	BYTE byKind;
	
	__int64 dwGState;


	__int64 n64MState;

	BYTE byLevel;

	_stMonsterShape() {
		nPID = -1;
		nCodeNo = 28;
		byMotion = 1;
		byAction = 0;
//		fPosX = ToClient( 256944);
//		fPosZ = ToClient( 257544);

		byCloth = 0;
		byAction = 0;
		byHero = 0;
		bVisible = TRUE;
		byKind = -1;
		dwGState = 0;
		n64MState = 0;

	}
} MONSTERDESC, *PMONSTERDESC, stMonsterShape;

#pragma pack( pop)
// -!

extern TCHAR g_szOs		[ MAX_PATH];
extern TCHAR g_szGpu	[ MAX_PATH];
extern TCHAR g_szFmt	[ MAX_PATH];
extern TCHAR g_szKey	[ MAX_PATH];
extern float g_fCurrentTime;

void WritePrivateProfileInt( LPCSTR app, LPCSTR key, int nValue, LPCSTR file);

#ifdef _DEBUG
inline void DMessageBox( HWND hWnd, LPCSTR lpText, LPCSTR lpCaption, UINT uType){
	MessageBox( hWnd, lpText, lpCaption, uType);
}
#else
inline void DMessageBox( HWND hWnd, LPCSTR lpText, LPCSTR lpCaption, UINT uType){}
#endif //_DEBUG

int GetFileList(const char *directory,const char *extension,char *out,int size);

char *ParseEx(char **data_p,bool allowLineBreaks);
void SkipRestOfLine(char **data);
void SkipBracedSection(char **data_p);

void StripExtension(const char *in, char *out);
void ExtractFilePath(const char *in, char *out);
void ExtractFileName(const char *in, char *out);
void ExtractFileBase(const char *in, char *out);

void ParseVectors(char *text, int components, float *vec);

void MatrixToYawPitchRoll(const D3DXMATRIX *matrix, float *yaw, float *pitch, float *roll);

int CenterWindow(HWND hChild, HWND hParent);

BOOL __stdcall IsValidName(const char *name, int country_ = 0);
BOOL __stdcall IsValidNameEx(const char *name, int country_ = 0);

#define SAFE_DELETE(p)       { if(p) { delete (p);     (p)=NULL; } }
#define SAFE_DELETE_ARRAY(p) { if(p) { delete[] (p);   (p)=NULL; } }
#define SAFE_RELEASE(p)      { if(p) { (p)->Release(); (p)=NULL; } }

#define _PARTY_CHATTING

bool GetLoginIniString(char* szKeyName_, std::string& strValue_);
bool GetLoginIniInt(char* szKeyName_, int& nValue_);

BOOL AfxIsValidAddress(const void* p, UINT_PTR nBytes, BOOL bReadWrite);

#define MD5_RANDOM_KEY 'O'

#ifdef _LOG
void WRITELOG(LPCSTR lpszFormat, ...);
#else
inline void WRITELOG(LPCTSTR lpszFormat, ...) {}
#endif //_LOG

#ifdef NEW_LOG_SYSTEM
    #include "xlog/include/predeclare.h"
    #pragma comment(lib, "xlog\\dll\\XLog_d.lib")
    #define INIT_LOG_SYSTEM
    #define DESTROY_LOG_SYSTEM
    #define WRITE_LOG_INDENT                g_logMgr.setOptions(4 + 2); g_logMgr.setIndentLevel
    #define WRITE_LOG_INIT_INDENT           g_logMgr.setIndentLevel(-g_logMgr.getIndentLevel());
    #define WRITE_LOG_DEGEON_1              g_logMgr.setWriteGroups(8); g_logMgr.setOptions(4 + 2); g_logMgr.setGroup(0x0001); g_logMgr.writeLog
    #define WRITE_LOG_DEGEON_2              g_logMgr.setWriteGroups(8); g_logMgr.setOptions(4 + 2); g_logMgr.setGroup(0x0002); g_logMgr.writeLog
    #define WRITE_LOG_DEGEON_3              g_logMgr.setWriteGroups(8); g_logMgr.setOptions(4 + 2); g_logMgr.setGroup(0x0004); g_logMgr.writeLog
    #define WRITE_LOG_SCRIPT                g_logMgr.setWriteGroups(8); g_logMgr.setOptions(4 + 2); g_logMgr.setGroup(0x0008); g_logMgr.writeLog
    #define WRITE_LOG_DEGEON_NO_INDENT      g_logMgr.setWriteGroups(8); g_logMgr.setOptions(0 + 2); g_logMgr.setGroup(0x0001); g_logMgr.writeLog
#else
    #define INIT_LOG_SYSTEM
    #define DESTROY_LOG_SYSTEM
    #define WRITE_LOG_INDENT
    #define WRITE_LOG_INIT_INDENT    
    #define WRITE_LOG_DEGEON_1
    #define WRITE_LOG_DEGEON_2
    #define WRITE_LOG_DEGEON_3
    #define WRITE_LOG_SCRIPT
    #define WRITE_LOG_DEGEON_NO_INDENT
#endif

#define _QUOTE(X) #X
#define QUOTE(X) _QUOTE(X)
#define TODO(msg) message(__FILE__ "(" QUOTE(__LINE__) ") : To Do -> "msg )