#pragma once

#include <windows.h>

namespace authsvrt { namespace gui {

enum ResourceId {
    IDD_NOTICE = 9,
    IDS_APP_TITLE = 103,
    IDD_ABOUTBOX = 103,
    IDI_AUTHSVRT = 107,
    IDI_SMALL = 108,
    IDC_AUTHSVRT = 109,
    IDR_MAINFRAME = 109,
    IDD_DBLOGIN = 129,
};

enum CommandId {
    IDM_ABOUT = 0x0068,
    IDM_EXIT = 0x0069,
    IDM_CLEAR_LOGIN = 0x8004,
    IDM_SHUTDOWN = 0x8009,
    IDM_EXCEPTION = 0x800A,
    IDM_STACK_DUMP = 0x800B,
    IDM_LOG_FLUSH = 0x800C,
    IDM_ADD_THREAD = 0x800D,
    IDM_TOGGLE_ASSERT = 0x800E, // IDA jump table slot 2 goes to DefWindowProcA.
    IDM_VIEW_LOG = 0x8012,
    IDM_VIEW_STATUS = 0x8013,
    IDM_NOTICE_START = 0x8014,
    IDM_NOTICE_STOP = 0x8015,
};

int Run(HINSTANCE instance, int showCommand);
HWND MainWindow();
void InvalidateLogScreen();

#ifdef AUTHSVRT_ODBC_FIXTURE
class ScreenBuffer;
void FailNextStopThreadFixture();
void SetStartupThreadFixture(HANDLE thread);
void RunServicesFixture();
void RunStartupFixture(const char* mutexName);
int RunMessageLoopFixture();
HWND CreateMenuFixtureWindow();
ScreenBuffer& ActiveScreenFixture();
#endif

} } // namespace authsvrt::gui
