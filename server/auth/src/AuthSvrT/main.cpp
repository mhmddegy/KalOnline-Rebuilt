#include "authsvrt/gui/GuiApp.h"

int APIENTRY WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int showCommand)
{
    return authsvrt::gui::Run(instance, showCommand);
}
