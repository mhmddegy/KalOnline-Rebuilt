// HyperViewer.cpp : 응용 프로그램에 대한 진입점을 정의합니다.
//

#include "stdafx.h"
#include "HyperViewer.h"
#include "Utility.h"
#include "XFile.h"

#ifndef	GAME
	#include "resource.h"
	#define MAX_LOADSTRING 100
	#include "HyperView.h"

// 전역 변수입니다.
HINSTANCE hInst;								// 현재 인스턴스입니다.
TCHAR szTitle[MAX_LOADSTRING];					// 제목 표시줄 텍스트입니다.
TCHAR szWindowClass[MAX_LOADSTRING];			// 기본 창 클래스 이름입니다.
#endif
using	namespace Control;

#define BORDER	32
char	g_szStartPage[MAX_PATH + 1] = "menu";
RECT g_rcView = {40, 40, 200, 200};
CHyperViewer g_view;

HFONT	g_hFont;
int		g_nFontHeight = 16;
std::string g_strLog;
std::string g_strErrLog;
char g_szBitmap[MAX_PATH+1];
HBITMAP g_hBitmap;
BITMAP	g_bm;
COLORREF	g_nColor;
HBRUSH g_hbr;

#ifndef	GAME
// 이 코드 모듈에 들어 있는 함수의 정방향 선언입니다.
ATOM				MyRegisterClass(HINSTANCE hInstance);
BOOL				InitInstance(HINSTANCE, int);
LRESULT CALLBACK	WndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK	About(HWND, UINT, WPARAM, LPARAM);

int APIENTRY _tWinMain(HINSTANCE hInstance,
                     HINSTANCE hPrevInstance,
                     LPTSTR    lpCmdLine,
                     int       nCmdShow)
{
#ifdef _DEBUG
	// turn on leak detection
	int tmpFlag = _CrtSetDbgFlag(_CRTDBG_REPORT_FLAG);
	tmpFlag |= _CRTDBG_LEAK_CHECK_DF;
	_CrtSetDbgFlag(tmpFlag);
#endif
 	// TODO: 여기에 코드를 입력합니다.
	MSG msg;
	HACCEL hAccelTable;

	// 전역 문자열을 초기화합니다.
	LoadString(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
	LoadString(hInstance, IDC_HYPERVIEWER, szWindowClass, MAX_LOADSTRING);
	MyRegisterClass(hInstance);

	// 응용 프로그램 초기화를 수행합니다.
	if (!InitInstance (hInstance, nCmdShow)) 
	{
		return FALSE;
	}

	hAccelTable = LoadAccelerators(hInstance, (LPCTSTR)IDC_HYPERVIEWER);

	// 기본 메시지 루프입니다.
	while (GetMessage(&msg, NULL, 0, 0)) 
	{
		if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg)) 
		{
			TranslateMessage(&msg);
			DispatchMessage(&msg);

		}
	}

	return (int) msg.wParam;
}



//
// 함수: MyRegisterClass()
//
// 목적: 창 클래스를 등록합니다.
//
// 설명:
//
// Windows 95에서 추가된 'RegisterClassEx' 함수보다 먼저
// 해당 코드가 Win32 시스템과 호환되도록
// 하려는 경우에만 이 함수를 사용합니다. 이 함수를 호출해야
// 해당 응용 프로그램에 연결된
// '올바른 형식의' 작은 아이콘을 가져올 수 있습니다.
//
ATOM MyRegisterClass(HINSTANCE hInstance)
{
	WNDCLASSEX wcex;

	wcex.cbSize = sizeof(WNDCLASSEX); 

	wcex.style			= CS_HREDRAW | CS_VREDRAW;
	wcex.lpfnWndProc	= (WNDPROC)WndProc;
	wcex.cbClsExtra		= 0;
	wcex.cbWndExtra		= 0;
	wcex.hInstance		= hInstance;
	wcex.hIcon			= LoadIcon(hInstance, (LPCTSTR)IDI_HYPERVIEWER);
	wcex.hCursor		= LoadCursor(NULL, IDC_ARROW);
	wcex.hbrBackground	= 0; // (HBRUSH)(COLOR_WINDOW+1);
	wcex.lpszMenuName	= (LPCTSTR)IDC_HYPERVIEWER;
	wcex.lpszClassName	= szWindowClass;
	wcex.hIconSm		= LoadIcon(wcex.hInstance, (LPCTSTR)IDI_SMALL);

	return RegisterClassEx(&wcex);
}

//
// 함수: InitInstance(HANDLE, int)
//
// 목적: 인스턴스 핸들을 저장하고 주 창을 만듭니다.
//
// 설명:
//
// 이 함수를 통해 인스턴스 핸들을 전역 변수에 저장하고
// 주 프로그램 창을 만든 다음 표시합니다.
//
BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
   HWND hWnd;

   hInst = hInstance; // 인스턴스 핸들을 전역 변수에 저장합니다.

   hWnd = CreateWindow(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW | WS_HSCROLL | WS_VSCROLL,
      CW_USEDEFAULT, 0, CW_USEDEFAULT, 0, NULL, NULL, hInstance, NULL);

   if (!hWnd)
   {
      return FALSE;
   }

   ShowWindow(hWnd, nCmdShow);
   UpdateWindow(hWnd);

   return TRUE;
}

void	TRACE(LPCSTR lpszFormat, ...)
{
	char buff[1024];
	va_list args;
	va_start(args, lpszFormat);
	_vsnprintf(buff, sizeof(buff), lpszFormat, args);
	OutputDebugString(buff);
	va_end(args);
	g_strLog += buff;
}

void	BREAK()
{
	//__asm int 3 
	DebugBreak();
}

//
// 함수: WndProc(HWND, unsigned, WORD, LONG)
//
// 목적: 주 창의 메시지를 처리합니다.
//
// WM_COMMAND	- 응용 프로그램 메뉴를 처리합니다.
// WM_PAINT	- 주 창을 그립니다.
// WM_DESTROY	- 종료 메시지를 게시하고 반환합니다.
//
//

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	int wmId, wmEvent;
	PAINTSTRUCT ps;
	HDC hdc;

	switch (message) 
	{

	case WM_CREATE:
		{
			CContext::Create(hWnd);

			if (!g_view.LoadSetting()) {
				g_view.ResetSetting();
			}
			g_view.Create();
		}
		break;

	case WM_DESTROY:
		g_view.Destroy();

		PostQuitMessage(0);
		break;

	case WM_COMMAND:
		wmId    = LOWORD(wParam); 
		wmEvent = HIWORD(wParam); 
		// 메뉴의 선택 영역을 구문 분석합니다.
		switch (wmId)
		{
		case IDM_ABOUT:
			DialogBox(hInst, (LPCTSTR)IDD_ABOUTBOX, hWnd, (DLGPROC)About);
			break;
		case IDM_EXIT:
			DestroyWindow(hWnd);
			break;
		case IDM_FONT:
			g_view.ChooseFont();
			break;
		case IDM_RESET:
			g_view.ResetSetting();
			g_view.Create();
			break;
		case IDM_MENU:
			g_view.Load("menu");
			break;
		default:
			return DefWindowProc(hWnd, message, wParam, lParam);
		}
		break;

	case WM_PAINT:
		{
			hdc = BeginPaint(hWnd, &ps);
#if 0
			// TODO: 여기에 그리기 코드를 추가합니다.
			RECT rect;
			if (g_hBitmap) {
				HDC hdcMemory = CreateCompatibleDC(0);
				ASSERT(hdcMemory);
				HBITMAP hBitmap = (HBITMAP) SelectObject(hdcMemory, g_hBitmap);
				BitBlt(hdc, 0, 0, g_bm.bmWidth, g_bm.bmHeight, hdcMemory, 0, 0, SRCCOPY);
				SelectObject(hdcMemory, hBitmap);
				DeleteDC(hdcMemory);
				rect = ps.rcPaint;
				rect.left = g_bm.bmWidth;
				if ( rect.bottom > g_bm.bmHeight)
					rect.bottom = g_bm.bmHeight;
				FillRect(hdc, &rect, g_hbr);
				rect = ps.rcPaint;
				rect.top = g_bm.bmHeight;
				FillRect(hdc, &rect, g_hbr);
			}
			CopyRect(&rect, &g_rcView);
			InflateRect(&rect, 2, 2);

			DrawEdge(hdc, &rect, EDGE_BUMP, BF_RECT);
#endif
			CContext::OnPaint(hdc, &ps.rcPaint);
			EndPaint(hWnd, &ps);
		}
		break;

	case WM_SETFOCUS:
		CContext::OnSetFocus();
		break;

	case WM_KILLFOCUS:
		CContext::OnKillFocus();
		break;

	case WM_LBUTTONDOWN:
		{
			TRACE("WM_LBUTTONDOWN\n");
			POINT pt;

			pt.x = GET_X_LPARAM(lParam); 
			pt.y = GET_Y_LPARAM(lParam); 

			CContext::OnLButtonDown(pt, wParam);
		}
		break;

	case WM_LBUTTONUP:
		{
			POINT pt;

			pt.x = GET_X_LPARAM(lParam); 
			pt.y = GET_Y_LPARAM(lParam); 

			CContext::OnLButtonUp(pt, wParam);
		}
		break;

	case WM_RBUTTONDOWN:
		{
			POINT pt;

			pt.x = GET_X_LPARAM(lParam); 
			pt.y = GET_Y_LPARAM(lParam); 

			CContext::OnRButtonDown(pt, wParam);
		}
		break;

	case WM_RBUTTONUP:
		{
			POINT pt;

			pt.x = GET_X_LPARAM(lParam); 
			pt.y = GET_Y_LPARAM(lParam); 

			CContext::OnRButtonUp(pt, wParam);
		}
		break;

	case WM_MBUTTONDOWN:
		{
			POINT pt;

			pt.x = GET_X_LPARAM(lParam); 
			pt.y = GET_Y_LPARAM(lParam); 

			CContext::OnMButtonDown(pt, wParam);
		}
		break;

	case WM_MBUTTONUP:
		{
			POINT pt;

			pt.x = GET_X_LPARAM(lParam); 
			pt.y = GET_Y_LPARAM(lParam); 

			CContext::OnMButtonUp(pt, wParam);
		}
		break;

	case WM_MOUSEMOVE:
		{
			POINT pt;

			pt.x = GET_X_LPARAM(lParam); 
			pt.y = GET_Y_LPARAM(lParam); 
			CContext::OnMouseMove(pt, wParam);
		}
		break;

	case WM_KEYDOWN:
		CContext::OnKeyDown((UINT)wParam);
		break;

	case WM_CHAR:
		CContext::OnChar((UINT)wParam);
		break;
		
	case WM_INPUTLANGCHANGE:
		CContext::OnInputLangChange();
		goto default_proc;
	
	case WM_IME_STARTCOMPOSITION:
		//TRACE("OnImeStartComposition\n");
		if (!CContext::OnImeStartComposition())
			goto default_proc;
		break;

	case WM_IME_COMPOSITION:
		//TRACE("OnImeComposition\n");
		if (!CContext::OnImeComposition(lParam))
			goto default_proc;
		break;

	case WM_IME_ENDCOMPOSITION:
		//TRACE("OnImeEndComposition\n");
		if (!CContext::OnImeEndComposition())
			goto default_proc;
		break;

	case WM_IME_NOTIFY:
		CContext::OnImeNotify(wParam);
		goto default_proc;

	case WM_VSCROLL:
		g_view.OnVScroll(wParam);
		break;

	case WM_MOUSEWHEEL:
		CContext::OnMouseWheel(wParam);
		break;

	default:
default_proc:
		return DefWindowProc(hWnd, message, wParam, lParam);
	}
	return 0;
}

// 정보 대화 상자의 메시지 처리기입니다.
LRESULT CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
	switch (message)
	{
	case WM_INITDIALOG:
		return TRUE;

	case WM_COMMAND:
		if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL) 
		{
			EndDialog(hDlg, LOWORD(wParam));
			return TRUE;
		}
		break;
	}
	return FALSE;
}

#endif


void	CHyperViewer::ChooseFont()
{
	LOGFONT    lf;

	CHOOSEFONT	cf;

	GetObject(g_hFont, sizeof(LOGFONT), &lf);

	memset(&cf, 0, sizeof(CHOOSEFONT));
	cf.lStructSize    = sizeof (CHOOSEFONT) ;
	cf.Flags          = CF_INITTOLOGFONTSTRUCT |  CF_SCREENFONTS | CF_EFFECTS ;
	cf.lpLogFont      = &lf ;
	cf.hwndOwner	  = CContext::m_hWnd;

	if (!::ChooseFont(&cf)) {
		return;
	}

	DeleteObject(g_hFont);
	g_hFont = CreateFontIndirect (&lf);
	g_nFontHeight = abs(lf.lfHeight);

	Create();
}

BOOL	CHyperViewer::LoadSetting()
{
	HKEY hKey;
	if (!RegOpenKeyEx(HKEY_LOCAL_MACHINE, "Software\\Inixsoft\\HyperViewer", 0, KEY_READ, &hKey)) {
		DWORD dwSize;
		DWORD dwType;
		DWORD dwX, dwY, dwWidth, dwHeight;
		dwSize = sizeof(g_szStartPage);
		RegQueryValueEx(hKey, "StartPage", NULL, &dwType, (LPBYTE)g_szStartPage, &dwSize);
		dwSize = sizeof(g_szBitmap);
		RegQueryValueEx(hKey, "Bitmap", NULL, &dwType, (LPBYTE)g_szBitmap, &dwSize);
		dwSize = sizeof(DWORD);
		RegQueryValueEx(hKey, "X", NULL, &dwType, (LPBYTE)&dwX, &dwSize);
		dwSize = sizeof(DWORD);
		RegQueryValueEx(hKey, "Y", NULL, &dwType, (LPBYTE)&dwY, &dwSize);
		dwSize = sizeof(DWORD);
		RegQueryValueEx(hKey, "Width", NULL, &dwType, (LPBYTE)&dwWidth, &dwSize);
		dwSize = sizeof(DWORD);
		RegQueryValueEx(hKey, "Height", NULL, &dwType, (LPBYTE)&dwHeight, &dwSize);
		dwSize = sizeof(DWORD);
		RegQueryValueEx(hKey, "Color", NULL, &dwType, (LPBYTE)&g_nColor, &dwSize);
		RegCloseKey(hKey);
		RECT rect = { dwX, dwY, dwX + dwWidth, dwY + dwHeight};
		g_rcView = rect;
		return TRUE;
	}
	else
		return FALSE;
}

void	CHyperViewer::SaveSetting()
{
	HKEY hKey;
	if (!RegCreateKeyEx(HKEY_LOCAL_MACHINE, "Software\\Inixsoft\\HyperViewer", 0, "", REG_OPTION_NON_VOLATILE, 
		KEY_WRITE, NULL, &hKey, NULL)) {
		RegSetValueEx(hKey, "StartPage", 0, REG_SZ, (CONST BYTE *) g_szStartPage, (DWORD) strlen(g_szStartPage)+1);
		DWORD dwX = g_rcView.left;
		DWORD dwY = g_rcView.top;
		DWORD dwWidth = g_rcView.right - g_rcView.left;
		DWORD dwHeight = g_rcView.bottom - g_rcView.top;
		RegSetValueEx(hKey, "StartPage", 0, REG_SZ, (CONST BYTE *) g_szStartPage, (DWORD) strlen(g_szStartPage)+1);
		RegSetValueEx(hKey, "Bitmap", 0, REG_SZ, (CONST BYTE *) g_szBitmap, (DWORD) strlen(g_szBitmap)+1);
		RegSetValueEx(hKey, "X", 0, REG_DWORD, (CONST BYTE *) &dwX, sizeof(DWORD));
		RegSetValueEx(hKey, "Y", 0, REG_DWORD, (CONST BYTE *) &dwY, sizeof(DWORD));
		RegSetValueEx(hKey, "Width", 0, REG_DWORD, (CONST BYTE *) &dwWidth, sizeof(DWORD));
		RegSetValueEx(hKey, "Height", 0, REG_DWORD, (CONST BYTE *) &dwHeight, sizeof(DWORD));
		RegSetValueEx(hKey, "Color", 0, REG_DWORD, (CONST BYTE *) &g_nColor, sizeof(DWORD));
		RegCloseKey(hKey);
	}
}

void	CHyperViewer::ResetSetting()
{
	RECT rect = { 40, 400, 200, 600};
	g_rcView = rect;
	strcpy(g_szStartPage, "menu");
	g_szBitmap[0] = 0;
	g_nColor = RGB(0, 0, 0);
	SaveSetting();
}

void CHyperViewer::Create()
{
	int nACP = Control::m_nCodePage;

	Destroy();
	g_hFont = Control::CreateFont(Control::CodePageToLanguage(nACP), g_nFontHeight);
	g_hbr = CreateSolidBrush(g_nColor);
	if (*g_szBitmap) {
		char szPath[MAX_PATH+1];
		wsprintf(szPath, "..\\GameGL\\HyperText\\%s.bmp", g_szBitmap);
		g_hBitmap = (HBITMAP) LoadImage(0, szPath, IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);
		if (g_hBitmap) {
			GetObject(g_hBitmap, sizeof(BITMAP), &g_bm);
		}
	}
#ifndef	GAME
	else {
		SetClassLong(CContext::GetHwnd(), GCL_HBRBACKGROUND, (LONG)(LONG_PTR)g_hbr);
	}
#endif
	PresetFont(g_hFont, g_nFontHeight);
	PresetDirectory("..\\ROAM\\Data\\HyperText");
	if (!Load(g_szStartPage)) {
		DMessageBox(CContext::GetHwnd(), "Load failed", g_szStartPage, 0);
	}
	lisp::var system = GetParameter("system");
	int width = g_rcView.right - g_rcView.left;
	int height = g_rcView.bottom - g_rcView.top;
	for ( ; system.consp() ; ) {
		lisp::var list = system.pop();
		LPCSTR attrib = list.pop();
		if (stricmp("x", attrib) == 0) 
			g_rcView.left = (int) list.pop();
		else if (stricmp("y", attrib) == 0)
			g_rcView.top = (int) list.pop();
		else if (stricmp("width", attrib) == 0)
			width = (int) list.pop();
		else if (stricmp("height", attrib) == 0)
			height = (int) list.pop();
	}
	g_rcView.right = g_rcView.left + width;
	g_rcView.bottom = g_rcView.top + height;
	CHyperView::Create(CContext::GetRoot(), &g_rcView);
	{
		RECT rect = { g_rcView.left - 2, g_rcView.top - 2 - BORDER, g_rcView.right + 2, g_rcView.bottom + 2 };
		UpdateRect(&rect);
	}
#ifndef	GAME
	::InvalidateRect(CContext::GetHwnd(), NULL, TRUE);
#endif
}

void CHyperViewer::Destroy()
{
#ifndef	GAME
	SetClassLong(CContext::GetHwnd(), GCL_HBRBACKGROUND, 0);
#endif
	DeleteObject(g_hbr);
	CHyperView::Destroy();
	DeleteObject(g_hFont);
	DeleteObject(g_hBitmap);
	g_hFont = 0;
	g_hBitmap = 0;
	g_hbr = 0;
	m_ptFrom.x = -1;
}

#ifdef	GAME
Control::CDC	*CHyperViewer::OnCreateDC()
{
	Control::CDC *pDC = new Control::CDC();
	POINT pt = { m_ptWindow.x - 2, m_ptWindow.y - 2 -BORDER};
	SIZE size = { m_sizeWindow.cx + 4, m_sizeWindow.cy + 4 + BORDER };
	pDC->Create(this, pt, size, 0x80000000, RGB(255, 255, 0));
	return pDC;
}

CControl	*CHyperViewer::OnControlFromPoint(POINT pt)
{
	RECT rect = m_rcClip;
	m_rcClip.left = m_ptWindow.x - 2;
	m_rcClip.top = m_ptWindow.y - 2 - BORDER;
	m_rcClip.right = m_ptWindow.x + m_sizeWindow.cx + 2;
	m_rcClip.bottom = m_ptWindow.y + m_sizeWindow.cy + 2;
	CControl *pControl = CHyperView::OnControlFromPoint(pt);
	m_rcClip = rect;
	return pControl;
}

void	CHyperViewer::OnLButtonDown(POINT pt, WPARAM wParam)
{
	if (pt.y < m_ptWindow.y - 2) {
		m_ptFrom = pt;
		SetCapture();
		SetFocus();
	}
	else
		CHyperView::OnLButtonDown(pt, wParam);
}

void	CHyperViewer::OnMouseMove(POINT pt, WPARAM wParam)
{
	if (m_ptFrom.x >= 0) {
		if (wParam & MK_LBUTTON) {
			POINT ptWindow = {m_ptWindow.x + pt.x - m_ptFrom.x, m_ptWindow.y + pt.y - m_ptFrom.y};
			OnMove(ptWindow);
			m_ptFrom = pt;
		}
		else {
			m_ptFrom.x = -1;
			ReleaseCapture();
		}
		return;
	}
	CHyperView::OnMouseMove(pt, wParam);
}

#endif

void	CHyperViewer::OnCancel()
{
	Create();
}

void	CHyperViewer::OnPaint(HDC hdc, LPRECT prcClip)
{
#ifndef	GAME
	if (g_hBitmap) {
		RECT rect;
		HDC hdcMemory = CreateCompatibleDC(0);
		ASSERT(hdcMemory);
		HBITMAP hBitmap = (HBITMAP) SelectObject(hdcMemory, g_hBitmap);
		BitBlt(hdc, 0, 0, g_bm.bmWidth, g_bm.bmHeight, hdcMemory, 0, 0, SRCCOPY);
		SelectObject(hdcMemory, hBitmap);
		DeleteDC(hdcMemory);
		rect = *prcClip;
		rect.left = g_bm.bmWidth;
		if ( rect.bottom > g_bm.bmHeight)
			rect.bottom = g_bm.bmHeight;
		FillRect(hdc, &rect, g_hbr);
		rect = *prcClip;
		rect.top = g_bm.bmHeight;
		FillRect(hdc, &rect, g_hbr);
	}
#endif

#ifdef	GAME
	if (prcClip->top < m_ptWindow.y) 
#endif
	{
		RECT rect = { m_ptWindow.x - 2, m_ptWindow.y - 2, 
			m_ptWindow.x + m_sizeWindow.cx + 2, m_ptWindow.y + m_sizeWindow.cy + 2 };

		DrawEdge(hdc, &rect, EDGE_BUMP, BF_RECT);
	}
	CHyperView::OnPaint(hdc, prcClip);
}

void	CHyperViewer::OnLink(LPCSTR szName, lisp::var varParameter)
{
	if (stricmp(szName, "Set") == 0) {
		szName = varParameter.pop();
		std::string str;
		if (stricmp(szName, "StartPage") == 0) {
			std::string strStartPage;
			GetText("StartPage", &strStartPage);
			strcpy(g_szStartPage, strStartPage.c_str());
		}
		else if (stricmp(szName, "Window") == 0) {
			GetText("x", &str);
			g_rcView.left = atoi(str.c_str());
			GetText("y", &str);
			g_rcView.top = atoi(str.c_str());
			GetText("width", &str);
			g_rcView.right = g_rcView.left + atoi(str.c_str());
			GetText("height", &str);
			g_rcView.bottom = g_rcView.top + atoi(str.c_str());
		}
		else if (stricmp(szName, "BackColor") == 0) {
			GetText("R", &str);
			int R = atoi(str.c_str());
			GetText("G", &str);
			int G = atoi(str.c_str());
			GetText("B", &str);
			int B = atoi(str.c_str());
			g_nColor = RGB(R, G, B);
		}
		else if (stricmp(szName, "Bitmap") == 0) {
			GetText("bitmap", &str);
			strcpy(g_szBitmap, str.c_str());
		}
		else if (stricmp(szName, "Load") == 0) {
			GetText("load", &str);
			Load(str.c_str());
			return;
		}
		else if (stricmp(szName, "ErrLog") == 0) {
			Load("ErrLog");
			SetText("ErrLog", g_strErrLog.c_str());
			return;
		}
		g_view.SaveSetting();
		str = g_szStartPage;
		strcpy(g_szStartPage, "menu");
		g_view.Create();
		strcpy(g_szStartPage, str.c_str());
	}
	else if (stricmp(szName, "Form") == 0) {
		szName = varParameter.pop();
		char szPath[MAX_PATH+1];
		wsprintf(szPath, "%s\\%s.txt", m_strDirectory.c_str(), szName);
		FILE *fp = fopen(szPath, "rb");
		if (!fp)
			return;
		fseek(fp, 0, SEEK_END);
		int size = ftell(fp);
		char *form = (char *) _alloca(size+257);
		char *buffer = form + 256;
		rewind(fp);
		fread(buffer, 1, size, fp);
		fclose(fp);
		buffer[size] = 0;
		size += 257;
		int len;
		if (stricmp(szName, "StartPage") == 0) {
			len = ExpandString(form, size, buffer, g_szStartPage);
		}
		else if (stricmp(szName, "Window") == 0) {
			len = ExpandString(form, size, buffer, g_rcView.left, g_rcView.top, g_rcView.right - g_rcView.left, g_rcView.bottom - g_rcView.top); 
		}
		else if (stricmp(szName, "BackColor") == 0) {
			len = ExpandString(form, size, buffer, GetRValue(g_nColor), GetGValue(g_nColor), GetBValue(g_nColor)); 
		}
		else if (stricmp(szName, "Bitmap") == 0) {
			len = ExpandString(form, size, buffer, g_szBitmap);
		}
		else
			return;
		XFile file(form, len);
		CHyperView::Load(&file);
	}
	else {
		CHyperView::OnLink(szName, varParameter);
	}
}


#ifndef	GAME
BOOL	CHyperViewer::Load(LPCSTR szFilename)
{
	g_strLog.clear();
	TRACE("Load(%s)\n", szFilename);
	BOOL bSuccess = CHyperView::Load(szFilename);
	if (IsInitialized())
		::InvalidateRect(CContext::GetHwnd(), NULL, TRUE);
	if (!bSuccess)
		g_strErrLog = g_strLog;
	return bSuccess;
}
#endif