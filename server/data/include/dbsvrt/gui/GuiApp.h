#pragma once

#include "dbsvrt/app/Application.h"
#include "dbsvrt/gui/ScreenBuffer.h"

namespace dbsvrt { namespace gui {

class GuiApp {
public:
    GuiApp();

    int Run(HINSTANCE instance, int showCommand);

private:
    static LRESULT CALLBACK WndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
    static INT_PTR CALLBACK About(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
    static ATOM MyRegisterClass(HINSTANCE instance);
    static unsigned __stdcall StartThread(void* arg);
    static unsigned __stdcall StopThread(void* arg);
    static void LogSink(void* context, int type, unsigned long color, const char* text);

    bool InitInstance(HINSTANCE instance, int showCommand);
    unsigned StartServer();
    unsigned StopServer(bool closeWindow);
    void BeginStopServer(bool closeWindow);
    LRESULT HandleMessage(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
    void UpdateStatus();
    void SelectMainScreen();
    void SelectStatusScreen();
    void AddLogLine(unsigned long color, const char* text);

    HINSTANCE instance_;
    HWND hwnd_;
    app::Application application_;
    ScreenBuffer mainScreen_;
    ScreenBuffer statusScreen_;
    ScreenBuffer* activeScreen_;
    int ioThreadCount_;
    HANDLE startThread_;
    HANDLE stopThread_;
    unsigned startThreadId_;
    unsigned stopThreadId_;
    LONG stopStarted_;
};

} } // namespace dbsvrt::gui
