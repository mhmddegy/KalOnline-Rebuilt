#pragma once

#include "dbsvrt/system/Registry.h"

#include <windows.h>

namespace dbsvrt { namespace system {

class DbLoginDialog {
public:
    static bool Show(HINSTANCE instance, HWND parent, DbLoginCredentials* credentials);

private:
    static INT_PTR CALLBACK DialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
};

} } // namespace dbsvrt::system
