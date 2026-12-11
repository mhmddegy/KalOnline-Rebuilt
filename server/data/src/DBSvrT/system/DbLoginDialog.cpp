#include "dbsvrt/system/DbLoginDialog.h"

#include "dbsvrt/gui/Resource.h"

namespace dbsvrt { namespace system {

bool DbLoginDialog::Show(HINSTANCE instance, HWND parent, DbLoginCredentials* credentials)
{
    if (instance == nullptr || credentials == nullptr) return false;
    return DialogBoxParamA(instance, MAKEINTRESOURCEA(IDD_DBLOGIN), parent, DialogProc, reinterpret_cast<LPARAM>(credentials)) != 0;
}

INT_PTR CALLBACK DbLoginDialog::DialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (message == WM_INITDIALOG) {
        SetWindowLongPtrA(dialog, GWLP_USERDATA, lParam);
        DbLoginCredentials* credentials = reinterpret_cast<DbLoginCredentials*>(lParam);
        if (credentials != nullptr) {
            SetDlgItemTextA(dialog, IDC_LOGIN_USER, credentials->user.c_str());
            SetDlgItemTextA(dialog, IDC_LOGIN_PASSWORD, credentials->password.c_str());
        }
        return FALSE;
    }

    if (message != WM_COMMAND) return FALSE;

    DbLoginCredentials* credentials = reinterpret_cast<DbLoginCredentials*>(GetWindowLongPtrA(dialog, GWLP_USERDATA));
    if (LOWORD(wParam) == IDOK) {
        if (credentials != nullptr) {
            char user[80] = {};
            char password[80] = {};
            GetDlgItemTextA(dialog, IDC_LOGIN_USER, user, 79);
            GetDlgItemTextA(dialog, IDC_LOGIN_PASSWORD, password, 79);
            credentials->user = user;
            credentials->password = password;
            credentials->passwordIsEncrypted = false;
        }
        EndDialog(dialog, 1);
        return TRUE;
    }

    if (LOWORD(wParam) == IDCANCEL) {
        EndDialog(dialog, 0);
        return TRUE;
    }

    return FALSE;
}

} } // namespace dbsvrt::system
